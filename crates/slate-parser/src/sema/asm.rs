use super::ctype::QualType;
use super::effects::droppable;
use super::expression::Lowerer;
use super::fold::{integer_number, integer_with_objects, known_bits_integer, read_with_objects};
use super::hir::{AsmInput, AsmInputOperand, AsmOutput, AsmStatement};
use super::lower_hir::AstIndex;
use super::numeric::ResolveError;
use super::operand::Lvalue;
use super::types::TypeResolver;
use crate::ast::{self, Span};
use crate::compiler_args::CompilerFlavor;
use crate::compiler_options::{Optimization, Pic};
use crate::ir::*;
use crate::target::flag_condition;
use crate::target_info::{TargetFamily, TargetOs};
use foldhash::HashMap;
use num_bigint::BigInt;

impl Lowerer {
    pub(super) fn asm(
        &mut self,
        ast: &AstIndex,
        asm: &AsmStatement,
    ) -> Result<InlineAsm, ResolveError> {
        let family = self.context.target.family;
        let dialect = asm_dialect(family, self.context.asm_dialect);
        let mut lowered = InlineAsm {
            template: asm.template.clone(),
            volatile: asm.volatile,
            inline: asm.inline,
            goto: asm.goto,
            dialect,
            pieces: asm.pieces.clone(),
            operands: Vec::new(),
            clobbers: asm.clobbers.clone(),
            labels: asm.labels.clone(),
            alternative: None,
            rejected: Vec::new(),
            options: None,
        };
        if asm.basic {
            return Ok(lowered);
        }
        let mut sources = Vec::new();
        for output in &asm.outputs {
            let place = self.place(ast, output.place)?.place;
            self.memory_place(&place, output.constraint.memory_only())?;
            let early_clobber = output.early_clobber;
            let kind = if output.read_write {
                AsmOperandKind::InOut {
                    place,
                    input: None,
                    early_clobber,
                }
            } else {
                AsmOperandKind::Out {
                    place,
                    early_clobber,
                }
            };
            sources.push(self.source(
                output.name.clone(),
                output.constraint.clone(),
                Candidate::Output(kind),
            ));
        }
        for input in &asm.inputs {
            let candidate = self.input_candidate(ast, input)?;
            sources.push(self.source(input.name.clone(), input.constraint.clone(), candidate));
        }
        let (alternative, rejected) = select(&sources, family);
        lowered.alternative = alternative;
        lowered.rejected = rejected;
        let mut renumbered: Vec<(usize, Option<AsmRegisterView>)> = Vec::new();
        for (index, source) in sources.into_iter().enumerate() {
            let choice =
                alternative.and_then(|alternative| choose(&source, alternative, family).ok());
            let tie = match choice {
                Some(Choice::Tie(output)) => Some(output),
                Some(Choice::Class(_)) => None,
                None => index
                    .checked_sub(asm.outputs.len())
                    .and_then(|input| asm.inputs.get(input))
                    .and_then(|input| input.tied_output),
            };
            let selected = match choice {
                Some(Choice::Class(AsmOperandClass::Register(class))) => {
                    Some(match self.pinned_register(&source.candidate) {
                        Some(register) if holds(class, &register) => {
                            AsmOperandClass::Explicit(register)
                        }
                        _ => AsmOperandClass::Register(class),
                    })
                }
                Some(Choice::Class(class)) => Some(class),
                Some(Choice::Tie(_)) | None => None,
            };
            let memory = match &selected {
                Some(class) => matches!(class, AsmOperandClass::Memory),
                None => source.constraint.allows_memory(),
            };
            let source_width = source.width;
            let mut kind = match source.candidate {
                Candidate::Output(kind) => kind,
                Candidate::Value(_)
                    if let (Some(AsmOperandClass::Symbol), Some(symbol)) =
                        (&selected, source.symbol) =>
                {
                    AsmOperandKind::Symbol(symbol)
                }
                Candidate::Lvalue {
                    lvalue,
                    addressable: true,
                    ..
                } if memory && tie.is_none() => AsmOperandKind::InPlace(lvalue.place),
                Candidate::Lvalue {
                    site, read, lvalue, ..
                } => AsmOperandKind::In(self.read_at(&site, lvalue, read)?.value),
                Candidate::Value(value) => AsmOperandKind::In(value),
            };
            if let (Some(AsmOperandClass::Immediate), Some(constant), AsmOperandKind::In(value)) =
                (&selected, source.constant, &mut kind)
            {
                value.node.value = ValueKind::Constant(integer_number(&value.ty, constant));
            }
            if let (Some(output), AsmOperandKind::In(value)) = (tie, &kind) {
                let input_width = self.width(&value.ty);
                let Some(AsmOperand {
                    kind:
                        AsmOperandKind::Out {
                            place,
                            early_clobber,
                        },
                    width,
                    ..
                }) = lowered.operands.get(output)
                else {
                    return Err(ResolveError::Internal("asm input tied to a non-output"));
                };
                // x86 prints a tied input at its own width, not its output's.
                let view = match input_width {
                    Some(bits) if family.is_x86() && input_width != *width => {
                        Some(AsmRegisterView::Bits(bits))
                    }
                    _ => None,
                };
                lowered.operands[output].kind = AsmOperandKind::InOut {
                    place: place.clone(),
                    input: Some(AsmTiedInput {
                        value: value.clone(),
                        operand: index,
                    }),
                    early_clobber: *early_clobber,
                };
                renumbered.push((output, view));
                continue;
            }
            renumbered.push((lowered.operands.len(), None));
            let width = match &kind {
                AsmOperandKind::In(value) => self.width(&value.ty),
                AsmOperandKind::Symbol(_) => source_width,
                AsmOperandKind::InPlace(place)
                | AsmOperandKind::Out { place, .. }
                | AsmOperandKind::InOut { place, .. }
                | AsmOperandKind::Memory { place, .. } => self.width(&place.ty),
            };
            let address = self.memory_address(&kind, selected.as_ref());
            lowered.operands.push(AsmOperand {
                name: source.name,
                constraint: source.constraint,
                kind,
                width,
                selected,
                address,
            });
        }
        self.place_pieces(&mut lowered, &renumbered);
        Ok(lowered)
    }

