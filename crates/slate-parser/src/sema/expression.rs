use super::builtins::{AlignBuiltin, ClangBuiltin, CustomBuiltin};
use super::ctype::convert::CastKind;
use super::ctype::{CTypeKind, CTypes, Extent, QualType};
use super::initializer::InitializerSource;
use super::numeric::{Context, ResolveError, conversion};
use super::operand::{Lvalue, Operand};
use super::typer::{Slot, Step, StepKind};
use super::types::TypeResolver;
use crate::ast::{Expr, ExprKind, NodeId, Span, StmtKind};
use crate::const_expr::{AssignOp, BinaryOp, UnaryOp};
use crate::diagnostics::Warning;
use crate::ir::*;
use foldhash::{HashMap, HashSet};
use rustc_apfloat::{
    Float,
    ieee::{Double, Half, Quad, Single, X87DoubleExtended},
};

pub(super) enum Projection {
    Place(Lvalue),
    Value(Operand),
}

pub(super) struct Lowerer {
    pub open_macros: Vec<crate::ast::MacroExpansionId>,
    pub macro_value_hole: Option<super::hir::ExprId>,
    pub context: Context,
    pub types: TypeResolver,
    pub module: Module,
    pub names: NameResolution,
    pub function_declarations: HashMap<BindingId, super::function::FunctionDeclarations>,
    pub builtin_declarations: HashMap<(&'static str, QualType), BindingId>,
    pub alias_annotations: HashMap<TypeId, Vec<(String, String)>>,
    pub alias_c_types: HashMap<TypeId, QualType>,
    pub next_id: u32,
    pub break_targets: Vec<BindingId>,
    pub continue_targets: Vec<BindingId>,
    pub seh_leave_targets: Vec<BindingId>,
    pub jump_targets: HashMap<NodeId, BindingId>,
    pub switches: Vec<BindingId>,
    pub in_function: bool,
    pub function_target: Vec<TargetFeature>,
    pub in_naked_function: bool,
    pub in_constant_initializer: bool,
    pub files: crate::files::Files,
    pub return_type: Option<QualType>,
    pub ms_asm_return: Vec<BindingId>,
    pub floating_pragmas: super::pragmas::FloatingPragmas,
    pub compound_start: bool,
    pub bare_weakrefs: HashSet<BindingId>,
    pub register_variables: HashMap<BindingId, AsmRegister>,
    pub defined_symbols: HashSet<BindingId>,
    pub nested_functions: Vec<super::nested::NestedScope>,
    pub(super) specializations: super::asm_constants::Specializations,
}

impl Lowerer {
    fn call(
        &mut self,
        e: &Expr,
        callee: Callee,
        signature: QualType,
        arguments: &[Expr],
    ) -> Result<Operand, ResolveError> {
        let (returned, ty, lowered) = self.call_arguments(e, signature, arguments)?;
        self.lowered_call(e, callee, signature, (returned, ty, lowered))
    }

    pub(super) fn lowered_call<T>(
        &mut self,
        e: &Span<T>,
        callee: Callee,
        signature: QualType,
        (returned, ty, lowered): (QualType, Type, Vec<Value>),
    ) -> Result<Operand, ResolveError> {
        let features = match &callee {
            Callee::Direct(id)
                if self
                    .builtin_declarations
                    .values()
                    .any(|builtin| builtin == id) =>
            {
                &[]
            }
            _ => self.function_target.as_slice(),
        };
        let abi = self.c_abi_signature(signature, &ty, Some(&lowered), features)?;
        Ok(self.operand(
            e,
            returned,
            ValueKind::Call {
                callee,
                signature: ty,
                abi,
                arguments: lowered,
            },
        ))
    }

    pub(super) fn call_arguments(
        &mut self,
        e: &Expr,
        signature: QualType,
        arguments: &[Expr],
    ) -> Result<(QualType, Type, Vec<Value>), ResolveError> {
        let (returned, params, _, _) = self
            .types
            .ctypes
            .function_parts(signature)
            .ok_or(ResolveError::Internal("non-function callee"))?;
        let params = params.to_vec();
        let ty = self.types.ir_type(signature);
        let Type::Function {
            parameters,
            variadic,
            prototyped,
            convention: _,
            ..
        } = &ty
        else {
            return Err(ResolveError::Internal("non-function callee"));
        };
        if *prototyped
            && (arguments.len() < parameters.len()
                || (!*variadic && arguments.len() != parameters.len()))
        {
            return Err(ResolveError::Internal("call argument count"));
        }
        let mut lowered = Vec::new();
        for (index, argument) in arguments.iter().enumerate() {
            let value = self.root(argument)?;
            let value = self.converted(e, Slot::Argument(index), value)?.value;
            let value = match (
                self.types.transparent_argument(e.id, index),
                params.get(index),
            ) {
                (Some(member), Some(&parameter)) => {
                    let to = self.types.ctypes.adjust_parameter(parameter);
                    self.value(
                        argument,
                        self.types.ir_type(to),
                        ValueKind::Aggregate {
                            members: vec![AggregateMember {
                                target: AggregateTarget::Field(member),
                                value,
                            }],
                            zero_fill: false,
                        },
                    )
                }
                _ => value,
            };
            lowered.push(value);
        }
        Ok((returned, ty, lowered))
    }

    pub(super) fn builtin_declaration(
        &mut self,
        e: &Expr,
        builtin: &'static ClangBuiltin,
        signature: QualType,
    ) -> Result<BindingId, ResolveError> {
        let declared = self.types.builtin_signature(builtin).unwrap_or(signature);
        let key = (builtin.name, declared);
        if let Some(&id) = self.builtin_declarations.get(&key) {
            return Ok(id);
        }
        let ty = self.types.ir_type(declared);
        let Type::Function {
            return_type,
            parameters,
            variadic,
            prototyped,
            convention: _,
            ..
        } = &ty
        else {
            return Err(ResolveError::Internal("non-function builtin"));
        };
        let fixed = parameters
            .iter()
            .map(|ty| {
                Span::new(
                    Parameter {
                        id: self.fresh(),
                        name: None,
                        ty: ty.clone(),
                        restrict: false,
                        is_const: false,
                        access: Access::default(),
                        array: None,
                    },
                    e.spelling,
                    e.expansion,
                )
                .with_provenance(e.provenance)
            })
            .collect();
        let parameters = if *prototyped {
            Parameters::Prototype {
                fixed,
                variadic: *variadic,
            }
        } else {
            Parameters::Unprototyped
        };
        let id = self.fresh();
        let function = Function {
            id,
            name: builtin.name.into(),
            parameters,
            return_type: return_type.as_deref().cloned(),
            abi: Some(self.abi_signature(&ty, None)?),
            linkage: Linkage::External,
            symbol: SymbolAttributes::default(),
            semantics: FunctionSemantics {
                noreturn: builtin.noreturn(self.types.flavor()),
                memory: builtin.memory_effects(self.types.flavor()),
                ..FunctionSemantics::default()
            },
            body: None,
            fallthrough: None,
        };
        let function = Span::new(function, e.spelling, e.expansion)
            .with_provenance(e.provenance)
            .with_macro_nesting(e.macro_nesting.clone());
        self.module
            .annotate(&function, builtin.declaration_metadata());
        self.module.functions.push(function);
        self.builtin_declarations.insert(key, id);
        Ok(id)
    }

    fn function_like_builtin(
        &mut self,
        e: &Expr,
        callee: &Expr,
        arguments: &[Expr],
    ) -> Result<Option<Operand>, ResolveError> {
        let Some((builtin, declaration)) = self.types.builtin_callee(callee, arguments) else {
            return Ok(None);
        };
        let name = builtin.name.to_owned();
        let custom = super::builtins::custom_builtin(builtin);
        if let Some(custom) = custom {
            let value = self.custom_builtin(e, custom, arguments)?;
            self.module
                .annotate(&value.value.node, [("c_builtin".into(), name)]);
            return Ok(Some(value));
        }
        self.types.typed(e)?;
        let Some(signature) = self.types.builtin_signature_of(e.id) else {
            return Ok(None);
        };
        if let Some(value) = self.folded_special_float(e, builtin, signature, arguments) {
            self.module
                .annotate(&value.value.node, [("c_builtin".into(), name)]);
            return Ok(Some(value));
        }
        let mut lowered = None;
        if let Some(expansion) = super::builtins::expansion(builtin) {
            let parts = self.call_arguments(e, signature, arguments)?;
            match self.expand_builtin(e, expansion, signature, parts)? {
                Ok(value) => {
                    self.module
                        .annotate(&value.value.node, [("c_builtin".into(), name)]);
                    return Ok(Some(value));
                }
                Err(parts) => lowered = Some(parts),
            }
        }
        let id = match declaration {
            Some(id) => id,
            None => self.builtin_declaration(e, builtin, signature)?,
        };
        let mut value = match lowered {
            Some(parts) => self.lowered_call(e, Callee::Direct(id), signature, parts)?,
            None => self.call(e, Callee::Direct(id), signature, arguments)?,
        };
        if matches!(builtin.record, "Assume" | "MSAssume")
            && let (
                ValueKind::Call {
                    arguments: lowered, ..
                },
                [argument],
            ) = (&mut value.value.node.value, arguments)
            && let Some(condition) = lowered.first_mut()
            && super::effects::has_effects(condition)
        {
            *condition = Value {
                ty: condition.ty.clone(),
                node: argument.derive(ValueKind::Constant(Number::Bool(true))),
            };
        }
        Ok(Some(value))
    }

    fn folded_special_float(
        &mut self,
        e: &Expr,
        builtin: &ClangBuiltin,
        signature: QualType,
        arguments: &[Expr],
    ) -> Option<Operand> {
        let special = match (builtin.record, arguments) {
            ("Inf" | "InfF16" | "HugeVal" | "HugeValF16", []) => None,
            ("Nan" | "NanF128" | "NanF16" | "IX86_BUILTIN_NANQ", [argument]) => {
                Some((false, argument))
            }
            ("Nans" | "IX86_BUILTIN_NANSQ", [argument]) => Some((true, argument)),
            _ => return None,
        };
        let nan = match special {
            Some((signaling, mut argument)) => {
                while let ExprKind::Paren(inner) = &argument.value {
                    argument = inner;
                }
                let ExprKind::StringLiteral(literal) = &argument.value else {
                    return None;
                };
                Some((signaling, nan_payload(&literal.code_units)?))
            }
            None => None,
        };
        let (returned, ..) = self.types.ctypes.function_parts(signature)?;
        let ty = self.types.ir_type(returned);
        let Type::Numeric(NumericType::Float(format)) = &ty else {
            return None;
        };
        let bits = match nan {
            Some((signaling, payload)) => nan_bits(*format, signaling, payload)?,
            None => infinity_bits(*format)?,
        };
        Some(Operand {
            c: returned,
            value: Value {
                ty,
                node: e.derive(ValueKind::Constant(Number::FloatBits(bits))),
            },
        })
    }