    pub(super) fn reselect(&self, asm: &mut InlineAsm, known: &HashMap<BindingId, Value>) -> bool {
        let family = self.context.target.family;
        let unsupported = asm.operands.iter().any(|operand| match &operand.kind {
            AsmOperandKind::InPlace(_) => !operand.constraint.allows_memory(),
            AsmOperandKind::Memory { .. } => !operand.constraint.memory_only(),
            _ => false,
        });
        if asm.alternative.is_some() || unsupported {
            return false;
        }
        let sources: Vec<_> = asm
            .operands
            .iter()
            .map(|operand| {
                let mut constraint = operand.constraint.clone();
                let candidate = match &operand.kind {
                    AsmOperandKind::In(value) => Candidate::Value(substitute(value, known)),
                    AsmOperandKind::InPlace(_) => {
                        constraint.retain_memory();
                        Candidate::Output(operand.kind.clone())
                    }
                    kind => Candidate::Output(kind.clone()),
                };
                self.source(operand.name.clone(), constraint, candidate)
            })
            .collect();
        let (Some(alternative), rejected) = select(&sources, family) else {
            return false;
        };
        for (operand, source) in asm.operands.iter_mut().zip(sources) {
            let selected = match choose(&source, alternative, family).ok() {
                Some(Choice::Class(AsmOperandClass::Register(class))) => {
                    let pinned = match &operand.kind {
                        AsmOperandKind::In(value) => {
                            self.pinned_register(&Candidate::Value(value.clone()))
                        }
                        kind => self.pinned_register(&Candidate::Output(kind.clone())),
                    };
                    Some(match pinned {
                        Some(register) if holds(class, &register) => {
                            AsmOperandClass::Explicit(register)
                        }
                        _ => AsmOperandClass::Register(class),
                    })
                }
                Some(Choice::Class(class)) => Some(class),
                Some(Choice::Tie(_)) | None => None,
            };
            if let AsmOperandKind::In(value) = &mut operand.kind {
                match (&selected, source.constant, source.symbol) {
                    (Some(AsmOperandClass::Symbol), _, Some(symbol)) => {
                        operand.kind = AsmOperandKind::Symbol(symbol);
                    }
                    (Some(AsmOperandClass::Immediate), Some(constant), _) => {
                        value.node.value = ValueKind::Constant(integer_number(&value.ty, constant));
                    }
                    _ => {}
                }
            }
            operand.address = self.memory_address(&operand.kind, selected.as_ref());
            operand.selected = selected;
        }
        asm.alternative = Some(alternative);
        asm.rejected = rejected;
        let identity: Vec<_> = (0..asm.operands.len()).map(|index| (index, None)).collect();
        self.place_pieces(asm, &identity);
        if asm.options.is_some() {
            asm.options = Some(options(asm, false, family, self.types.flavor()));
        }
        true
    }

    fn place_pieces(
        &self,
        lowered: &mut InlineAsm,
        renumbered: &[(usize, Option<AsmRegisterView>)],
    ) {
        let family = self.context.target.family;
        let gcc_arm = family == TargetFamily::Arm32 && self.types.flavor().is_gcc();
        let mut pieces = Vec::with_capacity(lowered.pieces.len());
        for mut piece in std::mem::take(&mut lowered.pieces) {
            if let AsmPiece::Operand {
                index,
                modifier,
                view,
            } = &mut piece
            {
                let (target, tied) = renumbered[*index];
                *index = target;
                *view = view.or(tied);
                let operand = lowered.operands.get(target);
                if gcc_arm
                    && modifier.is_none()
                    && operand.is_some_and(|operand| operand.width > Some(32) && vfp(operand))
                {
                    *view = Some(AsmRegisterView::Bits(32));
                }
                if gcc_arm
                    && modifier.is_none()
                    && operand.is_some_and(|operand| {
                        matches!(operand.selected, Some(AsmOperandClass::Symbol))
                    })
                {
                    *modifier = Some('c');
                    match pieces.last_mut() {
                        Some(AsmPiece::Text(text)) => text.push('#'),
                        _ => pieces.push(AsmPiece::Text("#".to_string())),
                    }
                }
            }
            pieces.push(piece);
        }
        lowered.pieces = pieces;
    }
}

fn operand_name(operand: &ast::AsmOperand) -> Option<String> {
    operand.name.as_ref().map(|name| name.value.clone())
}

pub(super) fn substitute(value: &Value, known: &HashMap<BindingId, Value>) -> Value {
    struct Substitute<'a>(&'a HashMap<BindingId, Value>);
    impl Visitor for Substitute<'_> {
        fn rewrite_value(&mut self, value: &mut Value) {
            if let ValueKind::Read { place, .. } = &value.node.value
                && let PlaceKind::Binding(id) = place.kind
                && let Some(known) = self.0.get(&id)
            {
                *value = known.clone();
            }
        }
    }
    let mut value = value.clone();
    walk_value(&mut value, &mut Substitute(known));
    value
}

impl Lowerer {
    pub(super) fn asm_statement(
        &mut self,
        ast: &AstIndex,
        asm: &AsmStatement,
    ) -> Result<InlineAsm, ResolveError> {
        let mut lowered = self.asm(ast, asm)?;
        if self.in_naked_function {
            return Ok(lowered);
        }
        lowered.options = Some(options(
            &lowered,
            asm.basic,
            self.context.target.family,
            self.types.flavor(),
        ));
        Ok(lowered)
    }