    fn custom_builtin(
        &mut self,
        e: &Expr,
        custom: CustomBuiltin,
        arguments: &[Expr],
    ) -> Result<Operand, ResolveError> {
        match custom {
            CustomBuiltin::Overflow(op) => self.overflow_builtin(e, op, arguments),
            CustomBuiltin::OverflowDiscard(op) => self.overflow_discard_builtin(e, op, arguments),
            CustomBuiltin::Align(kind) => self.align_builtin(e, kind, arguments),
            CustomBuiltin::ObjectSize { dynamic } => {
                self.object_size_builtin(e, dynamic, arguments)
            }
            CustomBuiltin::FloatClass(test) => {
                let [operand] = arguments else {
                    return Err(ResolveError::Internal("float class builtin arity"));
                };
                let operand = self.real_floating_operand(e, 0, operand)?;
                Ok(self.truth(
                    e,
                    ValueKind::FloatClass {
                        test,
                        operand: Box::new(operand.value),
                    },
                ))
            }
            CustomBuiltin::QuietCompare(op) => {
                let (left, right) = self.real_floating_pair(e, arguments)?;
                Ok(self.truth(
                    e,
                    ValueKind::Compare {
                        op,
                        left: Box::new(left.value),
                        right: Box::new(right.value),
                        exceptions: Some(Exceptions::Ignore),
                        reason: None,
                    },
                ))
            }
            CustomBuiltin::Unordered => {
                let (left, right) = self.real_floating_pair(e, arguments)?;
                let left = self.float_class_int(e, FloatClassTest::Nan, left.value)?;
                let right = self.float_class_int(e, FloatClassTest::Nan, right.value)?;
                Ok(self.either(e, left, right))
            }
            CustomBuiltin::LessGreater => {
                let (left, right) = self.real_floating_pair(e, arguments)?;
                let less = self.quiet_compare_int(e, CompareOp::Lt, &left, &right)?;
                let greater = self.quiet_compare_int(e, CompareOp::Gt, &left, &right)?;
                Ok(self.either(e, less, greater))
            }
            CustomBuiltin::InfSign => {
                let [operand] = arguments else {
                    return Err(ResolveError::Internal("float class builtin arity"));
                };
                let operand = self.real_floating_operand(e, 0, operand)?;
                let c = self.types.ctypes.int();
                let int = self.types.ir_type(c);
                let infinite = self.value(
                    e,
                    Type::Bool,
                    ValueKind::FloatClass {
                        test: FloatClassTest::Infinite,
                        operand: Box::new(operand.value.clone()),
                    },
                );
                let negative = self.value(
                    e,
                    Type::Bool,
                    ValueKind::FloatClass {
                        test: FloatClassTest::SignBit,
                        operand: Box::new(operand.value),
                    },
                );
                let minus_one = self.value(
                    e,
                    int.clone(),
                    ValueKind::Constant(Number::SignedInteger((-1).into())),
                );
                let one = self.value(
                    e,
                    int.clone(),
                    ValueKind::Constant(Number::Integer(1u32.into())),
                );
                let zero = self.value(e, int, ValueKind::Constant(Number::Integer(0u32.into())));
                let signed = self.value(
                    e,
                    self.types.ir_type(c),
                    ValueKind::Conditional {
                        condition: Box::new(negative),
                        then_value: Box::new(minus_one),
                        else_value: Box::new(one),
                    },
                );
                Ok(self.operand(
                    e,
                    c,
                    ValueKind::Conditional {
                        condition: Box::new(infinite),
                        then_value: Box::new(signed),
                        else_value: Box::new(zero),
                    },
                ))
            }
            CustomBuiltin::Complex => {
                let (real, imaginary) = self.real_floating_pair(e, arguments)?;
                let c = self.result(e)?;
                Ok(self.operand(
                    e,
                    c,
                    ValueKind::Aggregate {
                        members: vec![
                            AggregateMember {
                                target: AggregateTarget::Index(0),
                                value: real.value,
                            },
                            AggregateMember {
                                target: AggregateTarget::Index(1),
                                value: imaginary.value,
                            },
                        ],
                        zero_fill: false,
                    },
                ))
            }
            CustomBuiltin::FloatClassify => {
                let [nan, infinite, normal, subnormal, zero, value] = arguments else {
                    return Err(ResolveError::Internal("classification builtin arity"));
                };
                let value = self.real_floating_operand(e, 5, value)?;
                let c = self.types.ctypes.int();
                let int = self.types.ir_type(c);
                let selected = self.root(zero)?;
                let selected = self.converted(e, Slot::Argument(4), selected)?;
                let mut selected = selected.value;
                for (index, test, arm) in [
                    (3, FloatClassTest::Subnormal, subnormal),
                    (2, FloatClassTest::Normal, normal),
                    (1, FloatClassTest::Infinite, infinite),
                    (0, FloatClassTest::Nan, nan),
                ] {
                    let condition = self.value(
                        e,
                        Type::Bool,
                        ValueKind::FloatClass {
                            test,
                            operand: Box::new(value.value.clone()),
                        },
                    );
                    let arm = self.root(arm)?;
                    let arm = self.converted(e, Slot::Argument(index), arm)?;
                    selected = self.value(
                        e,
                        int.clone(),
                        ValueKind::Conditional {
                            condition: Box::new(condition),
                            then_value: Box::new(arm.value),
                            else_value: Box::new(selected),
                        },
                    );
                }
                Ok(self.operand(e, c, selected.node.value))
            }
            CustomBuiltin::Shuffle => self.shuffle_builtin(e, arguments),
            CustomBuiltin::GccShuffle => self.gcc_shuffle_builtin(e, arguments),
            CustomBuiltin::AddressOf => {
                let [operand] = arguments else {
                    return Err(ResolveError::Internal("addressof builtin arity"));
                };
                let place = self.root_place(operand)?;
                if matches!(place.kind, PlaceKind::Field { bits: Some(_), .. }) {
                    return Err(ResolveError::Internal("address of a bit-field"));
                }
                if temporary_rooted(&place.place) {
                    return Err(ResolveError::Internal("address of a temporary"));
                }
                let c = self.result(e)?;
                Ok(self.operand(e, c, ValueKind::AddressOf(place.place)))
            }
            CustomBuiltin::CountedByRef => {
                let [argument] = arguments else {
                    return Err(ResolveError::Internal("counted_by_ref builtin arity"));
                };
                let c = self.result(e)?;
                let Some(counted) = self.types.counted_by_ref(argument)? else {
                    return Ok(self.operand(e, c, ValueKind::Null));
                };
                let counter = self.root_counter(argument, &counted.counter)?;
                Ok(self.operand(e, c, ValueKind::AddressOf(counter.place)))
            }
            CustomBuiltin::ClassifyType => {
                let [operand] = arguments else {
                    return Err(ResolveError::Internal("classify builtin arity"));
                };
                let (resolved, _) = self.operand_type(operand)?;
                let resolved = self.types.ctypes.lvalue_conversion(resolved);
                let class = type_class(&self.types.ctypes, resolved)
                    .ok_or(ResolveError::Unimplemented("classify builtin operand"))?;
                let c = self.result(e)?;
                let number = match u32::try_from(class) {
                    Ok(class) => Number::Integer(class.into()),
                    Err(_) => Number::SignedInteger(class.into()),
                };
                Ok(self.operand(e, c, ValueKind::Constant(number)))
            }
            CustomBuiltin::ClearPadding => {
                let [operand] = arguments else {
                    return Err(ResolveError::Internal("clear_padding builtin arity"));
                };
                let pointer = self.root(operand)?;
                let c = self.result(e)?;
                Ok(self.operand(
                    e,
                    c,
                    ValueKind::Intrinsic {
                        name: "slate.clear_padding".into(),
                        arguments: vec![pointer.value],
                    },
                ))
            }
            CustomBuiltin::Seh(intrinsic) => {
                let c = self.result(e)?;
                Ok(self.operand(e, c, ValueKind::Seh(intrinsic)))
            }
            CustomBuiltin::CfString => self.cf_string(e, arguments),
            CustomBuiltin::MsVaStart => {
                let [list, ..] = arguments else {
                    return Err(ResolveError::Internal("__va_start builtin arity"));
                };
                let pointer = self.root(list)?;
                let list = self.deref(pointer)?.place;
                let c = self.result(e)?;
                Ok(self.operand(
                    e,
                    c,
                    ValueKind::VaStart {
                        list,
                        convention: VaConvention::Target,
                    },
                ))
            }
            CustomBuiltin::Noop => {
                let c = self.result(e)?;
                Ok(self.operand(e, c, ValueKind::Constant(Number::Integer(0u32.into()))))
            }
            CustomBuiltin::NontemporalLoad => {
                let [pointer] = arguments else {
                    return Err(ResolveError::Internal("nontemporal builtin arity"));
                };
                let pointer = self.root(pointer)?;
                let lvalue = self.deref(pointer)?;
                self.read(e, lvalue)
            }
            CustomBuiltin::NontemporalStore => {
                let [value, pointer] = arguments else {
                    return Err(ResolveError::Internal("nontemporal builtin arity"));
                };
                let value = self.root(value)?;
                let value = self.converted(e, Slot::Argument(0), value)?;
                let pointer = self.root(pointer)?;
                let place = self.deref(pointer)?.place;
                let store = self.operand(
                    e,
                    value.c,
                    ValueKind::Store {
                        ordering: place.implicit_ordering(),
                        place,
                        value: Box::new(value.value),
                    },
                );
                Ok(self.voided(e, store))
            }
        }
    }

    fn cf_string(&mut self, e: &Expr, arguments: &[Expr]) -> Result<Operand, ResolveError> {
        let [argument] = arguments else {
            return Err(ResolveError::Internal("CFString builtin arity"));
        };
        let length = cf_string_units(argument)
            .ok_or(ResolveError::Internal("CFString literal"))?
            .len();
        let string = self.root_place(argument)?;
        let string = self.read(argument, string)?;
        let c = self.result(e)?;
        let record = self
            .types
            .ctypes
            .pointee(c)
            .ok_or(ResolveError::Internal("CFString result is not a pointer"))?;
        let record_ty = self.types.ir_type(record);
        let int = self.types.ctypes.int();
        let int_ty = self.types.ir_type(int);
        let long = self.types.ctypes.qual(CTypeKind::Int {
            rank: super::ctype::IntRank::Long,
            signed: true,
        });
        let long_ty = self.types.ir_type(long);
        let class_pointer = self
            .types
            .ctypes
            .pointer(int.with(super::ctype::Qualifiers {
                is_const: true,
                ..super::ctype::Qualifiers::NONE
            }));
        let class_pointer_ty = self.types.ir_type(class_pointer);
        let class_id = self.cf_class_reference(e);
        let class = self.value(
            e,
            class_pointer_ty,
            ValueKind::ArrayDecay {
                place: Place::new(
                    Type::Array {
                        element: Box::new(int_ty.clone()),
                        length: None,
                    },
                    PlaceKind::Binding(class_id),
                    Access::default(),
                ),
                length: None,
            },
        );
        let flags = self.value(
            e,
            int_ty,
            ValueKind::Constant(Number::SignedInteger(1992.into())),
        );
        let length = self.value(
            e,
            long_ty,
            ValueKind::Constant(Number::SignedInteger(length.into())),
        );
        let members = [class, flags, string.value, length]
            .into_iter()
            .enumerate()
            .map(|(index, value)| AggregateMember {
                target: AggregateTarget::Field(index),
                value,
            })
            .collect();
        let initializer = self.value(
            e,
            record_ty.clone(),
            ValueKind::Aggregate {
                members,
                zero_fill: false,
            },
        );
        let id = self.fresh();
        self.module.globals.push(e.derive(Global {
            variable: Variable {
                id,
                name: format!("_unnamed_cfstring_{}", id.0),
                ty: record_ty.clone(),
                storage: StorageDuration::Static,
                restrict: false,
                is_const: false,
                access: Access::default(),
                constexpr: false,
                alignment: None,
                cleanup: None,
                register: None,
                initializer: Some(initializer),
                auto_init: None,
                byref: false,
            },
            linkage: Linkage::Internal,
            symbol: SymbolAttributes::default(),
            definition: true,
            common: false,
        }));
        let place = Place::new(record_ty, PlaceKind::Binding(id), Access::default());
        Ok(self.operand(e, c, ValueKind::AddressOf(place)))
    }

    fn cf_class_reference(&mut self, e: &Expr) -> BindingId {
        const NAME: &str = "__CFConstantStringClassReference";
        if let Some(global) = self
            .module
            .globals
            .iter()
            .find(|global| global.value.variable.name == NAME)
        {
            return global.value.variable.id;
        }
        let int = self.types.ctypes.int();
        let element = self.types.ir_type(int);
        let id = self.fresh();
        self.module.globals.push(e.derive(Global {
            variable: Variable {
                id,
                name: NAME.into(),
                ty: Type::Array {
                    element: Box::new(element),
                    length: None,
                },
                storage: StorageDuration::Static,
                restrict: false,
                is_const: false,
                access: Access::default(),
                constexpr: false,
                alignment: None,
                cleanup: None,
                register: None,
                initializer: None,
                auto_init: None,
                byref: false,
            },
            linkage: Linkage::External,
            symbol: SymbolAttributes::default(),
            definition: false,
            common: false,
        }));
        id
    }

    fn source_location(
        &mut self,
        e: &Expr,
        callee: &Expr,
        builtin: SourceLocationBuiltin,
    ) -> Result<Operand, ResolveError> {
        let file = callee.spelling.file;
        match builtin {
            SourceLocationBuiltin::Line | SourceLocationBuiltin::Column => {
                let (line, column) = self
                    .files
                    .position(file, callee.spelling.offset)
                    .ok_or(ResolveError::Internal("unknown source position"))?;
                let n = match builtin {
                    SourceLocationBuiltin::Line => line,
                    _ => column,
                };
                let c = self.types.ctypes.int();
                let value = i64::try_from(n.saturating_add(1))
                    .map_err(|_| ResolveError::Internal("source location out of range"))?;
                Ok(self.operand(
                    e,
                    c,
                    ValueKind::Constant(Number::SignedInteger(value.into())),
                ))
            }
            SourceLocationBuiltin::File
            | SourceLocationBuiltin::FileName
            | SourceLocationBuiltin::Function => {
                let text = match builtin {
                    SourceLocationBuiltin::Function => self
                        .types
                        .function_names
                        .as_ref()
                        .map(|names| names.plain.clone())
                        .unwrap_or_default(),
                    SourceLocationBuiltin::FileName => {
                        let path = self
                            .files
                            .get_path(file)
                            .ok_or(ResolveError::Internal("unknown source file"))?;
                        path.file_name().map_or_else(
                            || crate::files::display_path(path),
                            |name| name.to_string_lossy().into_owned(),
                        )
                    }
                    _ => {
                        let path = self
                            .files
                            .get_path(file)
                            .ok_or(ResolveError::Internal("unknown source file"))?;
                        crate::files::display_path(path)
                    }
                };
                let lvalue = self.string_global(e, &text)?;
                self.read(e, lvalue)
            }
        }
    }

    fn string_global(&mut self, e: &Expr, text: &str) -> Result<Lvalue, ResolveError> {
        let mut units: Vec<u32> = text.bytes().map(u32::from).collect();
        units.push(0);
        let char_type = self.types.ctypes.qual(CTypeKind::Char);
        let c = self.types.ctypes.qual(CTypeKind::Array {
            element: char_type,
            extent: super::ctype::Extent::Fixed(units.len() as u64),
        });
        Ok(self.code_unit_global(e, c, units))
    }

    pub(super) fn code_unit_global<T>(
        &mut self,
        e: &Span<T>,
        c: QualType,
        units: Vec<u32>,
    ) -> Lvalue {
        let ty = self.types.ir_type(c);
        let id = self.fresh();
        let initializer = self.value(e, ty.clone(), ValueKind::CodeUnits(units));
        self.module.globals.push(e.derive(Global {
            variable: Variable {
                id,
                name: format!(".str{}", id.0),
                ty: ty.clone(),
                storage: StorageDuration::Static,
                restrict: false,
                is_const: false,
                access: Access::default(),
                constexpr: false,
                alignment: None,
                cleanup: None,
                register: None,
                initializer: Some(initializer),
                auto_init: None,
                byref: false,
            },
            linkage: Linkage::Internal,
            symbol: SymbolAttributes::default(),
            definition: true,
            common: false,
        }));
        Lvalue {
            c,
            place: Place::new(ty, PlaceKind::Binding(id), Access::default()),
        }
    }

    fn overflow_builtin(
        &mut self,
        e: &Expr,
        op: ArithOp,
        arguments: &[Expr],
    ) -> Result<Operand, ResolveError> {
        let [left, right, result] = arguments else {
            return Err(ResolveError::Internal("overflow builtin argument count"));
        };
        let left = self.root(left)?;
        let right = self.root(right)?;
        let pointer = self.root(result)?;
        let result = self.deref(pointer)?;
        if !self.types.ctypes.is_integer(left.c)
            || !self.types.ctypes.is_integer(right.c)
            || !self.types.ctypes.is_integer(result.c)
        {
            return Err(ResolveError::Internal("overflow builtin operand type"));
        }
        let c = self.types.ctypes.qual(CTypeKind::Bool);
        Ok(self.operand(
            e,
            c,
            ValueKind::Overflow {
                op,
                left: Box::new(left.value),
                right: Box::new(right.value),
                result: OverflowResult::Store(result.place),
            },
        ))
    }

    fn overflow_discard_builtin(
        &mut self,
        e: &Expr,
        op: ArithOp,
        arguments: &[Expr],
    ) -> Result<Operand, ResolveError> {
        let [left, right, result] = arguments else {
            return Err(ResolveError::Internal("overflow builtin argument count"));
        };
        let left = self.root(left)?;
        let right = self.root(right)?;
        let result = self.root(result)?;
        let c = self.types.ctypes.qual(CTypeKind::Bool);
        let overflow = self.operand(
            e,
            c,
            ValueKind::Overflow {
                op,
                left: Box::new(left.value),
                right: Box::new(right.value),
                result: OverflowResult::Discard(result.value.ty.clone()),
            },
        );
        if !super::effects::has_effects(&result.value) {
            return Ok(
                match super::fold::integer_constant(&overflow.value, self.types.fold_target()) {
                    Some(n) => self.operand(
                        e,
                        c,
                        ValueKind::Constant(Number::Bool(n.sign() != num_bigint::Sign::NoSign)),
                    ),
                    None => overflow,
                },
            );
        }
        let ty = overflow.value.ty.clone();
        Ok(Operand {
            c,
            value: Value {
                ty,
                node: e.derive(ValueKind::Sequence {
                    left: Box::new(result.value),
                    right: Box::new(overflow.value),
                }),
            },
        })
    }

    fn object_size_builtin(
        &mut self,
        e: &Expr,
        dynamic: bool,
        arguments: &[Expr],
    ) -> Result<Operand, ResolveError> {
        let [pointer, kind] = arguments else {
            return Err(ResolveError::Internal("object size builtin arity"));
        };
        let kind = u8::try_from(self.types.constant_integer(kind)?)
            .map_err(|_| ResolveError::Internal("object size type"))?;
        let c = self.result(e)?;
        let argument = pointer;
        let pointer = self.root(pointer)?;
        let minimum = kind & 2 != 0;
        let unknown = if minimum {
            0u32.into()
        } else {
            (num_bigint::BigUint::from(1u8) << self.types.fold_target().pointer_width) - 1u8
        };
        let size = if super::effects::has_effects(&pointer.value) {
            Some(unknown)
        } else if let Some(size) = self.types.folded_object_size(&pointer.value, kind) {
            Some(size.into())
        } else if kind == 3 && !self.types.flavor().is_gcc() {
            Some(unknown)
        } else {
            None
        };
        if let Some(size) = size {
            return Ok(self.operand(e, c, ValueKind::Constant(Number::Integer(size))));
        }
        if kind < 3
            && let Some(size) = self.counted_object_size(e, c, argument)?
        {
            return Ok(size);
        }
        let flag = |this: &Self, value| {
            this.value(e, Type::Bool, ValueKind::Constant(Number::Bool(value)))
        };
        let arguments = vec![
            pointer.value,
            flag(self, minimum),
            flag(self, false),
            flag(self, dynamic),
        ];
        Ok(self.operand(
            e,
            c,
            ValueKind::Intrinsic {
                name: "llvm.objectsize".into(),
                arguments,
            },
        ))
    }

    fn counted_object_size(
        &mut self,
        e: &Expr,
        c: QualType,
        argument: &Expr,
    ) -> Result<Option<Operand>, ResolveError> {
        let argument = strip_parens(argument);
        let (member, index) = match &argument.value {
            ExprKind::Unary {
                op: UnaryOp::AddrOf,
                operand,
            } => match &strip_parens(operand).value {
                ExprKind::Index { base, index } => (base, Some(index)),
                _ => return Ok(None),
            },
            _ => (argument, None),
        };
        let Ok(Some(counted)) = self.types.counted_by_ref(member) else {
            return Ok(None);
        };
        let member_c = self.types.expression_type(member)?;
        let Some((element_c, Extent::Incomplete)) = self.types.ctypes.element(member_c) else {
            return Ok(None);
        };
        let counter = self.root_counter(member, &counted.counter)?;
        let wide = self.types.ctypes.qual(CTypeKind::Int {
            rank: super::ctype::IntRank::LongLong,
            signed: true,
        });
        let widen = |this: &mut Self, operand| {
            this.apply_conversion(
                CastKind::Arithmetic,
                operand,
                wide,
                ConversionReason::Explicit,
            )
        };
        let counter = self.read(member, counter)?;
        let mut remaining = widen(self, counter)?;
        if let Some(index) = index {
            let index = self.root(index)?;
            let index = widen(self, index)?;
            remaining = self.wrapping_arith(e, wide, ArithOp::Sub, remaining.value, index.value);
        }
        if super::effects::has_effects(&remaining.value) {
            return Ok(None);
        }
        let element_size = self
            .types
            .sizeof_storage(self.types.ir_type(element_c), false)?
            .size_bytes;
        let element_size = self.operand(
            e,
            wide,
            ValueKind::Constant(Number::Integer(element_size.into())),
        );
        let bytes = self.operand(
            e,
            wide,
            ValueKind::Arith {
                op: ArithOp::Mul,
                left: Box::new(remaining.value),
                right: Box::new(element_size.value),
                semantics: ArithSema::Integer {
                    overflow: Overflow::Wrap,
                },
            },
        );
        let mut captures = Vec::new();
        let bytes = self.bind_once(bytes, &mut captures);
        let read = |this: &mut Self| {
            this.operand(
                e,
                wide,
                ValueKind::Read {
                    place: bytes.clone(),
                    ordering: None,
                },
            )
        };
        let zero = self.flag_constant(e, wide, 0);
        let checked = read(self);
        let bool_c = self.types.ctypes.qual(CTypeKind::Bool);
        let negative = self.operand(
            e,
            bool_c,
            ValueKind::Compare {
                op: CompareOp::Lt,
                left: Box::new(checked.value),
                right: Box::new(zero.value),
                exceptions: None,
                reason: None,
            },
        );
        let empty = self.flag_constant(e, c, 0);
        let bytes = read(self);
        let bytes =
            self.apply_conversion(CastKind::Arithmetic, bytes, c, ConversionReason::Explicit)?;
        let size = self.operand(
            e,
            c,
            ValueKind::Conditional {
                condition: Box::new(negative.value),
                then_value: Box::new(empty.value),
                else_value: Box::new(bytes.value),
            },
        );
        Ok(Some(Operand {
            c,
            value: self.captured(e, captures, size.value),
        }))
    }