    fn source(
        &self,
        name: Option<String>,
        mut constraint: AsmConstraint,
        candidate: Candidate,
    ) -> Source {
        let ty = match &candidate {
            Candidate::Output(
                AsmOperandKind::InPlace(place)
                | AsmOperandKind::Out { place, .. }
                | AsmOperandKind::InOut { place, .. }
                | AsmOperandKind::Memory { place, .. },
            ) => Some(&place.ty),
            Candidate::Output(AsmOperandKind::In(value)) | Candidate::Value(value) => {
                Some(&value.ty)
            }
            Candidate::Lvalue { lvalue, .. } => Some(&lvalue.place.ty),
            Candidate::Output(AsmOperandKind::Symbol(_)) => None,
        };
        let width = ty.and_then(|ty| self.width(ty));
        let floating = matches!(
            ty,
            Some(Type::Numeric(NumericType::Float(
                FloatType::BF16 | FloatType::F16 | FloatType::F32 | FloatType::F64
            )))
        );
        let x87 = matches!(
            ty,
            Some(Type::Numeric(NumericType::Float(
                FloatType::F32 | FloatType::F64 | FloatType::F80
            )))
        );
        for alternative in &mut constraint.alternatives {
            let AsmConstraintLocation::Letters { classes, .. } = &mut alternative.location else {
                continue;
            };
            for class in classes {
                if let AsmOperandClass::Register(register) = class {
                    *register = sized_class(*register, width, self.context.target.family);
                }
            }
        }
        let target = self.types.fold_target();
        let objects = self.types.entities.constants();
        let symbol_letter = constraint.alternatives.iter().any(|alternative| {
            matches!(&alternative.location, AsmConstraintLocation::Letters { letters, .. } if letters.contains('s'))
        });
        let (constant, symbol) = match &candidate {
            Candidate::Value(value) => (
                integer_with_objects(value, target, objects).or_else(|| {
                    (self.types.dialect().options().codegen.optimization != Optimization::None)
                        .then(|| {
                            known_bits_integer(value, target, objects, &|dropped| {
                                droppable(dropped, self.effect_free_functions())
                            })
                        })
                        .flatten()
                }),
                self.symbol(value).filter(|symbol| {
                    self.link_time_address(symbol)
                        || (symbol_letter && !self.types.flavor().is_gcc())
                }),
            ),
            Candidate::Lvalue { lvalue, .. } => {
                (read_with_objects(&lvalue.place, target, objects), None)
            }
            Candidate::Output(_) => (None, None),
        };
        #[expect(
            slate::sensitive_wildcard,
            reason = "arrays and functions are the C types that decay to pointers"
        )]
        let decays = ty.is_some_and(|ty| {
            matches!(
                ty,
                Type::Array { .. } | Type::VariableArray { .. } | Type::Function { .. }
            )
        }) && matches!(candidate, Candidate::Lvalue { .. });
        Source {
            name,
            constraint,
            candidate,
            width: if decays { None } else { width },
            floating,
            x87,
            constant,
            symbol,
        }
    }

    fn input_candidate(
        &mut self,
        ast: &AstIndex,
        input: &AsmInput,
    ) -> Result<Candidate, ResolveError> {
        let in_constant_initializer = self.in_constant_initializer;
        self.in_constant_initializer |= input.constraint.allows_immediate();
        let candidate = self.input_value_or_place(ast, input);
        self.in_constant_initializer = in_constant_initializer;
        candidate
    }

    fn input_value_or_place(
        &mut self,
        ast: &AstIndex,
        input: &AsmInput,
    ) -> Result<Candidate, ResolveError> {
        let (place, value, read) = match &input.operand {
            AsmInputOperand::Value(value) => {
                return Ok(Candidate::Value(self.expr(ast, *value)?.value));
            }
            AsmInputOperand::Memory { place, value, read } => (*place, value, *read),
        };
        let memory_only = input.constraint.memory_only();
        let lvalue = match self.place(ast, place) {
            Ok(lvalue) => lvalue,
            Err(_) if memory_only && !self.types.flavor().is_gcc() => {
                return Err(ResolveError::Internal(
                    "asm input with a memory-only constraint is not an lvalue",
                ));
            }
            Err(_) => {
                let value = value
                    .clone()
                    .map_err(|error| error.at(self.types.hir[place].site.expansion))?;
                return Ok(Candidate::Value(self.expr(ast, value)?.value));
            }
        };
        let addressable = self.memory_place(&lvalue.place, memory_only)?;
        Ok(Candidate::Lvalue {
            site: self.types.hir[place].site.clone(),
            read,
            lvalue,
            addressable,
        })
    }

    fn pinned_register(&self, candidate: &Candidate) -> Option<AsmRegister> {
        let place = match candidate {
            Candidate::Output(
                AsmOperandKind::Out { place, .. } | AsmOperandKind::InOut { place, .. },
            ) => place,
            Candidate::Value(Value { node, .. }) => match &node.value {
                ValueKind::Read { place, .. } => place,
                _ => return None,
            },
            Candidate::Lvalue { lvalue, .. } => &lvalue.place,
            Candidate::Output(_) => return None,
        };
        match place.kind {
            PlaceKind::Binding(id) => self.register_variables.get(&id).cloned(),
            _ => None,
        }
    }

    pub(super) fn symbol(&self, value: &Value) -> Option<AsmSymbol> {
        match &value.node.value {
            ValueKind::AddressOf(place)
            | ValueKind::ArrayDecay { place, .. }
            | ValueKind::FunctionDecay { place } => self.symbol_place(place),
            ValueKind::Convert {
                kind:
                    ConversionKind::PointerCast
                    | ConversionKind::PtrToInt
                    | ConversionKind::IntToPtr
                    | ConversionKind::Reinterpret
                    | ConversionKind::BitCast
                    | ConversionKind::Widen
                    | ConversionKind::Truncate,
                operand,
                ..
            } if self.width(&value.ty) == Some(u64::from(self.context.target.pointer_width)) => {
                self.symbol(operand)
            }
            ValueKind::PointerOffset {
                pointer,
                amount,
                subtract,
                element,
                ..
            } => {
                let symbol = self.symbol(pointer)?;
                let bytes = self.scaled(amount, element)?;
                let offset = if *subtract {
                    symbol.offset.checked_sub(bytes)
                } else {
                    symbol.offset.checked_add(bytes)
                }?;
                Some(AsmSymbol { offset, ..symbol })
            }
            _ => None,
        }
    }

    fn memory_address(
        &self,
        kind: &AsmOperandKind,
        selected: Option<&AsmOperandClass>,
    ) -> Option<AsmSymbol> {
        let (AsmOperandKind::InPlace(place)
        | AsmOperandKind::Out { place, .. }
        | AsmOperandKind::InOut {
            place, input: None, ..
        }) = kind
        else {
            return None;
        };
        let symbol = self.symbol_place(place)?;
        (matches!(selected, Some(AsmOperandClass::Memory))
            && self.binding_storage(symbol.binding) == Some(StorageDuration::Static))
        .then_some(symbol)
    }

    fn link_time_address(&self, symbol: &AsmSymbol) -> bool {
        let binding = symbol.binding;
        let target = &self.context.target;
        let default = matches!(
            target.os,
            TargetOs::Linux | TargetOs::Android | TargetOs::Darwin
        )
        .then_some(Pic {
            level: 2,
            executable: true,
        });
        let Some(pic) = self
            .module
            .machine
            .pic
            .or(default)
            .filter(|pic| pic.level > 0)
        else {
            return true;
        };
        if target.family != TargetFamily::X86_64 {
            return target.family != TargetFamily::X86;
        }
        let entities = &self.types.entities;
        let gcc = self.types.flavor().is_gcc();
        if !gcc && symbol.offset != 0 {
            return true;
        }
        let attributes = entities.symbol(binding);
        let visibility = attributes.and_then(|attributes| attributes.visibility);
        let weak = attributes.is_some_and(|attributes| attributes.weak);
        let function = self.binding_storage(binding).is_none();
        match entities.linkage(binding) {
            Some(Linkage::External) => {}
            _ => return true,
        }
        if matches!(visibility, Some(Visibility::Hidden | Visibility::Internal))
            || (visibility == Some(Visibility::Protected) && !gcc)
        {
            return true;
        }
        let defined = self.defined_symbols.contains(&binding)
            || attributes.is_some_and(|attributes| attributes.alias.is_some());
        pic.executable && (defined || (gcc && !function && !weak))
    }

    fn effect_free_functions(&self) -> foldhash::HashSet<BindingId> {
        self.module
            .functions
            .iter()
            .filter(|function| function.value.semantics.memory.is_some())
            .map(|function| function.value.id)
            .collect()
    }

    fn binding_storage(&self, binding: BindingId) -> Option<StorageDuration> {
        self.types.entities.storage(binding).or_else(|| {
            self.module
                .globals
                .iter()
                .find(|global| global.value.variable.id == binding)
                .map(|global| global.value.variable.storage)
        })
    }

    fn symbol_place(&self, place: &Place) -> Option<AsmSymbol> {
        match &place.kind {
            PlaceKind::Binding(binding) => {
                let linked = match self.binding_storage(*binding) {
                    Some(StorageDuration::Static) => true,
                    // gcc prints a thread-local's symbol; clang rejects it as not a link-time address.
                    Some(StorageDuration::Thread) => self.types.flavor().is_gcc(),
                    Some(StorageDuration::Automatic) => false,
                    None => matches!(place.ty, Type::Function { .. }),
                };
                linked.then_some(AsmSymbol {
                    binding: *binding,
                    offset: 0,
                })
            }
            PlaceKind::Deref(pointer) => self.symbol(pointer),
            PlaceKind::Field {
                base,
                index,
                bits: None,
            } => {
                let symbol = self.symbol_place(base)?;
                let field = self.types.field_offset(&base.ty, *index)?;
                let offset = symbol.offset.checked_add(i64::try_from(field).ok()?)?;
                Some(AsmSymbol { offset, ..symbol })
            }
            PlaceKind::Index { base, index } => {
                let symbol = self.symbol(base)?;
                let offset = symbol.offset.checked_add(self.scaled(index, &place.ty)?)?;
                Some(AsmSymbol { offset, ..symbol })
            }
            _ => None,
        }
    }

    fn scaled(&self, amount: &Value, element: &Type) -> Option<i64> {
        let amount = integer_with_objects(
            amount,
            self.types.fold_target(),
            self.types.entities.constants(),
        )?;
        let amount = i64::try_from(amount).ok()?;
        let size = i64::try_from(self.types.storage(element.clone()).ok()?.size_bytes).ok()?;
        amount.checked_mul(size)
    }

    fn width(&self, ty: &Type) -> Option<u64> {
        self.types
            .storage(ty.clone())
            .ok()
            .map(|storage| storage.size_bytes * 8)
    }

    // compilers spill an unaddressable object to a temporary, which an input cannot tell from a copy.
    fn memory_place(&self, place: &Place, memory_only: bool) -> Result<bool, ResolveError> {
        match &place.kind {
            PlaceKind::Field { bits: Some(_), .. } if memory_only => {
                Err(ResolveError::Internal("address of a bit-field"))
            }
            PlaceKind::Binding(id)
                if memory_only
                    && self.types.flavor().is_gcc()
                    && self.types.entities.is_register(id) =>
            {
                Err(ResolveError::Internal(
                    "address of register variable requested",
                ))
            }
            _ => Ok(self.addressable(place).is_ok()),
        }
    }
}