    fn align_builtin(
        &mut self,
        e: &Expr,
        kind: AlignBuiltin,
        arguments: &[Expr],
    ) -> Result<Operand, ResolveError> {
        let [value, alignment] = arguments else {
            return Err(ResolveError::Internal("alignment builtin arity"));
        };
        let value = self.root(value)?;
        let alignment = self.root(alignment)?;
        let value_c = self.types.ctypes.unqualified(value.c);
        let pointer = self.types.ctypes.is_pointer(value_c);
        let int_c = if pointer {
            self.types.ctypes.size_type(&self.context.target)
        } else {
            value_c
        };
        let mut captures = Vec::new();
        let alignment = self.apply_conversion(
            CastKind::Arithmetic,
            alignment,
            int_c,
            ConversionReason::Explicit,
        )?;
        let one = self.flag_constant(e, int_c, 1);
        let mask = self.wrapping_arith(e, int_c, ArithOp::Sub, alignment.value, one.value);
        let mask = self.bind_once(mask, &mut captures);
        let read = |this: &mut Self, c, place: &Place| {
            this.operand(
                e,
                c,
                ValueKind::Read {
                    place: place.clone(),
                    ordering: None,
                },
            )
        };
        let bound = pointer.then(|| self.bind_once(value.clone(), &mut captures));
        let source = match &bound {
            Some(place) => {
                let pointer = read(self, value_c, place);
                self.apply_conversion(
                    CastKind::PtrToInt,
                    pointer,
                    int_c,
                    ConversionReason::Explicit,
                )?
            }
            None => value,
        };
        let inverted = |this: &mut Self| {
            let mask = read(this, int_c, &mask);
            this.operand(
                e,
                int_c,
                ValueKind::Unary {
                    op: UnaryArithOp::Not,
                    operand: Box::new(mask.value),
                    semantics: ArithSema::Exact,
                },
            )
        };
        let result = match kind {
            AlignBuiltin::IsAligned => {
                let low_mask = read(self, int_c, &mask);
                let low = self.wrapping_arith(e, int_c, ArithOp::And, source.value, low_mask.value);
                let zero = self.flag_constant(e, int_c, 0);
                let c = self.types.ctypes.qual(CTypeKind::Bool);
                return Ok(Operand {
                    c,
                    value: {
                        let compare = self.operand(
                            e,
                            c,
                            ValueKind::Compare {
                                op: CompareOp::Eq,
                                left: Box::new(low.value),
                                right: Box::new(zero.value),
                                exceptions: None,
                                reason: None,
                            },
                        );
                        self.captured(e, captures, compare.value)
                    },
                });
            }
            AlignBuiltin::Down if bound.is_some() => {
                let low_mask = read(self, int_c, &mask);
                self.wrapping_arith(e, int_c, ArithOp::And, source.value, low_mask.value)
            }
            AlignBuiltin::Down => {
                let high = inverted(self);
                self.wrapping_arith(e, int_c, ArithOp::And, source.value, high.value)
            }
            AlignBuiltin::Up => {
                let add_mask = read(self, int_c, &mask);
                let rounded =
                    self.wrapping_arith(e, int_c, ArithOp::Add, source.value, add_mask.value);
                let high = inverted(self);
                let aligned =
                    self.wrapping_arith(e, int_c, ArithOp::And, rounded.value, high.value);
                match &bound {
                    Some(place) => {
                        let pointer = read(self, value_c, place);
                        let original = self.apply_conversion(
                            CastKind::PtrToInt,
                            pointer,
                            int_c,
                            ConversionReason::Explicit,
                        )?;
                        self.wrapping_arith(e, int_c, ArithOp::Sub, aligned.value, original.value)
                    }
                    None => aligned,
                }
            }
        };
        let Some(place) = bound else {
            return Ok(Operand {
                c: value_c,
                value: self.captured(e, captures, result.value),
            });
        };
        let pointee = self
            .types
            .ctypes
            .pointee(value_c)
            .ok_or(ResolveError::Internal("alignment builtin pointer"))?;
        let quals = self.types.ctypes.quals(pointee);
        let byte = self.types.ctypes.qual(CTypeKind::UChar);
        let byte_pointer = self.types.ctypes.pointer(byte.with(quals));
        let pointer = read(self, value_c, &place);
        let base = self.apply_conversion(
            CastKind::Pointer,
            pointer,
            byte_pointer,
            ConversionReason::Explicit,
        )?;
        let moved = self.operand(
            e,
            byte_pointer,
            ValueKind::PointerOffset {
                pointer: Box::new(base.value),
                amount: Box::new(result.value),
                subtract: kind == AlignBuiltin::Down,
                element: Type::integer(8, false),
                overflow: Overflow::Wrap,
            },
        );
        let moved = self.apply_conversion(
            CastKind::Pointer,
            moved,
            value_c,
            ConversionReason::Explicit,
        )?;
        Ok(Operand {
            c: value_c,
            value: self.captured(e, captures, moved.value),
        })
    }

    fn float_class_int(
        &mut self,
        e: &Expr,
        test: FloatClassTest,
        operand: Value,
    ) -> Result<Value, ResolveError> {
        let value = self.value(
            e,
            Type::Bool,
            ValueKind::FloatClass {
                test,
                operand: Box::new(operand),
            },
        );
        self.promote_truth(value)
    }

    fn quiet_compare_int(
        &mut self,
        e: &Expr,
        op: CompareOp,
        left: &Operand,
        right: &Operand,
    ) -> Result<Value, ResolveError> {
        let value = self.value(
            e,
            Type::Bool,
            ValueKind::Compare {
                op,
                left: Box::new(left.value.clone()),
                right: Box::new(right.value.clone()),
                exceptions: Some(Exceptions::Ignore),
                reason: None,
            },
        );
        self.promote_truth(value)
    }

    pub(super) fn constant_condition(&mut self, condition: &Expr) -> Option<bool> {
        self.types.constant_condition(condition)
    }

    fn promote_truth(&mut self, value: Value) -> Result<Value, ResolveError> {
        let int = self.context.int_type();
        self.context
            .emit_arithmetic_conversion(value, int, ConversionReason::Promotion)
    }

    fn either(&mut self, e: &Expr, left: Value, right: Value) -> Operand {
        let c = self.types.ctypes.int();
        self.operand(
            e,
            c,
            ValueKind::Arith {
                op: ArithOp::Or,
                left: Box::new(left),
                right: Box::new(right),
                semantics: ArithSema::Exact,
            },
        )
    }

    fn real_floating_operand(
        &mut self,
        e: &Expr,
        index: usize,
        argument: &Expr,
    ) -> Result<Operand, ResolveError> {
        let operand = self.root(argument)?;
        self.converted(e, Slot::Argument(index), operand)
    }

    fn real_floating_pair(
        &mut self,
        e: &Expr,
        arguments: &[Expr],
    ) -> Result<(Operand, Operand), ResolveError> {
        let [left, right] = arguments else {
            return Err(ResolveError::Internal("float class builtin arity"));
        };
        let left = self.real_floating_operand(e, 0, left)?;
        let right = self.real_floating_operand(e, 1, right)?;
        Ok((left, right))
    }

    pub(super) fn builtin_operand(
        &mut self,
        e: &Expr,
        kind: CTypeKind,
        value: ValueKind,
    ) -> Operand {
        let c = self.types.ctypes.qual(kind);
        self.operand(e, c, value)
    }
    pub(super) fn operand<T>(&mut self, e: &Span<T>, c: QualType, kind: ValueKind) -> Operand {
        let value = self.value(e, self.types.ir_type(c), kind);
        self.types.record_c_type(&value.node, c);
        Operand { value, c }
    }