enum Candidate {
    Output(AsmOperandKind),
    Value(Value),
    Lvalue {
        site: Span<()>,
        read: QualType,
        lvalue: Lvalue,
        addressable: bool,
    },
}

struct Source {
    name: Option<String>,
    constraint: AsmConstraint,
    candidate: Candidate,
    width: Option<u64>,
    floating: bool,
    x87: bool,
    constant: Option<BigInt>,
    symbol: Option<AsmSymbol>,
}

enum Choice {
    Class(AsmOperandClass),
    Tie(usize),
}

fn options(
    asm: &InlineAsm,
    basic: bool,
    family: TargetFamily,
    flavor: CompilerFlavor,
) -> AsmOptions {
    let outputs = asm
        .operands
        .iter()
        .any(|operand| operand.direction() != AsmDirection::In);
    let side_effects = asm.volatile || asm.goto || !outputs;
    let clobbers = |wanted: fn(&AsmClobber) -> bool| asm.clobbers.iter().any(wanted);
    let mut memory = AsmMemory::None;
    for operand in &asm.operands {
        let addresses = match &operand.selected {
            Some(class) => matches!(class, AsmOperandClass::Memory),
            None => operand.constraint.allows_memory(),
        };
        let access = match (&operand.kind, addresses) {
            (AsmOperandKind::InPlace(_), _) | (AsmOperandKind::In(_), true) => AsmMemory::ReadOnly,
            (AsmOperandKind::Out { .. } | AsmOperandKind::InOut { .. }, true) => AsmMemory::Any,
            _ => AsmMemory::None,
        };
        memory = memory.max(access);
    }
    if basic
        || clobbers(|clobber| matches!(clobber, AsmClobber::Memory))
        || (side_effects && !flavor.is_gcc())
    {
        memory = AsmMemory::Any;
    }
    let stack_pointer = (family.is_x86() || family == TargetFamily::AArch64)
        && asm.operands.iter().any(|operand| {
            matches!(&operand.selected, Some(AsmOperandClass::Explicit(register)) if register.canonical == Some("sp"))
        });
    AsmOptions {
        memory,
        pure: !side_effects && memory != AsmMemory::Any,
        nostack: !basic && !stack_pointer,
        preserves_flags: !family.is_x86() && !clobbers(|clobber| matches!(clobber, AsmClobber::Cc)),
        may_unwind: clobbers(|clobber| matches!(clobber, AsmClobber::Unwind)),
    }
}

fn select(sources: &[Source], family: TargetFamily) -> (Option<usize>, Vec<AsmRejection>) {
    let count = sources
        .first()
        .map_or(0, |source| source.constraint.alternatives.len());
    let mut rejected = Vec::new();
    for alternative in 0..count {
        let failure = sources.iter().enumerate().find_map(|(operand, source)| {
            choose(source, alternative, family)
                .err()
                .map(|reason| AsmRejection {
                    alternative,
                    operand,
                    reason,
                })
        });
        match failure {
            Some(rejection) => rejected.push(rejection),
            None => return (Some(alternative), rejected),
        }
    }
    (None, rejected)
}

fn choose(
    source: &Source,
    alternative: usize,
    family: TargetFamily,
) -> Result<Choice, AsmRejectReason> {
    let output = matches!(source.candidate, Candidate::Output(_));
    let location = source
        .constraint
        .alternatives
        .get(alternative)
        .map(|alternative| &alternative.location)
        .ok_or(AsmRejectReason::Missing)?;
    match location {
        AsmConstraintLocation::HardRegister(register) => {
            if clobber_only(register) {
                stack_register(source, register)?;
            }
            Ok(Choice::Class(AsmOperandClass::Explicit(register.clone())))
        }
        AsmConstraintLocation::Matching(_) if output => Err(AsmRejectReason::Matching),
        AsmConstraintLocation::Matching(index) => Ok(Choice::Tie(*index)),
        AsmConstraintLocation::Letters { letters, classes } => {
            let mut first = None;
            let mut best: Option<(u8, &AsmOperandClass)> = None;
            let zero_only = family == TargetFamily::AArch64
                && letters.contains('Z')
                && !letters.contains(['I', 'J', 'K', 'L', 'M', 'N', 'i', 'n', 'g']);
            for class in classes {
                let nonzero = source
                    .constant
                    .as_ref()
                    .is_some_and(|value| value.bits() != 0);
                if zero_only && nonzero && matches!(class, AsmOperandClass::Immediate) {
                    first.get_or_insert(AsmRejectReason::NotConstant);
                    continue;
                }
                match rank(source, class, output, family) {
                    Ok(rank) if best.is_none_or(|(best, _)| rank < best) => {
                        best = Some((rank, class));
                    }
                    Ok(_) => {}
                    Err(reason) => {
                        first.get_or_insert(reason);
                    }
                }
            }
            match best {
                Some((_, class)) => Ok(Choice::Class(class.clone())),
                None => Err(first.unwrap_or_else(|| AsmRejectReason::Unresolved(letters.clone()))),
            }
        }
    }
}

// a constant prefers the immediate and anything else prefers a register, as both compilers do.
fn rank(
    source: &Source,
    class: &AsmOperandClass,
    output: bool,
    family: TargetFamily,
) -> Result<u8, AsmRejectReason> {
    match class {
        AsmOperandClass::Immediate if !output && source.constant.is_some() => Ok(0),
        AsmOperandClass::Symbol if !output && source.symbol.is_some() => Ok(0),
        AsmOperandClass::Immediate | AsmOperandClass::Symbol => Err(AsmRejectReason::NotConstant),
        AsmOperandClass::Register(AsmRegisterClass::X87Reg) if output => {
            Err(AsmRejectReason::ClobberOnly)
        }
        AsmOperandClass::Register(AsmRegisterClass::X87Reg) if !source.x87 => {
            Err(AsmRejectReason::Width)
        }
        AsmOperandClass::Register(register) if !fits(*register, source.width, family) => {
            Err(AsmRejectReason::Width)
        }
        AsmOperandClass::Register(
            AsmRegisterClass::Reg | AsmRegisterClass::RegAbcd | AsmRegisterClass::RegLegacy,
        ) if source.floating => Ok(2),
        AsmOperandClass::Register(_) => Ok(1),
        AsmOperandClass::Pair { .. } if source.width == Some(2 * word(family)) => Ok(2),
        AsmOperandClass::Pair { .. } => Err(AsmRejectReason::Width),
        AsmOperandClass::Flags(_) => Ok(0),
        AsmOperandClass::Explicit(register) if clobber_only(register) => {
            stack_register(source, register).map(|()| 2)
        }
        AsmOperandClass::Explicit(_) => Ok(2),
        AsmOperandClass::Memory => Ok(3),
        AsmOperandClass::Unresolved(letters) => Err(AsmRejectReason::Unresolved(letters.clone())),
    }
}

fn sized_class(
    class: AsmRegisterClass,
    width: Option<u64>,
    family: TargetFamily,
) -> AsmRegisterClass {
    match (class, width) {
        (AsmRegisterClass::Reg, Some(64))
            if matches!(family, TargetFamily::Arm32 | TargetFamily::X86) =>
        {
            AsmRegisterClass::RegPair
        }
        (AsmRegisterClass::XmmReg, Some(256)) => AsmRegisterClass::YmmReg,
        (AsmRegisterClass::XmmReg, Some(512)) => AsmRegisterClass::ZmmReg,
        (AsmRegisterClass::DReg | AsmRegisterClass::DRegLow16, Some(32)) => AsmRegisterClass::SReg,
        (AsmRegisterClass::DRegLow8, Some(32)) => AsmRegisterClass::SRegLow16,
        (AsmRegisterClass::DReg, Some(128)) => AsmRegisterClass::QReg,
        (AsmRegisterClass::DRegLow16, Some(128)) => AsmRegisterClass::QRegLow8,
        (AsmRegisterClass::DRegLow8, Some(128)) => AsmRegisterClass::QRegLow4,
        _ => class,
    }
}

fn word(family: TargetFamily) -> u64 {
    match family {
        TargetFamily::X86_64 | TargetFamily::AArch64 => 64,
        TargetFamily::X86 | TargetFamily::Arm32 => 32,
    }
}

fn fits(register: AsmRegisterClass, width: Option<u64>, family: TargetFamily) -> bool {
    let Some(width) = width else {
        return false;
    };
    match register {
        AsmRegisterClass::Reg | AsmRegisterClass::RegAbcd | AsmRegisterClass::RegLegacy => {
            matches!(width, 8 | 16 | 32) || width == word(family)
        }
        AsmRegisterClass::XmmReg => matches!(width, 16 | 32 | 64 | 128),
        AsmRegisterClass::YmmReg => matches!(width, 16 | 32 | 64 | 128 | 256),
        AsmRegisterClass::ZmmReg => matches!(width, 16 | 32 | 64 | 128 | 256 | 512),
        AsmRegisterClass::KReg => matches!(width, 8 | 16 | 32 | 64),
        AsmRegisterClass::VReg | AsmRegisterClass::VRegLow16 | AsmRegisterClass::VRegLow8 => {
            matches!(width, 8 | 16 | 32 | 64 | 128)
        }
        AsmRegisterClass::RegPair => width == 64,
        AsmRegisterClass::SReg | AsmRegisterClass::SRegLow16 => width == 32,
        AsmRegisterClass::DReg | AsmRegisterClass::DRegLow16 | AsmRegisterClass::DRegLow8 => {
            width == 64
        }
        AsmRegisterClass::QReg | AsmRegisterClass::QRegLow8 | AsmRegisterClass::QRegLow4 => {
            width == 128
        }
        AsmRegisterClass::X87Reg => true,
        AsmRegisterClass::MmxReg => matches!(width, 32 | 64),
    }
}