    #[expect(
        slate::sensitive_wildcard,
        reason = "the types gcc folds to a known constant at -O1 are listed; any other type keeps the query at run time, which is always correct"
    )]
    fn statically_known_query(&self, operand: &Value) -> bool {
        self.types.dialect().options().codegen.optimization
            != crate::compiler_options::Optimization::None
            && matches!(
                operand.ty,
                Type::Bool
                    | Type::Numeric(
                        NumericType::Integer {
                            bit_precise: false,
                            ..
                        } | NumericType::Float(FloatType::F32 | FloatType::F64)
                    )
            )
            && !super::effects::has_effects(operand)
    }

    pub(super) fn truth<T>(&mut self, e: &Span<T>, kind: ValueKind) -> Operand {
        Operand {
            value: self.value(e, Type::Bool, kind),
            c: self.types.ctypes.int(),
        }
    }

    pub(super) fn convert_recorded(
        &mut self,
        e: &Expr,
        value: Operand,
        to: QualType,
        reason: ConversionReason,
    ) -> Result<Operand, ResolveError> {
        let conversion = *self
            .types
            .conversions
            .get(&e.id)
            .ok_or(ResolveError::Internal(
                "conversion not recorded by the checker",
            ))?;
        self.apply_conversion(conversion.kind, value, to, reason)
    }

    pub(super) fn converted(
        &mut self,
        owner: &Expr,
        slot: Slot,
        value: Operand,
    ) -> Result<Operand, ResolveError> {
        let steps = self.operand_steps(owner, slot)?;
        self.apply_steps(value, &steps)
    }

    pub(super) fn converted_at<T>(
        &mut self,
        owner: &Span<T>,
        slot: Slot,
        value: Operand,
    ) -> Result<Operand, ResolveError> {
        let steps = self
            .types
            .slot_steps(owner.id, slot)
            .ok_or(ResolveError::Internal(
                "operand conversion not recorded by the checker",
            ))?;
        self.apply_steps(value, &steps)
    }

    fn operand_steps(&mut self, owner: &Expr, slot: Slot) -> Result<Vec<Step>, ResolveError> {
        if let Some(steps) = self.types.slot_steps(owner.id, slot) {
            return Ok(steps);
        }
        self.types.typed(owner)?;
        self.types
            .slot_steps(owner.id, slot)
            .ok_or(ResolveError::Internal(
                "operand conversion not recorded by the checker",
            ))
    }

    pub(super) fn apply_steps(
        &mut self,
        mut value: Operand,
        steps: &[Step],
    ) -> Result<Operand, ResolveError> {
        for step in steps {
            value = match step.kind {
                StepKind::Arithmetic => {
                    self.types
                        .arithmetic_conversion(&self.context, value, step.to, step.reason)?
                }
                StepKind::Cast(kind) => self.apply_conversion(kind, value, step.to, step.reason)?,
            };
        }
        Ok(value)
    }

    pub(super) fn apply_conversion(
        &mut self,
        kind: CastKind,
        value: Operand,
        to: QualType,
        reason: ConversionReason,
    ) -> Result<Operand, ResolveError> {
        let c = self.types.ctypes.unqualified(to);
        let hole = (matches!(kind, CastKind::Identity | CastKind::Arithmetic)
            && reason == ConversionReason::Explicit
            && is_plain_integer(&value.value.ty))
        .then(|| written_cast_hole(&value.value, &self.module.macro_values))
        .flatten();
        let converted = Operand {
            value: self.emit_cast(kind, value, c, reason)?,
            c,
        };
        if let Some((expansion, operand)) = hole
            && is_plain_integer(&converted.value.ty)
        {
            self.module.macro_written_casts.insert(
                converted.value.node.id,
                WrittenCast {
                    expansion,
                    ty: converted.value.ty.clone(),
                    operand,
                },
            );
        }
        self.types.record_operand_c_type(&converted);
        Ok(converted)
    }

    fn emit_cast(
        &mut self,
        kind: CastKind,
        value: Operand,
        to: QualType,
        reason: ConversionReason,
    ) -> Result<Value, ResolveError> {
        let ty = self.types.ir_type(to);
        if matches!(kind, CastKind::Identity | CastKind::Arithmetic)
            && let Some((kept, semantics)) = self.types.kept_integer_conversion(&value, to)
        {
            return Ok(conversion(value.value, ty, kept, reason, semantics));
        }
        let value = value.value;
        match kind {
            CastKind::Identity => self.emit_convert_to(value, to, reason),
            CastKind::RecordCopy => {
                let node = value.node.clone();
                Ok(self.value(
                    &node,
                    ty,
                    ValueKind::Copy {
                        operand: Box::new(value),
                        reason,
                    },
                ))
            }
            CastKind::Arithmetic => {
                if ty == Type::Bool {
                    return self.condition(value, Some(reason));
                }
                self.context.emit_arithmetic_conversion(value, ty, reason)
            }
            CastKind::Vector => self.context.vector_convert(value, ty, reason),
            CastKind::EnumToInt(tail) => {
                let integer = Operand {
                    value: self.enum_integer(value),
                    c: to,
                };
                self.emit_cast(tail.kind(), integer, to, reason)
            }
            CastKind::IntToEnum => {
                let underlying = self
                    .types
                    .ctypes
                    .enum_underlying(to)
                    .ok_or(ResolveError::Internal("enum without an underlying type"))?;
                let underlying_type = self.types.ir_type(underlying);
                let value = match value.ty {
                    Type::Pointer { .. } if underlying_type != Type::Bool => {
                        let node = value.node.clone();
                        self.value(
                            &node,
                            underlying_type,
                            ValueKind::Convert {
                                kind: ConversionKind::PtrToInt,
                                operand: Box::new(value),
                                reason,
                                semantics: ConversionSema::Exact,
                            },
                        )
                    }
                    _ => self.emit_convert_to(value, underlying, reason)?,
                };
                let node = value.node.clone();
                Ok(self.value(
                    &node,
                    ty,
                    ValueKind::Convert {
                        kind: ConversionKind::IntToEnum,
                        operand: Box::new(value),
                        reason,
                        semantics: ConversionSema::Exact,
                    },
                ))
            }
            CastKind::NullPointer => Ok(self.value(&value.node, ty, ValueKind::Null)),
            CastKind::PtrToBool => self.condition(value, Some(reason)),
            CastKind::Pointer if value.ty == ty && self.types.ctypes.is_variably_modified(to) => {
                Ok(value)
            }
            CastKind::Pointer | CastKind::PtrToInt | CastKind::IntToPtr => {
                let kind = match (kind, &value.ty, &ty) {
                    (CastKind::PtrToInt, ..) => ConversionKind::PtrToInt,
                    (CastKind::IntToPtr, ..) => ConversionKind::IntToPtr,
                    (_, Type::Pointer { space: from, .. }, Type::Pointer { space: to, .. })
                        if from != to =>
                    {
                        ConversionKind::AddressSpaceCast
                    }
                    _ => ConversionKind::PointerCast,
                };
                let node = value.node.clone();
                Ok(self.value(
                    &node,
                    ty,
                    ValueKind::Convert {
                        kind,
                        operand: Box::new(value),
                        reason,
                        semantics: ConversionSema::Exact,
                    },
                ))
            }
        }
    }

    pub(super) fn emit_convert_to(
        &mut self,
        value: Value,
        to: QualType,
        reason: ConversionReason,
    ) -> Result<Value, ResolveError> {
        let ty = self.types.ir_type(to);
        if ty == Type::Bool && value.ty != ty {
            return self.condition(value, Some(reason));
        }
        self.context.emit_arithmetic_conversion(value, ty, reason)
    }

    pub(super) fn enum_operand(&self, operand: Operand) -> Operand {
        self.types.enum_operand(operand)
    }

    pub(super) fn warn_without_prototype<T>(
        &mut self,
        e: &Span<T>,
        name: Option<&str>,
        signature: QualType,
    ) {
        let Some((_, params, _, false)) = self.types.ctypes.function_parts(signature) else {
            return;
        };
        if !params.is_empty() {
            return;
        }
        let target = match name {
            Some(name) => format!("'{name}'"),
            None => "a function".to_owned(),
        };
        let message = format!(
            "passing arguments to {target} without a prototype is deprecated in all versions of C and is not supported in C23"
        );
        self.warn(Warning::DeprecatedNonPrototype, &message, e);
    }

    pub(super) fn warn<T>(&mut self, warning: Warning, message: &str, node: &Span<T>) {
        self.types.warn(warning, message, node);
    }

    pub fn fresh(&mut self) -> BindingId {
        let id = BindingId(self.next_id);
        self.next_id += 1;
        id
    }

    pub fn declaration_id(&self, node: NodeId, name: &str) -> Result<BindingId, ResolveError> {
        if let Some(id) = self.types.declarations.get(&node) {
            return Ok(*id);
        }
        self.names
            .bindings
            .iter()
            .find(|b| b.id == node && b.name == name)
            .or_else(|| self.names.bindings.iter().find(|b| b.name == name))
            .map(|b| b.value.id)
            .ok_or(ResolveError::Internal("missing declaration binding"))
    }

    pub(super) fn reference(&self, e: &Expr) -> Result<BindingId, ResolveError> {
        self.types
            .references
            .get(&e.id)
            .copied()
            .ok_or_else(|| ResolveError::MissingExpressionBinding(e.value.to_string()))
    }

    pub fn kind(&self, ty: &Type) -> Option<&TypeDefinitionKind> {
        self.types.kind(ty)
    }

    pub(super) fn pointee(&self, ty: &Type) -> Result<Type, ResolveError> {
        match ty {
            Type::Pointer {
                pointee, space: _, ..
            } => Ok((**pointee).clone()),
            _ => Err(ResolveError::Internal("expected pointer")),
        }
    }

    pub(super) fn deref(&self, pointer: Operand) -> Result<Lvalue, ResolveError> {
        let Type::Pointer {
            pointee,
            access,
            space: _,
            ..
        } = &pointer.ty
        else {
            return Err(ResolveError::Internal("expected pointer"));
        };
        let c = self
            .types
            .ctypes
            .pointee(pointer.c)
            .ok_or(ResolveError::Internal("expected C pointer"))?;
        let ty = (**pointee).clone();
        let access = Access {
            align: self.types.reduced_alignment(c),
            ..*access
        };
        Ok(Lvalue {
            c,
            place: Place::new(ty, PlaceKind::Deref(Box::new(pointer.value)), access),
        })
    }

    pub fn value<T>(&self, e: &Span<T>, ty: Type, kind: ValueKind) -> Value {
        Value {
            ty,
            node: e.derive(kind),
        }
    }

    pub fn condition(
        &self,
        value: Value,
        reason: Option<ConversionReason>,
    ) -> Result<Value, ResolveError> {
        if self.enum_underlying(&value.ty).is_some() {
            return self.condition(self.enum_integer(value), reason);
        }
        let mut result = match &value.ty {
            Type::Bool => return Ok(value),
            Type::Numeric(_) | Type::Imaginary(_) | Type::FixedPoint(_) => {
                self.context.condition(value)
            }
            Type::Complex(component) => {
                let component = *component;
                let zero = self.value(
                    &value.node,
                    Type::Numeric(component),
                    ValueKind::Constant(match component {
                        NumericType::Integer { .. } => Number::Integer(0u32.into()),
                        NumericType::Float(format) => Number::float_zero(format),
                    }),
                );
                let zero = self.context.emit_arithmetic_conversion(
                    zero,
                    value.ty.clone(),
                    ConversionReason::UsualArith,
                )?;
                let node = value.node.clone();
                self.value(
                    &node,
                    Type::Bool,
                    ValueKind::Compare {
                        op: CompareOp::Ne,
                        left: Box::new(value),
                        right: Box::new(zero),
                        exceptions: matches!(component, NumericType::Float(_))
                            .then_some(self.context.region.floating.exceptions),
                        reason,
                    },
                )
            }
            ty @ (Type::Pointer { .. } | Type::BlockPointer { .. }) => {
                let zero = self.value(&value.node, ty.clone(), ValueKind::Null);
                let node = value.node.clone();
                self.value(
                    &node,
                    Type::Bool,
                    ValueKind::Compare {
                        op: CompareOp::Ne,
                        left: Box::new(value),
                        right: Box::new(zero),
                        exceptions: None,
                        reason,
                    },
                )
            }
            _ => return Err(ResolveError::Internal("non-scalar condition")),
        };
        if let ValueKind::Compare { reason: why, .. } = &mut result.node.value {
            *why = reason;
        }
        Ok(result)
    }

    pub(super) fn voided<T>(&mut self, e: &Span<T>, value: Operand) -> Operand {
        if self.types.ctypes.is_void(value.c) {
            return value;
        }
        let void = self.types.ctypes.qual(CTypeKind::Void);
        let end = self.value(e, Type::Void, ValueKind::Void);
        self.operand(
            e,
            void,
            ValueKind::Sequence {
                left: Box::new(value.value),
                right: Box::new(end),
            },
        )
    }

    pub(super) fn enum_underlying(&self, ty: &Type) -> Option<Type> {
        match self.kind(ty) {
            Some(TypeDefinitionKind::Enum { underlying, .. }) => underlying.clone(),
            Some(TypeDefinitionKind::Alias(inner)) => self.enum_underlying(inner),
            _ => None,
        }
    }

    pub fn enum_integer(&self, value: Value) -> Value {
        if let Some(ty) = self.enum_underlying(&value.ty) {
            let node = value.node.clone();
            return self.value(
                &node,
                ty,
                ValueKind::Convert {
                    kind: ConversionKind::EnumToInt,
                    operand: Box::new(value),
                    reason: ConversionReason::Promotion,
                    semantics: ConversionSema::Exact,
                },
            );
        }
        value
    }

    pub(super) fn addressable(&self, place: &Place) -> Result<(), ResolveError> {
        match &place.kind {
            PlaceKind::Binding(id) if self.types.entities.is_register(id) => Err(
                ResolveError::Internal("address of register variable requested"),
            ),
            PlaceKind::Field { bits: Some(_), .. } => {
                Err(ResolveError::Internal("address of a bit-field"))
            }
            PlaceKind::Lane { .. } => Err(ResolveError::Internal("address of a vector element")),
            _ if temporary_rooted(place) => Err(ResolveError::Internal("address of a temporary")),
            _ => Ok(()),
        }
    }

    pub(super) fn copy_macro_type_arguments(&mut self, expansion: crate::ast::MacroExpansionId) {
        for &(argument, _) in self.types.macro_structure.type_arguments(expansion) {
            if let Some(resolved) = self.types.macro_type_arguments.get(&(expansion, argument)) {
                self.module
                    .c_types
                    .macro_type_arguments
                    .insert((expansion, argument), resolved.clone());
            }
        }
    }

    pub(super) fn lower_ast_place(&mut self, e: &Expr) -> Result<Lvalue, ResolveError> {
        match &e.value {
            ExprKind::Identifier(name)
                if !self.types.references.contains_key(&e.id)
                    && let Some(builtin) =
                        super::builtins::library_function_builtin(name, self.types.dialect()) =>
            {
                let c = self.lvalue_result(e)?;
                let id = self.builtin_declaration(e, builtin, c)?;
                Ok(Lvalue {
                    c,
                    place: Place::new(
                        self.types.ir_type(c),
                        PlaceKind::Binding(id),
                        self.types.access_of(c),
                    ),
                })
            }
            ExprKind::CompoundLiteral {
                ty: ty_name,
                initializer,
            } => {
                let extents = self.type_name_extents(ty_name)?;
                let resolved = self.resolve_type_name(ty_name)?;
                let access = self.types.access_of(resolved);
                let _declared = self.types.object_type(resolved, "void compound literal")?;
                let anchor = e.derive(());
                let value = self.initializer_value(
                    e.id,
                    InitializerSource::CompoundLiteral(initializer),
                    &anchor,
                )?;
                let value = self.captured(e, extents, value);
                let object = self.fresh();
                let ty = value.ty.clone();
                let c = self.lvalue_result(e)?;
                self.types.entities.declare(
                    object,
                    c,
                    ty_name.specifiers.storage == crate::ast::StorageClass::Register,
                );
                let storage = self.types.compound_storage.get(&e.id).copied().ok_or(
                    ResolveError::Internal("compound literal storage not recorded by the checker"),
                )?;
                let alignas = ty_name.specifiers.attributes.iter().filter(|attribute| {
                    matches!(attribute.value, crate::ast::Attribute::AlignAs(_))
                });
                let requested = super::types::requested_alignment(&mut self.types, alignas)?;
                let alignment =
                    if requested.is_some() || self.types.ctypes.typedef_alignment(c).is_some() {
                        self.types
                            .object_alignment_override(&ty, Some(c), requested)?
                    } else {
                        None
                    };
                Ok(Lvalue {
                    c,
                    place: Place::new(
                        ty,
                        PlaceKind::CompoundLiteral {
                            object,
                            storage,
                            alignment,
                            initializer: Box::new(value),
                        },
                        access,
                    ),
                })
            }
            ExprKind::Identifier(_) => {
                Err(ResolveError::MissingExpressionBinding(e.value.to_string()))
            }
            _ => Err(ResolveError::Internal(
                "expression is not a supported place",
            )),
        }
    }

    pub(super) fn vector_parts(
        &mut self,
        vector: QualType,
    ) -> Result<(QualType, u32), ResolveError> {
        match self.types.ctypes.canonical_kind(vector) {
            CTypeKind::Vector {
                element,
                lanes,
                scalable: _,
                ..
            } => Ok((*element, *lanes)),
            _ => Err(ResolveError::Internal("expected a vector operand")),
        }
    }

    fn shuffle_builtin(&mut self, e: &Expr, arguments: &[Expr]) -> Result<Operand, ResolveError> {
        let [left, right, indices @ ..] = arguments else {
            return Err(ResolveError::Internal("shuffle builtin arity"));
        };
        let left = self.root(left)?;
        let right = self.root(right)?;
        let (c, mask) = self.types.shuffle(left.c, right.c, indices)?;
        let (right, mask) = match mask {
            Some(mask) => (Some(Box::new(right.value)), ShuffleMask::Lanes(mask)),
            None => (None, ShuffleMask::Dynamic(Box::new(right.value))),
        };
        Ok(self.operand(
            e,
            c,
            ValueKind::Shuffle {
                left: Box::new(left.value),
                right,
                mask,
            },
        ))
    }

    fn gcc_shuffle_builtin(
        &mut self,
        e: &Expr,
        arguments: &[Expr],
    ) -> Result<Operand, ResolveError> {
        let (left, right, mask) = match arguments {
            [left, mask] => (left, None, mask),
            [left, right, mask] => (left, Some(right), mask),
            _ => return Err(ResolveError::Rejected("shuffle builtin arity")),
        };
        let left = self.root(left)?;
        let right = right.map(|right| self.root(right)).transpose()?;
        let mask = self.root(mask)?;
        let c = self
            .types
            .gcc_shuffle(left.c, right.as_ref().map(|right| right.c), mask.c)?;
        Ok(self.operand(
            e,
            c,
            ValueKind::Shuffle {
                left: Box::new(left.value),
                right: right.map(|right| Box::new(right.value)),
                mask: ShuffleMask::Dynamic(Box::new(mask.value)),
            },
        ))
    }

    pub(super) fn materialize(&mut self, value: Operand) -> Lvalue {
        let object = self.fresh();
        let c = value.c;
        self.types.entities.declare(object, c, false);
        Lvalue {
            c,
            place: Place::new(
                value.value.ty.clone(),
                PlaceKind::Temporary {
                    object,
                    initializer: Box::new(value.value),
                },
                self.types.access_of(c),
            ),
        }
    }

    fn record_body(&self, ty: &Type) -> Option<(Vec<Span<Field>>, Option<RecordLayout>)> {
        match self.kind(ty)? {
            TypeDefinitionKind::Record {
                fields: Some(fields),
                layout,
                ..
            } => Some((fields.clone(), layout.clone())),
            TypeDefinitionKind::Alias(inner) => {
                let inner = inner.clone();
                self.record_body(&inner)
            }
            _ => None,
        }
    }

    fn field_place(
        &self,
        base: Lvalue,
        index: usize,
        field: &Field,
        layout: Option<&RecordLayout>,
    ) -> Result<Lvalue, ResolveError> {
        let bits = match field.bit_width {
            Some(width) if width != 0 => {
                let layout =
                    layout.ok_or(ResolveError::Internal("bit-field in unlaid-out record"))?;
                let unit = layout
                    .field_units
                    .get(index)
                    .copied()
                    .flatten()
                    .ok_or(ResolveError::Internal("bit-field without storage unit"))?;
                let position = layout
                    .bit_offsets
                    .get(index)
                    .copied()
                    .flatten()
                    .ok_or(ResolveError::Internal("bit-field without bit offset"))?;
                let unit = layout
                    .bit_units
                    .get(unit)
                    .map(|storage| (unit, storage))
                    .ok_or(ResolveError::Internal("bit-field without storage unit"))?;
                Some(BitFieldAccess {
                    unit: unit.0,
                    unit_offset: unit.1.offset,
                    unit_size: unit.1.size,
                    bit_offset: position - unit.1.offset * 8,
                    width,
                })
            }
            Some(_) => return Err(ResolveError::Internal("zero-width bit-field access")),
            None => None,
        };
        let CTypeKind::Record { id, .. } = self.types.ctypes.canonical_kind(base.c) else {
            return Err(ResolveError::Internal("field of non-record C type"));
        };
        let c = self
            .types
            .record_fields
            .get(id)
            .and_then(|fields| fields.get(index))
            .copied()
            .ok_or(ResolveError::Internal("missing field C type"))?
            .with(self.types.ctypes.quals(base.c));
        let access = base.access.union(field.access);
        Ok(Lvalue {
            c,
            place: Place::new(
                field.ty.clone(),
                PlaceKind::Field {
                    base: Box::new(base.place),
                    index,
                    bits,
                },
                access,
            ),
        })
    }

    pub(super) fn project(&self, mut base: Lvalue, path: &[usize]) -> Result<Lvalue, ResolveError> {
        for &index in path {
            let Some((fields, layout)) = self.record_body(&base.ty) else {
                return Err(ResolveError::Internal("member of incomplete or non-record"));
            };
            let field = fields
                .get(index)
                .ok_or(ResolveError::Internal("field path outside the record"))?;
            base = self.field_place(base, index, field, layout.as_ref())?;
        }
        Ok(base)
    }

    fn callee(&mut self, e: &Expr) -> Result<(Callee, QualType), ResolveError> {
        let value = self.root(e)?;
        let signature = self
            .types
            .ctypes
            .pointee(value.c)
            .or_else(|| self.types.ctypes.block_pointee(value.c))
            .ok_or(ResolveError::Internal("non-function callee"))?;
        if !self.types.ctypes.is_function(signature) {
            return Err(ResolveError::Internal("non-function callee"));
        }
        if let ValueKind::FunctionDecay {
            place:
                Place {
                    kind: PlaceKind::Binding(id),
                    ..
                },
        } = &value.node.value
        {
            return Ok((Callee::Direct(*id), signature));
        }
        Ok((Callee::Indirect(Box::new(value.value)), signature))
    }

    pub(super) fn read(&mut self, e: &Expr, lvalue: Lvalue) -> Result<Operand, ResolveError> {
        self.read_with(e, lvalue, |this| this.result(e))
    }

    pub(super) fn read_at(
        &mut self,
        site: &Span<()>,
        lvalue: Lvalue,
        promoted: QualType,
    ) -> Result<Operand, ResolveError> {
        self.read_with(site, lvalue, |_| Ok(promoted))
    }

    fn read_with<T>(
        &mut self,
        e: &Span<T>,
        lvalue: Lvalue,
        promoted: impl FnOnce(&mut Self) -> Result<QualType, ResolveError>,
    ) -> Result<Operand, ResolveError> {
        let c = self.types.ctypes.lvalue_conversion(lvalue.c);
        let place = lvalue.place;
        let kind = match &place.ty {
            Type::Array { length, .. } => ValueKind::ArrayDecay {
                length: *length,
                place,
            },
            Type::VariableArray { .. } => ValueKind::ArrayDecay {
                length: None,
                place,
            },
            Type::Defined(_) if self.types.has_runtime_size(&place.ty) => {
                return Err(ResolveError::Unimplemented(
                    "value of a record with a variably modified member",
                ));
            }
            Type::Function { .. } => {
                if let PlaceKind::Deref(pointer) = place.kind {
                    return Ok(Operand { value: *pointer, c });
                }
                ValueKind::FunctionDecay { place }
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "arrays and functions decay and a runtime-sized record is rejected; every other type is read by value"
            )]
            _ => {
                let bits = match &place.kind {
                    PlaceKind::Field {
                        bits: Some(bits), ..
                    } => Some(bits.width),
                    _ => None,
                };
                let ordering = place.implicit_ordering();
                let value = self.operand(e, c, ValueKind::Read { place, ordering });
                if bits.is_none() {
                    return Ok(value);
                }
                let promoted = promoted(self)?;
                return self.types.arithmetic_conversion(
                    &self.context,
                    value,
                    promoted,
                    ConversionReason::Promotion,
                );
            }
        };
        Ok(self.operand(e, c, kind))
    }

    pub(super) fn binary(
        &mut self,
        e: &Span<()>,
        c: QualType,
        op: BinaryOp,
        left: Operand,
        right: Operand,
    ) -> Result<Operand, ResolveError> {
        let lp = self.types.ctypes.pointee(left.c);
        let rp = self.types.ctypes.pointee(right.c);
        match (op, lp, rp) {
            (BinaryOp::Sub, Some(element), Some(_)) => {
                let element = self.types.ir_type(element);
                self.types.require_pointer_element(&element)?;
                Ok(self.operand(
                    e,
                    c,
                    ValueKind::PointerDifference {
                        left: Box::new(left.value),
                        right: Box::new(right.value),
                        element,
                    },
                ))
            }
            (BinaryOp::Add | BinaryOp::Sub, Some(element), None) => {
                self.pointer_offset(e, c, left, right, element, op == BinaryOp::Sub)
            }
            (BinaryOp::Add, None, Some(element)) => {
                self.pointer_offset(e, c, right, left, element, false)
            }
            _ => {
                let (ty, kind) = self.context.emit_binary(op, left.value, right.value)?;
                Ok(Operand {
                    value: self.value(e, ty, kind),
                    c,
                })
            }
        }
    }

    pub(super) fn vector_lanes_compare<T>(
        &mut self,
        e: &Span<T>,
        op: BinaryOp,
        value: Value,
    ) -> Result<Value, ResolveError> {
        let zero = self.zero(e, &value.ty)?;
        self.vector_bitwise(e, op, value, zero)
    }

    pub(super) fn vector_bitwise<T>(
        &mut self,
        e: &Span<T>,
        op: BinaryOp,
        left: Value,
        right: Value,
    ) -> Result<Value, ResolveError> {
        let (ty, kind) = self.context.emit_binary(op, left, right)?;
        Ok(self.value(e, ty, kind))
    }

    pub(super) fn pointer_offset<T>(
        &mut self,
        e: &Span<T>,
        c: QualType,
        pointer: Operand,
        amount: Operand,
        element: QualType,
        subtract: bool,
    ) -> Result<Operand, ResolveError> {
        let element = self.types.ir_type(element);
        self.types.require_pointer_element(&element)?;
        if !matches!(amount.ty, Type::Numeric(NumericType::Integer { .. })) {
            return Err(ResolveError::Internal("noninteger pointer offset"));
        }
        Ok(self.operand(
            e,
            c,
            ValueKind::PointerOffset {
                pointer: Box::new(pointer.value),
                amount: Box::new(amount.value),
                subtract,
                element,
                overflow: if self.context.pointer_wrap {
                    Overflow::Wrap
                } else {
                    Overflow::Undefined
                },
            },
        ))
    }

    pub(super) fn type_name_extents(
        &mut self,
        ty: &crate::ast::TypeName,
    ) -> Result<Vec<(BindingId, Value)>, ResolveError> {
        let mut extents = Vec::new();
        if self.in_function {
            self.typeof_evaluations(&ty.specifiers.ty, &mut extents)?;
            self.extents(&ty.declarator, &mut extents)?;
        }
        Ok(extents)
    }

    pub(super) fn with_extents<T>(
        &mut self,
        e: &Span<T>,
        extents: Vec<(BindingId, Value)>,
        value: Operand,
    ) -> Operand {
        Operand {
            c: value.c,
            value: self.captured(e, extents, value.value),
        }
    }

    pub(super) fn captured<T>(
        &mut self,
        e: &Span<T>,
        extents: Vec<(BindingId, Value)>,
        value: Value,
    ) -> Value {
        extents
            .into_iter()
            .rev()
            .fold(value, |value, (id, extent)| {
                let ty = value.ty.clone();
                self.value(
                    e,
                    ty,
                    ValueKind::Capture {
                        id,
                        extent: Box::new(extent),
                        value: Box::new(value),
                    },
                )
            })
    }

    pub(super) fn runtime_size<T>(
        &mut self,
        e: &Span<T>,
        ty: &Type,
    ) -> Result<Operand, ResolveError> {
        let c = self.types.ctypes.size_type(&self.context.target);
        let (element, extent) = match ty {
            Type::VariableArray { element, extent } => (element, extent),
            Type::Array {
                element,
                length: Some(length),
            } if element.is_variably_modified() => {
                let count = self.size_constant(e, *length);
                let element = self.runtime_size(e, element)?;
                return self.size_arithmetic(e, BinaryOp::Mul, count, element);
            }
            Type::Defined(id) if self.types.has_runtime_size(ty) => {
                return self.record_runtime_size(e, *id);
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "every type that can carry a runtime extent is listed; any other type has a constant size"
            )]
            _ => {
                let size = self.types.storage(ty.clone())?.size_bytes;
                return Ok(self.size_constant(e, size));
            }
        };
        let VariableExtent::Captured(extent) = *extent else {
            return Err(ResolveError::Internal(
                "size of an unspecified variable length array",
            ));
        };
        let count = self.extent_length(e, extent);
        let element = self.runtime_size(e, element)?;
        let (ty, kind) = self
            .context
            .emit_binary(BinaryOp::Mul, count.value, element.value)?;
        Ok(Operand {
            value: self.value(e, ty, kind),
            c,
        })
    }

    pub(super) fn record_runtime_size<T>(
        &mut self,
        e: &Span<T>,
        id: TypeId,
    ) -> Result<Operand, ResolveError> {
        let TypeDefinitionKind::Record {
            fields: Some(fields),
            layout: Some(layout),
            ..
        } = &self.types.definitions[id.0 as usize].kind
        else {
            return Err(ResolveError::Internal("variable record without a layout"));
        };
        let (Some(tail), Some(&offset)) = (fields.last(), layout.offsets.last()) else {
            return Err(ResolveError::Internal(
                "variable record without a tail member",
            ));
        };
        let tail = tail.value.ty.clone();
        let align = layout.align;
        let tail = self.runtime_size(e, &tail)?;
        let offset = self.size_constant(e, offset + align - 1);
        let end = self.size_arithmetic(e, BinaryOp::Add, offset, tail)?;
        if align == 1 {
            return Ok(end);
        }
        let divisor = self.size_constant(e, align);
        let units = self.size_arithmetic(e, BinaryOp::Div, end, divisor)?;
        let multiplier = self.size_constant(e, align);
        self.size_arithmetic(e, BinaryOp::Mul, units, multiplier)
    }

    pub(super) fn size_constant<T>(&mut self, e: &Span<T>, amount: u64) -> Operand {
        let c = self.types.ctypes.size_type(&self.context.target);
        self.operand(e, c, ValueKind::Constant(Number::Integer(amount.into())))
    }

    pub(super) fn size_arithmetic<T>(
        &mut self,
        e: &Span<T>,
        op: BinaryOp,
        left: Operand,
        right: Operand,
    ) -> Result<Operand, ResolveError> {
        let (ty, kind) = self.context.emit_binary(op, left.value, right.value)?;
        Ok(Operand {
            value: self.value(e, ty, kind),
            c: left.c,
        })
    }

    pub(super) fn after_operand<T>(
        &mut self,
        e: &Span<T>,
        evaluated: Option<Value>,
        result: Operand,
    ) -> Operand {
        let Some(evaluated) = evaluated else {
            return result;
        };
        let ty = result.value.ty.clone();
        let value = self.value(
            e,
            ty,
            ValueKind::Sequence {
                left: Box::new(evaluated),
                right: Box::new(result.value),
            },
        );
        Operand { value, c: result.c }
    }

    pub(super) fn extent_length<T>(&mut self, e: &Span<T>, extent: BindingId) -> Operand {
        let c = self.types.ctypes.size_type(&self.context.target);
        let place = Place::new(
            self.types.ir_type(c),
            PlaceKind::Binding(extent),
            Access::default(),
        );
        self.operand(
            e,
            c,
            ValueKind::Read {
                place,
                ordering: None,
            },
        )
    }

    pub(super) fn element_count<T>(
        &mut self,
        e: &Span<T>,
        c: QualType,
    ) -> Result<Operand, ResolveError> {
        match self.types.count_extent(c)? {
            Extent::Fixed(count) => {
                let detail = self.types.ir_type(c).to_string();
                Ok(self.layout_constant(e, count, "count_of", detail))
            }
            Extent::Variable(Some(extent)) => Ok(self.extent_length(e, extent)),
            Extent::Variable(None) | Extent::Incomplete => Err(ResolveError::Internal(
                "_Countof of an unspecified variable length array",
            )),
        }
    }

    pub(super) fn layout_constant<T>(
        &mut self,
        e: &Span<T>,
        amount: u64,
        key: &str,
        detail: String,
    ) -> Operand {
        let c = self.types.ctypes.size_type(&self.context.target);
        let value = self.operand(e, c, ValueKind::Constant(Number::Integer(amount.into())));
        self.module.annotate(&value.node, [(key.into(), detail)]);
        value
    }

    pub(super) fn result(&mut self, e: &Expr) -> Result<QualType, ResolveError> {
        let typed = self.types.typed(e)?;
        Ok(self.types.rvalue_type(typed))
    }

    fn lvalue_result(&mut self, e: &Expr) -> Result<QualType, ResolveError> {
        let typed = self.types.typed(e)?;
        if !typed.lvalue {
            return Err(ResolveError::Internal("place lowered for an rvalue"));
        }
        Ok(typed.c)
    }

    pub(super) fn lower_ast(&mut self, e: &Expr) -> Result<Operand, ResolveError> {
        if let ExprKind::Call { callee, arguments } = &e.value {
            if self.in_constant_initializer
                && let ExprKind::Identifier(name) = &callee.value
                && (super::builtins::BitBuiltin::of_call(callee, arguments).is_some()
                    || self
                        .types
                        .constant_builtin_call(callee, arguments)
                        .is_some()
                    || super::builtins::is_shufflevector(callee, arguments))
                && let Ok(folded) = self.types.constant_value(e)
            {
                let c = self.result(e)?;
                let value = self.operand(e, c, folded.value.node.value);
                self.module
                    .annotate(&value.node, [("c_builtin".into(), name.clone())]);
                return Ok(value);
            }
            if let Some(value) = self.function_like_builtin(e, callee, arguments)? {
                return Ok(value);
            }
            if let Some((builtin, _)) = self.types.builtin_callee(callee, arguments) {
                return Err(ResolveError::UnsupportedBuiltin(builtin.name.to_owned()));
            }
        }
        match &e.value {
            ExprKind::Block(block) => self.block_literal(e, block),
            ExprKind::Call {
                callee: builtin,
                arguments,
            } if super::atomic::atomic_builtin(builtin).is_some() => {
                let atomic = super::atomic::atomic_builtin(builtin)
                    .ok_or(ResolveError::Internal("atomic builtin"))?;
                self.atomic_builtin(e, builtin, atomic, arguments)
            }
            ExprKind::Call { callee, arguments }
                if constant_p_operand(callee, arguments).is_some() =>
            {
                let operand = constant_p_operand(callee, arguments)
                    .ok_or(ResolveError::Internal("__builtin_constant_p"))?;
                let lowered = self.root(operand)?.value;
                let constant = !self.types.gcc_comma_operand(operand)
                    && (super::types::is_folded(&lowered)
                        || self.types.builtin_constant_p(operand));
                let lowered = self.enum_integer(lowered);
                if !constant && self.statically_known_query(&lowered) {
                    let value = self.truth(
                        e,
                        ValueKind::Intrinsic {
                            name: "llvm.is.constant".into(),
                            arguments: vec![lowered],
                        },
                    );
                    self.module.annotate(
                        &value.value.node,
                        [("c_builtin".into(), "__builtin_constant_p".into())],
                    );
                    return Ok(value);
                }
                let c = self.result(e)?;
                let value = self.operand(
                    e,
                    c,
                    ValueKind::Constant(Number::SignedInteger(u8::from(constant).into())),
                );
                self.module.annotate(
                    &value.node,
                    [("c_builtin".into(), "__builtin_constant_p".into())],
                );
                Ok(value)
            }
            ExprKind::Call { callee, arguments }
                if arguments.is_empty() && source_location_builtin(callee).is_some() =>
            {
                let builtin = source_location_builtin(callee)
                    .ok_or(ResolveError::Internal("source location builtin"))?;
                self.source_location(e, callee, builtin)
            }
            ExprKind::Call { callee, arguments } if va_builtin(callee).is_some() => {
                let (builtin, microsoft) =
                    va_builtin(callee).ok_or(ResolveError::Internal("va builtin"))?;
                self.va_builtin(e, builtin, microsoft, arguments)
            }
            ExprKind::Call { callee, arguments } => {
                let (lowered, signature) = self.callee(callee)?;
                let implicit = matches!(&lowered, Callee::Direct(id) if self.names.implicit_functions.contains(id));
                if !arguments.is_empty() && !implicit {
                    let name = match (&lowered, &callee.value) {
                        (Callee::Direct(_), ExprKind::Identifier(name)) => Some(name.as_str()),
                        _ => None,
                    };
                    self.warn_without_prototype(e, name, signature);
                }
                self.call(e, lowered, signature, arguments)
            }
            ExprKind::StatementExpression(body) => {
                if !self.in_function {
                    return Err(ResolveError::Internal(
                        "statement expression outside a function",
                    ));
                }
                let (leading, labels, result, trailing) = statement_expression_parts(body);
                let (statements, value) = self.compound(|lower| {
                    let mut statements = lower.statements(leading, lower.return_type)?;
                    if let Some(labels) = &labels {
                        statements.extend(
                            lower.statements(std::slice::from_ref(labels), lower.return_type)?,
                        );
                    }
                    let value = match result {
                        Some(result) => lower.root(result)?,
                        None => {
                            let c = lower.types.ctypes.qual(CTypeKind::Void);
                            lower.operand(e, c, ValueKind::Void)
                        }
                    };
                    statements.extend(lower.statements(trailing, lower.return_type)?);
                    Ok((statements, value))
                })?;
                let ty = value.ty.clone();
                let result = self.context.peel_fast_x87_excess(value.value);
                let evaluation = self.value(
                    e,
                    result.ty.clone(),
                    ValueKind::StatementExpression(Box::new(Evaluation {
                        statements,
                        value: result,
                    })),
                );
                Ok(Operand {
                    c: value.c,
                    value: self.context.narrow_x87_excess(evaluation, ty)?,
                })
            }
            _ => Err(ResolveError::Internal(
                "expression lowered from the AST without an AST arm",
            )),
        }
    }
}