fn holds(class: AsmRegisterClass, register: &AsmRegister) -> bool {
    let Some(name) = register.canonical else {
        return false;
    };
    let legacy = matches!(name, "ax" | "bx" | "cx" | "dx" | "si" | "di" | "bp" | "sp");
    let numbered = name
        .strip_prefix('r')
        .and_then(|number| number.parse::<u8>().ok())
        .is_some_and(|number| (8..=15).contains(&number));
    let aarch64 = |prefix: char, last: u8| {
        name.strip_prefix(prefix)
            .and_then(|number| number.parse::<u8>().ok())
            .is_some_and(|number| number <= last)
    };
    match class {
        AsmRegisterClass::Reg => legacy || numbered || aarch64('x', 30) || aarch64('r', 15),
        AsmRegisterClass::VReg => aarch64('v', 31),
        AsmRegisterClass::VRegLow16 => aarch64('v', 15),
        AsmRegisterClass::VRegLow8 => aarch64('v', 7),
        AsmRegisterClass::SReg => aarch64('s', 31),
        AsmRegisterClass::SRegLow16 => aarch64('s', 15),
        AsmRegisterClass::DReg => aarch64('d', 31),
        AsmRegisterClass::DRegLow16 => aarch64('d', 15),
        AsmRegisterClass::DRegLow8 => aarch64('d', 7),
        AsmRegisterClass::QReg => aarch64('q', 15),
        AsmRegisterClass::QRegLow8 => aarch64('q', 7),
        AsmRegisterClass::QRegLow4 => aarch64('q', 3),
        AsmRegisterClass::RegLegacy => legacy,
        AsmRegisterClass::RegAbcd => matches!(name, "ax" | "bx" | "cx" | "dx"),
        AsmRegisterClass::XmmReg => name.starts_with("xmm"),
        AsmRegisterClass::YmmReg => name.starts_with("ymm") || name.starts_with("xmm"),
        AsmRegisterClass::ZmmReg => ["xmm", "ymm", "zmm"]
            .iter()
            .any(|prefix| name.starts_with(prefix)),
        _ => false,
    }
}

fn stack_register(source: &Source, register: &AsmRegister) -> Result<(), AsmRejectReason> {
    match register.canonical {
        Some("st" | "st(1)") if source.x87 => Ok(()),
        Some("st" | "st(1)") => Err(AsmRejectReason::Width),
        _ => Err(AsmRejectReason::ClobberOnly),
    }
}

fn clobber_only(register: &AsmRegister) -> bool {
    let name = register.canonical.unwrap_or(&register.spelling);
    ["st", "mm", "tmm"]
        .iter()
        .any(|prefix| name.starts_with(prefix))
}

fn lower_pieces(
    pieces: &[ast::AsmTemplatePiece],
    dialect: Option<AsmDialect>,
    family: TargetFamily,
    lowered: &mut Vec<AsmPiece>,
) {
    for piece in pieces {
        let piece = match piece {
            ast::AsmTemplatePiece::Text(text) => {
                if let Some(AsmPiece::Text(previous)) = lowered.last_mut() {
                    previous.push_str(text);
                    continue;
                }
                AsmPiece::Text(text.clone())
            }
            ast::AsmTemplatePiece::Operand { index, modifier } => AsmPiece::Operand {
                index: *index,
                modifier: *modifier,
                view: modifier.and_then(|modifier| view(modifier, family)),
            },
            ast::AsmTemplatePiece::Label(index) => AsmPiece::Label(*index),
            ast::AsmTemplatePiece::Percent => AsmPiece::Percent,
            ast::AsmTemplatePiece::UniqueId => AsmPiece::UniqueId,
            ast::AsmTemplatePiece::DialectAlternatives(alternatives) => {
                let selected = match dialect {
                    Some(AsmDialect::Intel) => 1,
                    Some(AsmDialect::Att) | None => 0,
                };
                if let Some(alternative) = alternatives.get(selected) {
                    lower_pieces(alternative, dialect, family, lowered);
                }
                continue;
            }
        };
        lowered.push(piece);
    }
}

fn view(modifier: char, family: TargetFamily) -> Option<AsmRegisterView> {
    let bits = match (family, modifier) {
        (TargetFamily::X86 | TargetFamily::X86_64, 'h') => {
            return Some(AsmRegisterView::HighByte);
        }
        (TargetFamily::X86 | TargetFamily::X86_64, 'b') => 8,
        (TargetFamily::X86 | TargetFamily::X86_64, 'w') => 16,
        (TargetFamily::X86 | TargetFamily::X86_64, 'k') => 32,
        (TargetFamily::X86 | TargetFamily::X86_64, 'q') => 64,
        (TargetFamily::X86 | TargetFamily::X86_64, 'x') => 128,
        (TargetFamily::X86 | TargetFamily::X86_64, 't') => 256,
        (TargetFamily::X86 | TargetFamily::X86_64, 'g') => 512,
        (TargetFamily::AArch64, 'b') => 8,
        (TargetFamily::AArch64, 'h') => 16,
        (TargetFamily::AArch64, 'w' | 's') => 32,
        (TargetFamily::AArch64, 'x' | 'd') => 64,
        (TargetFamily::AArch64, 'q') => 128,
        (TargetFamily::Arm32, 'P') => 64,
        (TargetFamily::Arm32, 'q') => 128,
        _ => return None,
    };
    Some(AsmRegisterView::Bits(bits))
}

fn vfp(operand: &AsmOperand) -> bool {
    match &operand.selected {
        Some(AsmOperandClass::Register(class)) => matches!(
            class,
            AsmRegisterClass::SReg
                | AsmRegisterClass::SRegLow16
                | AsmRegisterClass::DReg
                | AsmRegisterClass::DRegLow16
                | AsmRegisterClass::DRegLow8
                | AsmRegisterClass::QReg
                | AsmRegisterClass::QRegLow8
                | AsmRegisterClass::QRegLow4
        ),
        Some(AsmOperandClass::Explicit(register)) => register
            .canonical
            .is_some_and(|name| name.starts_with(['s', 'd', 'q'])),
        _ => false,
    }
}

fn asm_dialect(family: TargetFamily, dialect: AsmDialect) -> Option<AsmDialect> {
    match family {
        TargetFamily::X86 | TargetFamily::X86_64 => Some(dialect),
        TargetFamily::AArch64 | TargetFamily::Arm32 => None,
    }
}

impl TypeResolver {
    pub(super) fn asm_node(
        &mut self,
        asm: &ast::GnuAsm,
        labels: Vec<BindingId>,
    ) -> Result<AsmStatement, ResolveError> {
        let qualifier = |wanted: ast::AsmQualifier| {
            asm.qualifiers
                .iter()
                .any(|qualifier| qualifier.value == wanted)
        };
        let family = self.target_info().family;
        let mut node = AsmStatement {
            template: asm.template.value.clone(),
            volatile: qualifier(ast::AsmQualifier::Volatile),
            inline: qualifier(ast::AsmQualifier::Inline),
            goto: qualifier(ast::AsmQualifier::Goto),
            basic: asm.operands.is_none(),
            pieces: Vec::new(),
            outputs: Vec::new(),
            inputs: Vec::new(),
            clobbers: Vec::new(),
            labels,
        };
        let Some(operands) = &asm.operands else {
            return Ok(node);
        };
        let dialect = asm_dialect(family, self.dialect().options().asm_dialect);
        lower_pieces(&operands.pieces, dialect, family, &mut node.pieces);
        for output in &operands.outputs {
            let at = |error: ResolveError| error.at(output.expr.expansion);
            node.outputs.push(AsmOutput {
                name: operand_name(output),
                constraint: constraint(&output.constraint.value, family),
                read_write: matches!(
                    output.constraint.value.write_modifier(),
                    Some(ast::AsmConstraintModifier::ReadWrite)
                ),
                early_clobber: output.constraint.value.early_clobber(),
                place: self.place_id(&output.expr).map_err(at)?,
            });
        }
        for input in &operands.inputs {
            let at = |error: ResolveError| error.at(input.expr.expansion);
            let constraint = constraint(&input.constraint.value, family);
            let operand = if constraint.allows_memory() {
                let typed = self.typed(&input.expr).map_err(at)?;
                AsmInputOperand::Memory {
                    read: self.rvalue_type(typed),
                    place: self.place_id(&input.expr).map_err(at)?,
                    value: self.operand_id(&input.expr, Vec::new()),
                }
            } else {
                AsmInputOperand::Value(self.operand_id(&input.expr, Vec::new()).map_err(at)?)
            };
            node.inputs.push(AsmInput {
                name: operand_name(input),
                tied_output: input.constraint.value.tied_output(),
                constraint,
                operand,
            });
        }
        node.clobbers = operands
            .clobbers
            .iter()
            .map(|clobber| match &clobber.value {
                ast::AsmClobber::Memory => AsmClobber::Memory,
                ast::AsmClobber::Cc => AsmClobber::Cc,
                ast::AsmClobber::Unwind => AsmClobber::Unwind,
                ast::AsmClobber::Redzone => AsmClobber::Redzone,
                ast::AsmClobber::Register(reg) => AsmClobber::Register(register(reg)),
            })
            .collect();
        Ok(node)
    }

    pub(super) fn asm_operand_rule(
        &mut self,
        operand: &ast::AsmOperand,
        output: bool,
    ) -> Result<(), ResolveError> {
        let constraint = constraint(&operand.constraint.value, self.target_info().family);
        if !output && !constraint.allows_memory() {
            return Ok(());
        }
        let memory_only = constraint.memory_only();
        let typed = self.typed(&operand.expr)?;
        if !output && !typed.lvalue {
            return if memory_only
                && !(self.flavor().is_gcc() && self.gcc_memory_input(&operand.expr)?)
            {
                Err(ResolveError::Rejected(
                    "asm input with a memory-only constraint is not an lvalue",
                ))
            } else {
                Ok(())
            };
        }
        if memory_only && typed.bits.is_some() {
            return Err(ResolveError::Rejected("address of a bit-field"));
        }
        if memory_only && self.flavor().is_gcc() && self.register_variable(&operand.expr) {
            return Err(ResolveError::Rejected(
                "address of register variable requested",
            ));
        }
        Ok(())
    }

    fn register_variable(&self, mut expr: &ast::Expr) -> bool {
        while let ast::ExprKind::Paren(inner) = &expr.value {
            expr = inner;
        }
        matches!(expr.value, ast::ExprKind::Identifier(_))
            && self
                .references
                .get(&expr.id)
                .is_some_and(|id| self.entities.is_register(id))
    }

    fn gcc_memory_input(&mut self, expr: &ast::Expr) -> Result<bool, ResolveError> {
        let typed = self.typed(expr)?;
        match &expr.value {
            ast::ExprKind::Paren(inner) | ast::ExprKind::Comma { right: inner, .. } => {
                self.gcc_memory_input(inner)
            }
            ast::ExprKind::Conditional { .. } => Ok(!self.ctypes.is_void(typed.c)),
            ast::ExprKind::Cast { value, .. } => {
                let inner = self.typed(value)?.c;
                Ok(self.nop_conversion(typed.c, inner) && self.gcc_memory_input(value)?)
            }
            ast::ExprKind::StatementExpression(body) => {
                match super::expression::statement_expression_parts(body) {
                    (_, _, Some(result), _) => self.gcc_memory_input(result),
                    _ => Ok(false),
                }
            }
            _ => Ok(typed.lvalue && typed.bits.is_none() && !self.register_variable(expr)),
        }
    }

    fn nop_conversion(&self, outer: QualType, inner: QualType) -> bool {
        if self.ctypes.compatible_unqualified(outer, inner) {
            return true;
        }
        let precision = |ty: QualType| {
            if !self.ctypes.is_integer(ty) && !self.ctypes.is_pointer(ty) {
                return None;
            }
            let erased = self.ir_type(ty);
            match erased.integer_bits() {
                Some((width, _)) => Some(u64::from(width)),
                None => self
                    .storage(erased)
                    .ok()
                    .map(|storage| storage.size_bytes * 8),
            }
        };
        precision(outer).is_some_and(|bits| precision(inner) == Some(bits))
    }
}

fn constraint(constraint: &ast::AsmConstraint, family: TargetFamily) -> AsmConstraint {
    AsmConstraint {
        alternatives: constraint
            .alternatives
            .iter()
            .map(|alternative| AsmConstraintAlternative {
                modifiers: alternative.modifiers.iter().filter_map(modifier).collect(),
                location: match &alternative.location {
                    ast::AsmConstraintLocation::HardRegister(reg) => {
                        AsmConstraintLocation::HardRegister(register(reg))
                    }
                    ast::AsmConstraintLocation::Matching(index) => {
                        AsmConstraintLocation::Matching(*index)
                    }
                    ast::AsmConstraintLocation::Letters(letters) => {
                        AsmConstraintLocation::Letters {
                            letters: letters.clone(),
                            classes: classes(letters, family),
                        }
                    }
                },
            })
            .collect(),
    }
}