pub(super) fn offsetof_member_names(member: &Expr) -> Option<Vec<String>> {
    match &member.value {
        ExprKind::Identifier(name) => Some(vec![name.to_string()]),
        ExprKind::Member {
            base,
            field,
            arrow: false,
        } => {
            let mut names = offsetof_member_names(base)?;
            names.push(field.value.clone());
            Some(names)
        }
        _ => None,
    }
}

pub(super) fn statement_expression_parts(
    body: &[crate::ast::Stmt],
) -> (
    &[crate::ast::Stmt],
    Option<crate::ast::Stmt>,
    Option<&Expr>,
    &[crate::ast::Stmt],
) {
    let last = body.iter().rposition(|statement| {
        !matches!(statement.value, StmtKind::Comment(_) | StmtKind::Pragma(_))
    });
    let Some(index) = last else {
        return (body, None, None, &[]);
    };
    let trailing = &body[index + 1..];
    match &body[index].value {
        StmtKind::Expr(result) => (&body[..index], None, Some(result), trailing),
        StmtKind::Labeled { .. } => match labeled_result(&body[index]) {
            Some((labels, result)) => (&body[..index], Some(labels), Some(result), trailing),
            None => (body, None, None, &[]),
        },
        _ => (body, None, None, &[]),
    }
}