fn classes(letters: &str, family: TargetFamily) -> Vec<AsmOperandClass> {
    let x86 = family.is_x86();
    if let Some(condition) = flag_condition(family, letters) {
        return vec![AsmOperandClass::Flags(condition)];
    }
    let mut classes = Vec::new();
    let mut rest = letters;
    while let Some(first) = rest.chars().next() {
        let length = match first {
            'Y' | 'W' | 'j' | 'B' if x86 => 2,
            'U' if family == TargetFamily::AArch64 => 3,
            'U' if family == TargetFamily::Arm32 => 2,
            _ => 1,
        };
        let end = rest
            .char_indices()
            .nth(length)
            .map_or(rest.len(), |(index, _)| index);
        let (letter, tail) = rest.split_at(end);
        rest = tail;
        let class = match (family, letter) {
            (_, "#") => break,
            (_, "?" | "!" | "*" | "^" | "$") => continue,
            (_, "r") => AsmOperandClass::Register(AsmRegisterClass::Reg),
            (_, "l") if x86 => AsmOperandClass::Register(AsmRegisterClass::Reg),
            (_, "X") if x86 => {
                classes.extend([
                    AsmOperandClass::Immediate,
                    AsmOperandClass::Symbol,
                    AsmOperandClass::Register(AsmRegisterClass::Reg),
                    AsmOperandClass::Register(AsmRegisterClass::XmmReg),
                    AsmOperandClass::Memory,
                ]);
                continue;
            }
            (_, "A") if x86 => {
                classes.push(AsmOperandClass::Pair {
                    low: register_named("ax"),
                    high: register_named("dx"),
                });
                explicit("ax")
            }
            (_, "m" | "o" | "V") => AsmOperandClass::Memory,
            (_, "p") => AsmOperandClass::Register(AsmRegisterClass::Reg),
            (_, "n") => AsmOperandClass::Immediate,
            (_, "s") => AsmOperandClass::Symbol,
            (_, "Ws") if x86 => AsmOperandClass::Symbol,
            (_, "i") => {
                classes.extend([AsmOperandClass::Immediate, AsmOperandClass::Symbol]);
                continue;
            }
            (_, "g") => {
                classes.extend([
                    AsmOperandClass::Register(AsmRegisterClass::Reg),
                    AsmOperandClass::Memory,
                    AsmOperandClass::Immediate,
                    AsmOperandClass::Symbol,
                ]);
                continue;
            }
            (TargetFamily::X86, "q") => AsmOperandClass::Register(AsmRegisterClass::RegAbcd),
            (TargetFamily::X86, "R") => AsmOperandClass::Register(AsmRegisterClass::Reg),
            (TargetFamily::X86_64, "q") => AsmOperandClass::Register(AsmRegisterClass::Reg),
            (TargetFamily::X86_64, "R") => AsmOperandClass::Register(AsmRegisterClass::RegLegacy),
            (_, "Q") if x86 => AsmOperandClass::Register(AsmRegisterClass::RegAbcd),
            (_, "a") if x86 => explicit("ax"),
            (_, "b") if x86 => explicit("bx"),
            (_, "c") if x86 => explicit("cx"),
            (_, "d") if x86 => explicit("dx"),
            (_, "S") if x86 => explicit("si"),
            (_, "D") if x86 => explicit("di"),
            (_, "t") if x86 => explicit("st"),
            (_, "u") if x86 => explicit("st(1)"),
            (_, "Yz") if x86 => explicit("xmm0"),
            (_, "x" | "Yi" | "Yt" | "Y2") if x86 => {
                AsmOperandClass::Register(AsmRegisterClass::XmmReg)
            }
            (_, "Ym") if x86 => AsmOperandClass::Register(AsmRegisterClass::MmxReg),
            (_, "Yk") if x86 => AsmOperandClass::Register(AsmRegisterClass::KReg),
            (_, "v") if x86 => AsmOperandClass::Register(AsmRegisterClass::ZmmReg),
            (_, "k") if x86 => AsmOperandClass::Register(AsmRegisterClass::KReg),
            (_, "f") if x86 => AsmOperandClass::Register(AsmRegisterClass::X87Reg),
            (_, "y") if x86 => AsmOperandClass::Register(AsmRegisterClass::MmxReg),
            (_, "I" | "J" | "K" | "L" | "M" | "N" | "O" | "e" | "Z") if x86 => {
                AsmOperandClass::Immediate
            }
            (TargetFamily::AArch64, "w") => AsmOperandClass::Register(AsmRegisterClass::VReg),
            (TargetFamily::AArch64, "y") => AsmOperandClass::Register(AsmRegisterClass::VRegLow8),
            (TargetFamily::AArch64, "x") => AsmOperandClass::Register(AsmRegisterClass::VRegLow16),
            (TargetFamily::AArch64, "I" | "J" | "K" | "L" | "M" | "N" | "Z") => {
                AsmOperandClass::Immediate
            }
            (TargetFamily::AArch64, "S") => AsmOperandClass::Symbol,
            (TargetFamily::Arm32, "l") => AsmOperandClass::Register(AsmRegisterClass::Reg),
            (TargetFamily::Arm32, "t") => AsmOperandClass::Register(AsmRegisterClass::DRegLow16),
            (TargetFamily::Arm32, "w") => AsmOperandClass::Register(AsmRegisterClass::DReg),
            (TargetFamily::Arm32, "x") => AsmOperandClass::Register(AsmRegisterClass::DRegLow8),
            (TargetFamily::Arm32, "I" | "J" | "K" | "L" | "M") => AsmOperandClass::Immediate,
            (TargetFamily::Arm32, "Uv" | "Uy" | "Uq" | "Ut" | "Um" | "Un" | "Us") => {
                AsmOperandClass::Memory
            }
            (TargetFamily::AArch64 | TargetFamily::Arm32, "Q") => AsmOperandClass::Memory,
            _ => AsmOperandClass::Unresolved(letter.to_string()),
        };
        classes.push(class);
    }
    classes
}

fn explicit(name: &'static str) -> AsmOperandClass {
    AsmOperandClass::Explicit(register_named(name))
}

fn register_named(name: &'static str) -> AsmRegister {
    AsmRegister {
        spelling: name.to_string(),
        canonical: Some(name),
    }
}

fn modifier(modifier: &ast::AsmConstraintModifier) -> Option<AsmConstraintModifier> {
    match modifier {
        ast::AsmConstraintModifier::Overwrite
        | ast::AsmConstraintModifier::ReadWrite
        | ast::AsmConstraintModifier::EarlyClobber => None,
        ast::AsmConstraintModifier::Commutative => Some(AsmConstraintModifier::Commutative),
        ast::AsmConstraintModifier::Pic => Some(AsmConstraintModifier::Pic),
    }
}

pub(super) fn register(register: &ast::Register) -> AsmRegister {
    match register {
        ast::Register::X86(info) => AsmRegister {
            spelling: info.spelling.clone(),
            canonical: Some(info.canonical),
        },
        ast::Register::Aarch64(info) => AsmRegister {
            spelling: info.spelling.clone(),
            canonical: Some(info.canonical),
        },
        ast::Register::Arm(info) => AsmRegister {
            spelling: info.spelling.clone(),
            canonical: Some(info.canonical),
        },
        ast::Register::Other(spelling) => AsmRegister {
            spelling: spelling.clone(),
            canonical: None,
        },
    }
}