fn labeled_result(statement: &crate::ast::Stmt) -> Option<(crate::ast::Stmt, &Expr)> {
    match &statement.value {
        StmtKind::Expr(result) => Some((statement.clone().with_value(StmtKind::Null), result)),
        StmtKind::Labeled { label, body } => {
            let (inner, result) = labeled_result(body)?;
            Some((
                statement.clone().with_value(StmtKind::Labeled {
                    label: label.clone(),
                    body: Box::new(inner),
                }),
                result,
            ))
        }
        _ => None,
    }
}

#[derive(Clone, Copy)]
pub(super) enum VaBuiltin {
    Start,
    End,
    Copy,
}

pub(super) fn cf_string_units(argument: &Expr) -> Option<Vec<u32>> {
    let ExprKind::StringLiteral(literal) = &argument.value else {
        return None;
    };
    if literal.encoding != crate::const_expr::Encoding::Plain {
        return None;
    }
    let units = literal.execution_units(&crate::target_info::TargetInfo::default());
    units.iter().all(|unit| *unit < 128).then_some(units)
}

pub(super) fn specially_lowered(callee: &Expr, arguments: &[Expr]) -> bool {
    super::atomic::atomic_builtin(callee).is_some()
        || va_builtin(callee).is_some()
        || constant_p_operand(callee, arguments).is_some()
        || choose_expr_operands(callee, arguments).is_some()
        || (arguments.is_empty() && source_location_builtin(callee).is_some())
}

pub(super) fn predefined_function_name(name: &str) -> bool {
    matches!(name, "__func__" | "__FUNCTION__" | "__PRETTY_FUNCTION__")
}

pub(super) fn source_location_builtin(callee: &Expr) -> Option<SourceLocationBuiltin> {
    let ExprKind::Identifier(name) = &callee.value else {
        return None;
    };
    match name.as_str() {
        "__builtin_FILE" => Some(SourceLocationBuiltin::File),
        "__builtin_FILE_NAME" => Some(SourceLocationBuiltin::FileName),
        "__builtin_FUNCTION" => Some(SourceLocationBuiltin::Function),
        "__builtin_LINE" => Some(SourceLocationBuiltin::Line),
        "__builtin_COLUMN" => Some(SourceLocationBuiltin::Column),
        _ => None,
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum SourceLocationBuiltin {
    File,
    FileName,
    Function,
    Line,
    Column,
}

pub(super) fn choose_expr_operands<'e>(
    callee: &Expr,
    arguments: &'e [Expr],
) -> Option<(&'e Expr, &'e Expr, &'e Expr)> {
    match (&callee.value, arguments) {
        (ExprKind::Identifier(name), [condition, when_true, when_false])
            if name == "__builtin_choose_expr" =>
        {
            Some((condition, when_true, when_false))
        }
        _ => None,
    }
}

pub(super) fn constant_p_operand<'e>(callee: &Expr, arguments: &'e [Expr]) -> Option<&'e Expr> {
    match (&callee.value, arguments) {
        (ExprKind::Identifier(name), [operand]) if name == "__builtin_constant_p" => Some(operand),
        _ => None,
    }
}

pub(super) fn va_builtin(callee: &Expr) -> Option<(VaBuiltin, bool)> {
    let ExprKind::Identifier(name) = &callee.value else {
        return None;
    };
    match name.as_str() {
        "__builtin_va_start" | "__builtin_c23_va_start" => Some((VaBuiltin::Start, false)),
        "__builtin_va_end" => Some((VaBuiltin::End, false)),
        "__builtin_va_copy" => Some((VaBuiltin::Copy, false)),
        "__builtin_ms_va_start" => Some((VaBuiltin::Start, true)),
        "__builtin_ms_va_end" => Some((VaBuiltin::End, true)),
        "__builtin_ms_va_copy" => Some((VaBuiltin::Copy, true)),
        _ => None,
    }
}

impl Lowerer {
    fn va_list_place(&mut self, argument: &Expr) -> Result<Place, ResolveError> {
        Ok(self.root_place(argument)?.place)
    }

    fn va_builtin(
        &mut self,
        e: &Expr,
        builtin: VaBuiltin,
        microsoft: bool,
        arguments: &[Expr],
    ) -> Result<Operand, ResolveError> {
        let convention = if microsoft {
            self.types.ms_va_convention()
        } else {
            VaConvention::Target
        };
        let kind = match (builtin, arguments) {
            (VaBuiltin::Start, [list] | [list, _]) => ValueKind::VaStart {
                list: self.va_list_place(list)?,
                convention,
            },
            (VaBuiltin::End, [list]) => ValueKind::VaEnd {
                list: self.va_list_place(list)?,
                convention,
            },
            (VaBuiltin::Copy, [destination, source]) => ValueKind::VaCopy {
                destination: self.va_list_place(destination)?,
                source: self.va_list_place(source)?,
                convention,
            },
            _ => return Err(ResolveError::Internal("va builtin argument count")),
        };
        let c = self.types.ctypes.qual(CTypeKind::Void);
        Ok(self.operand(e, c, kind))
    }
}

pub(super) fn locate_conversions_at_cast<T>(value: &mut Value, source: NodeId, cast: &Span<T>) {
    let mut current = value;
    while current.node.id != source {
        current.node.spelling = cast.spelling;
        current.node.expansion = cast.expansion;
        current.node.provenance = cast.provenance;
        current.node.macro_origin = cast.macro_origin.clone();
        current.node.macro_nesting = cast.macro_nesting.clone();
        match &mut current.node.value {
            ValueKind::Convert { operand, .. } | ValueKind::Copy { operand, .. } => {
                current = operand;
            }
            _ => break,
        }
    }
}

fn is_plain_integer(ty: &Type) -> bool {
    matches!(
        ty,
        Type::Numeric(NumericType::Integer {
            bit_precise: false,
            ..
        })
    )
}

fn written_cast_hole(
    value: &Value,
    macro_values: &MacroValues,
) -> Option<(crate::ast::MacroExpansionId, NodeId)> {
    let outermost_argument = |id: NodeId| match macro_values.get(&id).and_then(|wraps| wraps.last())
    {
        Some(MacroWrap::Argument { expansion, .. }) => Some(*expansion),
        Some(MacroWrap::Value(_)) | None => None,
    };
    if let Some(expansion) = outermost_argument(value.node.id) {
        return Some((expansion, value.node.id));
    }
    match &value.node.value {
        ValueKind::Read { place, .. } => {
            outermost_argument(place.id).map(|expansion| (expansion, value.node.id))
        }
        #[expect(
            slate::sensitive_wildcard,
            reason = "a hole is a macro argument read as a value or a place; every other kind is not one"
        )]
        _ => None,
    }
}

pub(super) fn temporary_rooted(place: &Place) -> bool {
    match &place.kind {
        PlaceKind::Temporary { .. } => true,
        PlaceKind::Field { base, .. }
        | PlaceKind::ComplexPart { base, .. }
        | PlaceKind::Lane { base, .. }
        | PlaceKind::Swizzle { base, .. } => temporary_rooted(base),
        PlaceKind::Binding(_)
        | PlaceKind::Deref(_)
        | PlaceKind::Index { .. }
        | PlaceKind::CompoundLiteral { .. } => false,
    }
}

pub(super) fn assignment_operator(op: AssignOp) -> Result<BinaryOp, ResolveError> {
    Ok(match op {
        AssignOp::AddAssign => BinaryOp::Add,
        AssignOp::SubAssign => BinaryOp::Sub,
        AssignOp::MulAssign => BinaryOp::Mul,
        AssignOp::DivAssign => BinaryOp::Div,
        AssignOp::RemAssign => BinaryOp::Rem,
        AssignOp::BitAndAssign => BinaryOp::BitAnd,
        AssignOp::BitOrAssign => BinaryOp::BitOr,
        AssignOp::BitXorAssign => BinaryOp::BitXor,
        AssignOp::ShiftLeftAssign => BinaryOp::ShiftLeft,
        AssignOp::ShiftRightAssign => BinaryOp::ShiftRight,
        AssignOp::Assign => return Err(ResolveError::Internal("non-compound assignment")),
    })
}

pub(super) fn swizzle_lanes(field: &str, lanes: u32) -> Option<Vec<Option<u32>>> {
    let half = lanes.next_power_of_two() / 2;
    let selected: Vec<u32> = match field {
        "lo" => (0..half).collect(),
        "hi" => (half..half * 2).collect(),
        "even" => (0..half).map(|lane| lane * 2).collect(),
        "odd" => (0..half).map(|lane| lane * 2 + 1).collect(),
        _ => match field.strip_prefix(['s', 'S']) {
            Some(digits) if !digits.is_empty() => digits
                .chars()
                .map(|digit| digit.to_digit(16))
                .collect::<Option<_>>()?,
            _ => {
                let named = |set: &str| {
                    field
                        .chars()
                        .map(|component| set.find(component).map(|lane| lane as u32))
                        .collect::<Option<Vec<u32>>>()
                };
                named("xyzw").or_else(|| named("rgba"))?
            }
        },
    };
    Some(
        selected
            .into_iter()
            .map(|lane| (lane < lanes).then_some(lane))
            .collect(),
    )
}

pub(super) fn type_class(ctypes: &CTypes, q: QualType) -> Option<i32> {
    Some(match ctypes.canonical_kind(q) {
        CTypeKind::NullPtr => -1,
        CTypeKind::Void => 0,
        CTypeKind::Char
        | CTypeKind::SChar
        | CTypeKind::UChar
        | CTypeKind::Int { .. }
        | CTypeKind::Enum(_) => 1,
        CTypeKind::Bool => 4,
        CTypeKind::Pointer(..) => 5,
        CTypeKind::Float(_) | CTypeKind::Imaginary(_) => 8,
        CTypeKind::Complex(_) => 9,
        CTypeKind::Record { union: false, .. } => 12,
        CTypeKind::Record { union: true, .. } => 13,
        CTypeKind::BitInt { .. } => 18,
        CTypeKind::Vector { .. } => 19,
        CTypeKind::FixedPoint(_)
        | CTypeKind::VaList
        | CTypeKind::Sizeless(_)
        | CTypeKind::BlockPointer(_)
        | CTypeKind::Array { .. }
        | CTypeKind::Function { .. }
        | CTypeKind::Typedef { .. }
        | CTypeKind::TypeOf { .. }
        | CTypeKind::Macro { .. }
        | CTypeKind::AtomicSpecifier(_) => return None,
    })
}

fn nan_payload(code_units: &[u32]) -> Option<u128> {
    let digits = code_units
        .iter()
        .map(|&unit| u8::try_from(unit).ok().map(char::from))
        .collect::<Option<String>>()?;
    let digits = digits.strip_suffix('\0').unwrap_or(&digits);
    if digits.is_empty() {
        return Some(0);
    }
    let (radix, body) = match digits
        .strip_prefix("0x")
        .or_else(|| digits.strip_prefix("0X"))
    {
        Some(body) => (16, body),
        None if digits.len() > 1 && digits.starts_with('0') => (8, &digits[1..]),
        None => (10, digits),
    };
    if !body.starts_with(|c: char| c.is_ascii_alphanumeric()) {
        return None;
    }
    u128::from_str_radix(body, radix).ok()
}

fn infinity_bits(format: FloatType) -> Option<u128> {
    Some(match format {
        FloatType::F16 => Half::INFINITY.to_bits(),
        FloatType::F32 => Single::INFINITY.to_bits(),
        FloatType::F64 => Double::INFINITY.to_bits(),
        FloatType::F80 => X87DoubleExtended::INFINITY.to_bits(),
        FloatType::F128 => Quad::INFINITY.to_bits(),
        _ => return None,
    })
}

fn nan_bits(format: FloatType, signaling: bool, payload: u128) -> Option<u128> {
    fn bits<F: Float>(signaling: bool, payload: u128) -> u128 {
        let nan = if signaling {
            F::snan(Some(payload))
        } else {
            F::qnan(Some(payload))
        };
        nan.to_bits()
    }
    Some(match format {
        FloatType::F16 => bits::<Half>(signaling, payload),
        FloatType::F32 => bits::<Single>(signaling, payload),
        FloatType::F64 => bits::<Double>(signaling, payload),
        FloatType::F80 => bits::<X87DoubleExtended>(signaling, payload),
        FloatType::F128 => bits::<Quad>(signaling, payload),
        _ => return None,
    })
}

fn strip_parens(mut e: &Expr) -> &Expr {
    while let ExprKind::Paren(inner) = &e.value {
        e = inner;
    }
    e
}
