use super::hir::Site;
use foldhash::{HashMap, HashMapExt, HashSet, HashSetExt};

use crate::ast::{
    AlignAsOperand, ArrayDeclarator, ArraySize, Attribute, DeclarationSpecifiers, Declarator,
    EnumItemKind, FieldItemKind, FixedPointKind, FixedPointRank, FloatingType, IntegerRank,
    IntegerType, ParameterList, Span, StorageClass, TagBody, TagDefinition, TagId, TagKind,
    TagSpecifier, TranslationUnit, TypeName, TypeOfOperand, TypeSpecifier,
};
use crate::compiler_args::{CompilerFlavor, LanguageStandard};
use crate::compiler_options::TrivialAutoVarInit;
use crate::diagnostics::{DiagnosticContext, Warning};
use crate::ir::{
    Access, ArrayExtent, ArrayParameter, AutoInit, BindingId, BitFieldUnit, CallConv, Comment,
    ConversionKind, Enumerator, Field, FloatType, Number, NumericType, PatternFill, Place,
    PlaceKind, PointerSpace, RecordKind, RecordLayout, ReverseOrder, Sibling, Type, TypeDefinition,
    TypeDefinitionKind, TypeId, VaConvention, Value, ValueKind,
};
use crate::target_info::{
    LongDoubleFormat, StorageLayout, TargetEnvironment, TargetFamily, TargetInfo, TargetOs,
    VaListKind,
};
use num_bigint::{BigInt, Sign};

use super::attributes::{FunctionTypeRule, Subject, Use};
use super::ctype::{
    CTypeKind, CTypeMetadata, CTypes, Extent, FixedKind, FixedRank, FixedType, FloatKind, IntRank,
    IntegerKind, QualType, Qualifiers,
};
use super::gcc_layout::{self, Mode};
use super::numeric::ResolveError;
use super::operand::Operand;
use crate::dialect::Dialect;
use crate::standard_features::StandardFeatures;

pub(super) struct ParameterShape {
    pub adjusted: QualType,
    pub ty: Type,
    pub qualifiers: Qualifiers,
    pub array: Option<ArrayParameter>,
}

pub(super) struct FunctionNames {
    pub plain: String,
    pub pretty: String,
    pub convention: CallConv,
    pub variadic: bool,
}

#[derive(Clone, Copy, PartialEq, Eq)]
pub(super) enum DeclaredAs {
    Function,
    Parameter,
    Other,
}

pub(super) struct OffsetOfPath<'e> {
    pub ty: Type,
    pub offset: u64,
    pub runtime_indices: Vec<(&'e crate::ast::Expr, u64)>,
}

#[derive(Default)]
pub(super) struct IrNodes {
    types: HashMap<crate::ast::NodeId, QualType>,
    pub literal_spellings: crate::ir::LiteralSpellings,
}

impl IrNodes {
    pub(super) fn inherit(&mut self, old: crate::ast::NodeId, fresh: crate::ast::NodeId) {
        if let Some(&ty) = self.types.get(&old) {
            self.types.insert(fresh, ty);
        }
        if let Some(spelling) = self.literal_spellings.get(&old).cloned() {
            self.literal_spellings.insert(fresh, spelling);
        }
    }

    pub(super) fn finish(self, module: &mut crate::ir::Module) {
        module.c_types.nodes = self.types;
        module.literal_spellings = self.literal_spellings;
    }
}

pub(super) struct Elaborator<'a> {
    resolver: &'a mut TypeResolver,
    pub(super) extents: HashMap<crate::ast::NodeId, BindingId>,
    pub(super) bound_extents: HashMap<crate::ast::NodeId, BindingId>,
    pub(super) references: HashMap<crate::ast::NodeId, BindingId>,
    pub(super) function_references: HashSet<crate::ast::NodeId>,
    pub(super) declarations: HashMap<crate::ast::NodeId, BindingId>,
    pub(super) typed_expressions: HashMap<crate::ast::NodeId, super::typer::TypedExpr>,
    pub(super) constexpr_values: HashMap<crate::ast::NodeId, Operand>,
    pub(super) conversions: HashMap<crate::ast::NodeId, super::ctype::convert::Conversion>,
    pub(super) operand_conversions:
        HashMap<(crate::ast::NodeId, super::typer::Slot), Vec<super::typer::Step>>,
    alias_definitions: HashMap<crate::ast::NodeId, (TypeId, QualType)>,
    pub(super) overload_candidates: HashMap<crate::ast::NodeId, Vec<BindingId>>,
    pub(super) overload_errors: HashMap<crate::ast::NodeId, ResolveError>,
    pub(super) checked_discarded_asserts: HashSet<crate::ast::NodeId>,
    pub(super) library_asserts: super::library_assert::LibraryAsserts,
    pub(super) library_calls: super::library_call::LibraryCalls,
    pub(super) pending: super::hir_build::Pending,
    pub(super) recorded_slots: HashSet<(crate::ast::NodeId, super::typer::Slot)>,
}

impl std::ops::Deref for Elaborator<'_> {
    type Target = TypeResolver;
    fn deref(&self) -> &Self::Target {
        self.resolver
    }
}

impl std::ops::DerefMut for Elaborator<'_> {
    fn deref_mut(&mut self) -> &mut Self::Target {
        self.resolver
    }
}

impl<'a> Elaborator<'a> {
    pub(super) fn new(
        resolver: &'a mut TypeResolver,
        unit: &TranslationUnit,
        names: &super::names::NameResolution,
    ) -> Self {
        Self {
            resolver,
            references: names.references.iter().map(|r| (r.id, r.binding)).collect(),
            function_references: names
                .references
                .iter()
                .filter(|r| r.kind == crate::ir::BindingKind::Function)
                .map(|r| r.id)
                .collect(),
            declarations: names.declarations.clone(),
            overload_candidates: names
                .references
                .iter()
                .filter_map(|r| {
                    let overloads = names.overload_sets.get(&r.binding)?;
                    (overloads.len() > 1).then(|| (r.id, overloads.clone()))
                })
                .collect(),
            library_asserts: super::library_assert::LibraryAsserts::of(unit, names),
            library_calls: super::library_call::LibraryCalls::of(unit, names),
            extents: Default::default(),
            bound_extents: Default::default(),
            typed_expressions: Default::default(),
            constexpr_values: Default::default(),
            conversions: Default::default(),
            operand_conversions: Default::default(),
            alias_definitions: Default::default(),
            overload_errors: Default::default(),
            checked_discarded_asserts: Default::default(),
            pending: Default::default(),
            recorded_slots: Default::default(),
        }
    }
}

pub struct TypeResolver {
    dialect: Dialect,
    pub ctypes: CTypes,
    tags: std::sync::Arc<Vec<crate::ast::Span<TagDefinition>>>,
    tag_ids: HashMap<TagId, TypeId>,
    tag_bindings: HashMap<BindingId, TypeId>,
    tag_definitions: HashMap<TagId, BindingId>,
    aliases: HashMap<BindingId, QualType>,
    signed_aliases: HashSet<BindingId>,
    pub definitions: Vec<TypeDefinition>,
    pub(super) definition_spans: Vec<Span<()>>,
    pub(super) comments: crate::ir::Comments,
    pub(super) inner_comments: HashMap<TypeId, Vec<Span<crate::ir::Comment>>>,
    pub(super) next_binding: u32,
    pub(super) defined_symbols: HashSet<BindingId>,
    pub(super) library_functions: HashMap<BindingId, &'static super::builtins::ClangBuiltin>,
    pub(super) library_bindings: HashMap<(&'static str, QualType), BindingId>,
    pub(super) implicit_functions: HashSet<BindingId>,
    pub(super) entities: super::entity::Entities,
    pub(super) block_variables: HashSet<BindingId>,
    pub(super) transparent_unions: HashSet<TypeId>,
    pub(super) rejected_at: Option<crate::ast::Span<()>>,
    pub(super) inferred: Option<QualType>,
    pub(super) function_names: Option<FunctionNames>,
    pub(super) prototype_parameters: HashMap<BindingId, QualType>,
    pub(super) ir_nodes: IrNodes,
    pub(super) enumerator_spellings: HashMap<BindingId, crate::ir::LiteralSpelling>,
    pub(super) constants: HashMap<BindingId, Operand>,
    pub(super) folded_objects: HashMap<BindingId, Operand>,
    pub(super) fold_const_objects: bool,
    pub(super) record_fields: HashMap<TypeId, Vec<QualType>>,
    pub(super) field_counters: HashMap<TypeId, Vec<Option<String>>>,
    pending_counters: HashMap<TypeId, Vec<(String, crate::ast::Loc)>>,
    field_alignments: HashMap<TypeId, Vec<u64>>,
    gcc_records: HashMap<TypeId, gcc_layout::TypeShape>,
    member_alignments: HashMap<TypeId, u64>,
    pub(super) pragmas: super::pragmas::Pragmas,
    pub(super) diagnostics: Vec<super::SemaError>,
    prototype_scope: bool,
    signature_parameters: bool,
    pub(super) definition_parameters: bool,
    typedef_scope: bool,
    pub(super) provisional_extents: bool,
    pub(super) array_bound: bool,
    tag_failures: HashMap<TagId, ResolveError>,
    variable_records: HashSet<TypeId>,
    pub(super) overload_sets: HashMap<BindingId, Vec<BindingId>>,
    pub(super) passes_object_size: HashSet<BindingId>,
    pub(super) builtin_typedefs: HashMap<String, BindingId>,
    pub(super) external_overloads: HashSet<BindingId>,
    pub(super) macro_structure: super::macro_structure::MacroStructure,
    pub(super) macro_type_arguments:
        HashMap<(crate::ast::MacroExpansionId, usize), (crate::ir::Type, QualType)>,
    pub(super) hir: super::hir::Hir,
}

impl TypeResolver {
    pub(super) fn deduced_block_signature(
        &mut self,
        declared: QualType,
        deduced: Option<QualType>,
    ) -> QualType {
        let Some((_, params, variadic, prototyped)) = self.ctypes.function_parts(declared) else {
            return declared;
        };
        let params = params.to_vec();
        let convention = self.ctypes.function_convention(declared);
        let ret = deduced.unwrap_or_else(|| self.ctypes.qual(CTypeKind::Void));
        self.ctypes.qual(CTypeKind::Function {
            ret,
            params,
            variadic,
            prototyped,
            convention,
        })
    }

    pub(super) fn target_info(&self) -> &TargetInfo {
        self.dialect.target()
    }

    pub(super) fn ptrdiff_type(&mut self) -> QualType {
        self.ctypes.ptrdiff_type(self.dialect.target())
    }

    pub(super) fn dialect(&self) -> &Dialect {
        &self.dialect
    }

    pub(super) fn auto_init(&self, ty: QualType) -> Option<AutoInit> {
        match self.dialect.options().codegen.trivial_auto_var_init {
            TrivialAutoVarInit::Uninitialized => None,
            TrivialAutoVarInit::Zero => Some(AutoInit::Zero),
            TrivialAutoVarInit::Pattern => match self.flavor() {
                CompilerFlavor::Gcc if self.gcc_pattern_unrepresentable(ty) => Some(AutoInit::Zero),
                CompilerFlavor::Gcc => Some(AutoInit::Pattern(PatternFill::ValueBits(0xFE))),
                CompilerFlavor::Clang => Some(AutoInit::Pattern(PatternFill::Typed {
                    integer: if self.target_info().pointer_width < 64 {
                        0xFF
                    } else {
                        0xAA
                    },
                    floating: 0xFF,
                })),
                CompilerFlavor::Msvc => None,
            },
        }
    }

    fn gcc_pattern_unrepresentable(&self, ty: QualType) -> bool {
        let target = self.target_info();
        let x87 = NumericType::Float(FloatType::F80);
        match self.ctypes.ir_type(self.ctypes.canonical(ty), target) {
            Type::Bool => true,
            Type::Numeric(numeric) if numeric == x87 => target
                .storage_of(Type::Numeric(x87))
                .is_ok_and(|layout| layout.size_bytes != 16),
            Type::Complex(numeric) => numeric == x87,
            #[expect(
                slate::sensitive_wildcard,
                reason = "gcc's pattern fill departs from the repeated byte only for a _Bool or x87 long double variable; every other type, aggregates included, takes the repeated byte"
            )]
            _ => false,
        }
    }

    fn new(dialect: Dialect) -> Self {
        Self {
            dialect,
            ctypes: CTypes::default(),
            tags: std::sync::Arc::default(),
            tag_ids: HashMap::new(),
            tag_bindings: HashMap::new(),
            tag_definitions: HashMap::new(),
            aliases: HashMap::new(),
            signed_aliases: HashSet::new(),
            definitions: Vec::new(),
            definition_spans: Vec::new(),
            comments: crate::ir::Comments::default(),
            inner_comments: HashMap::new(),
            next_binding: 0,
            defined_symbols: HashSet::new(),
            library_functions: HashMap::new(),
            library_bindings: HashMap::new(),
            implicit_functions: HashSet::new(),
            entities: super::entity::Entities::default(),
            block_variables: HashSet::new(),
            transparent_unions: HashSet::new(),
            rejected_at: None,
            inferred: None,
            function_names: None,
            prototype_parameters: HashMap::new(),
            ir_nodes: IrNodes::default(),
            enumerator_spellings: HashMap::new(),
            constants: HashMap::new(),
            folded_objects: HashMap::new(),
            fold_const_objects: false,
            record_fields: HashMap::new(),
            field_counters: HashMap::new(),
            pending_counters: HashMap::new(),
            field_alignments: HashMap::new(),
            gcc_records: HashMap::new(),
            member_alignments: HashMap::new(),
            pragmas: super::pragmas::Pragmas::default(),
            diagnostics: Vec::new(),
            prototype_scope: false,
            signature_parameters: false,
            definition_parameters: false,
            typedef_scope: false,
            provisional_extents: false,
            array_bound: false,
            tag_failures: HashMap::new(),
            variable_records: HashSet::new(),
            overload_sets: HashMap::new(),
            passes_object_size: HashSet::new(),
            builtin_typedefs: HashMap::new(),
            external_overloads: HashSet::new(),
            macro_structure: Default::default(),
            macro_type_arguments: HashMap::new(),
            hir: super::hir::Hir::default(),
        }
    }

    pub fn ir_type(&self, q: QualType) -> Type {
        self.ctypes.ir_type(q, self.dialect.target())
    }

    pub(super) fn record_c_type<T>(&mut self, node: &crate::ast::Span<T>, c: QualType) {
        self.ir_nodes.types.insert(node.id, c);
    }

    pub(super) fn record_operand_c_type(&mut self, operand: &Operand) {
        if self.ir_type(operand.c) == operand.value.ty {
            self.record_c_type(&operand.value.node, operand.c);
        }
    }

    pub fn is_va_list(&mut self, ty: &Type) -> bool {
        let va_list = self.ctypes.va_list_type(self.dialect.target());
        self.ir_type(va_list) == *ty
    }

    pub(super) fn has_ms_va_list(&self) -> bool {
        matches!(
            self.dialect.target().family,
            TargetFamily::X86_64 | TargetFamily::AArch64
        )
    }

    pub(super) fn ms_va_convention(&self) -> VaConvention {
        match self.dialect.target().va_list_kind() {
            VaListKind::CharPointer => VaConvention::Target,
            VaListKind::X86_64Sysv | VaListKind::AArch64Aapcs | VaListKind::ArmAapcs => {
                VaConvention::Win64
            }
        }
    }

    pub(super) fn is_ms_va_list(&self, q: QualType) -> bool {
        let q = self.ctypes.desugar(q);
        let CTypeKind::Pointer(pointee, _) = self.ctypes.canonical_kind(q) else {
            return false;
        };
        self.has_ms_va_list()
            && !q.quals.is_const
            && self.ctypes.quals(*pointee) == Qualifiers::default()
            && matches!(self.ctypes.canonical_kind(*pointee), CTypeKind::Char)
    }

    pub(super) fn va_start_context(&self, microsoft: bool) -> Result<(), ResolveError> {
        if self.flavor().is_gcc() {
            return Ok(());
        }
        self.va_start_abi(microsoft)?;
        if self
            .function_names
            .as_ref()
            .is_some_and(|names| !names.variadic)
        {
            return Err(ResolveError::Rejected(
                "'va_start' used in function with fixed args",
            ));
        }
        Ok(())
    }

    fn va_start_abi(&self, microsoft: bool) -> Result<(), ResolveError> {
        if !self.has_ms_va_list() {
            return Ok(());
        }
        let windows = self.dialect.target().os == TargetOs::Windows;
        let convention = self
            .function_names
            .as_ref()
            .map_or(CallConv::C, |names| names.convention);
        match (microsoft, convention) {
            (true, CallConv::Win64) => Ok(()),
            (true, CallConv::SysV64) => Err(ResolveError::Rejected(
                "'__builtin_ms_va_start' used in System V ABI function",
            )),
            (true, _) if !windows => Err(ResolveError::Rejected(
                "'__builtin_ms_va_start' used in System V ABI function",
            )),
            (false, CallConv::Win64) if !windows => Err(ResolveError::Rejected(
                "'va_start' used in Win64 ABI function",
            )),
            (false, CallConv::SysV64) if windows => Err(ResolveError::Rejected(
                "'va_start' used in System V ABI function",
            )),
            #[expect(
                slate::sensitive_wildcard,
                reason = "only win64 and sysv64 change the va_list kind; the rest use the target's"
            )]
            _ => Ok(()),
        }
    }

    pub fn layout(&self, q: QualType) -> Option<Type> {
        (!self.ctypes.is_void(q)).then(|| self.ir_type(q))
    }

    pub fn object_type(&self, q: QualType, reason: &'static str) -> Result<Type, ResolveError> {
        self.layout(q).ok_or(ResolveError::Rejected(reason))
    }

    pub fn render(&self, q: QualType) -> CTypeMetadata {
        self.ctypes.render(q, &self.definitions)
    }

    pub(super) fn declaration_spelling(&self, q: QualType, name: &str) -> String {
        self.ctypes.declaration_spelling(q, name, &self.definitions)
    }

    pub(super) fn function_names(&self, function: QualType, name: &str) -> FunctionNames {
        FunctionNames {
            plain: name.to_owned(),
            pretty: self.declaration_spelling(function, name),
            convention: self.ctypes.function_convention(function),
            variadic: self
                .ctypes
                .function_parts(function)
                .is_some_and(|(_, _, variadic, _)| variadic),
        }
    }

    pub(super) fn block_function_names(&self, signature: QualType) -> FunctionNames {
        let enclosing = self.function_names.as_ref();
        FunctionNames {
            plain: enclosing
                .map(|names| names.plain.clone())
                .unwrap_or_default(),
            pretty: enclosing
                .map(|names| names.pretty.clone())
                .unwrap_or_default(),
            convention: self.ctypes.function_convention(signature),
            variadic: self
                .ctypes
                .function_parts(signature)
                .is_some_and(|(_, _, variadic, _)| variadic),
        }
    }

    pub(super) fn predefined_name(&self, name: &str) -> &str {
        let Some(names) = self.function_names.as_ref() else {
            return if name == "__PRETTY_FUNCTION__" {
                "top level"
            } else {
                ""
            };
        };
        let pretty = name == "__PRETTY_FUNCTION__" && !self.flavor().is_gcc();
        if pretty { &names.pretty } else { &names.plain }
    }

    pub(super) fn standard(&self) -> LanguageStandard {
        self.dialect.standard()
    }

    pub fn features(&self) -> StandardFeatures {
        self.dialect.features()
    }

    pub fn flavor(&self) -> CompilerFlavor {
        self.dialect.flavor()
    }

    pub(super) fn fold_target(&self) -> super::fold::Target {
        super::fold::Target {
            flavor: self.dialect.flavor(),
            pointer_width: self.target_info().pointer_width,
        }
    }

    pub fn access_of(&self, q: QualType) -> Access {
        Access {
            align: self.reduced_alignment(q),
            ..self.ctypes.access(q)
        }
    }

    pub(super) fn reduced_alignment(&self, q: QualType) -> Option<u64> {
        let unaligned = self.ctypes.quals(q).is_unaligned;
        if !unaligned {
            self.ctypes.typedef_alignment(q)?;
        }
        let natural = self.storage(self.ir_type(q)).ok()?;
        let declared = if unaligned {
            1
        } else {
            self.declared_storage(q, natural).ok()?.alignment_bytes
        };
        (declared < natural.alignment_bytes).then_some(u64::from(declared))
    }

    pub(super) fn pointed_alignment(&self, pointer: &Value) -> Option<u64> {
        match &pointer.node.value {
            ValueKind::PointerOffset {
                pointer, element, ..
            } => {
                let align = self.pointed_alignment(pointer)?;
                let size = self.storage(element.clone()).ok()?.size_bytes;
                Some(offset_alignment(align, size))
            }
            ValueKind::Convert {
                kind: ConversionKind::PointerCast,
                operand,
                ..
            } => self.pointed_alignment(operand),
            ValueKind::ArrayDecay { place, .. } | ValueKind::AddressOf(place) => {
                self.underaligned_place(place)
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "only an address computed from a place carries its alignment"
            )]
            _ => None,
        }
    }

    fn underaligned_place(&self, place: &Place) -> Option<u64> {
        if place.access.align.is_some() {
            return place.access.align;
        }
        match &place.kind {
            PlaceKind::Field {
                base,
                index,
                bits: None,
            } => {
                let Type::Defined(id) = base.ty else {
                    return None;
                };
                let TypeDefinitionKind::Record {
                    layout: Some(layout),
                    ..
                } = &self.definitions[id.0 as usize].kind
                else {
                    return None;
                };
                let base = self.underaligned_place(base);
                if base.is_none() && !layout.underaligned[*index] {
                    return None;
                }
                let align = base.map_or(layout.align, |base| base.min(layout.align));
                Some(offset_alignment(align, layout.offsets[*index]))
            }
            PlaceKind::ComplexPart { base, .. } => self.underaligned_place(base),
            #[expect(
                slate::sensitive_wildcard,
                reason = "other places are aligned for their type unless their access says otherwise"
            )]
            _ => None,
        }
    }

    pub(super) fn fresh_binding(&mut self) -> BindingId {
        let id = BindingId(self.next_binding);
        self.next_binding += 1;
        id
    }

    pub(super) fn library_binding(
        &mut self,
        builtin: &'static super::builtins::ClangBuiltin,
        declared: QualType,
    ) -> BindingId {
        if let Some(&id) = self.library_bindings.get(&(builtin.name, declared)) {
            return id;
        }
        let id = self.fresh_binding();
        self.library_bindings.insert((builtin.name, declared), id);
        self.library_functions.insert(id, builtin);
        id
    }

    pub(super) fn with_names(unit: &TranslationUnit, names: &super::names::NameResolution) -> Self {
        let mut resolver = Self::new(unit.dialect.clone());
        resolver.next_binding = names
            .bindings
            .iter()
            .map(|b| b.value.id.0 + 1)
            .max()
            .unwrap_or(0);
        resolver.implicit_functions = names.implicit_functions.clone();
        resolver.overload_sets = names.overload_sets.clone();
        resolver.passes_object_size = names.passes_object_size.clone();
        resolver.builtin_typedefs = names.builtin_typedefs.clone();
        resolver.tag_definitions = names.tags.clone();
        resolver.ctypes.ptr32_extension_is_qualifier = unit.dialect.flavor().is_msvc();
        resolver.tags = std::sync::Arc::new(unit.tags.clone());
        resolver.pragmas = super::pragmas::collect(unit);
        resolver
    }
}

impl Elaborator<'_> {
    pub(super) fn merge_overload_redeclaration(
        &mut self,
        node: crate::ast::NodeId,
        id: BindingId,
        earlier: BindingId,
    ) {
        fn replace(list: &mut Vec<BindingId>, id: BindingId, earlier: BindingId) {
            for binding in list.iter_mut() {
                if *binding == id {
                    *binding = earlier;
                }
            }
            let mut seen = HashSet::new();
            list.retain(|binding| seen.insert(*binding));
        }
        self.declarations.insert(node, earlier);
        for binding in self.references.values_mut() {
            if *binding == id {
                *binding = earlier;
            }
        }
        self.overload_sets.remove(&id);
        for list in self.overload_sets.values_mut() {
            replace(list, id, earlier);
        }
        for list in self.overload_candidates.values_mut() {
            replace(list, id, earlier);
        }
    }
}

impl TypeResolver {
    pub(super) fn warn<T>(&mut self, warning: impl Into<Warning>, message: &str, node: &Span<T>) {
        self.warn_at(warning.into(), message, node.provenance, node.expansion);
    }

    pub(super) fn warn_at(
        &mut self,
        warning: Warning,
        message: &str,
        provenance: crate::ast::Provenance,
        expansion: crate::ast::Loc,
    ) {
        let severity = self.diagnostic_context().severity(warning);
        self.diagnostics
            .extend(warning.diagnose_with(severity, message, provenance, expansion));
    }

    pub(super) fn warn_error_by_default<T>(
        &mut self,
        warning: Warning,
        message: &str,
        node: &Span<T>,
    ) {
        let severity = self.diagnostic_context().severity_error_by_default(warning);
        self.diagnostics.extend(warning.diagnose_with(
            severity,
            message,
            node.provenance,
            node.expansion,
        ));
    }

    fn diagnostic_context(&self) -> DiagnosticContext<'_> {
        DiagnosticContext {
            options: &self.dialect.options().diagnostics,
            standard: self.dialect.standard(),
            flavor: self.dialect.flavor(),
        }
    }

    pub(super) fn attribute_error<'a>(
        &self,
        attributes: impl IntoIterator<Item = &'a Span<Attribute>>,
        subject: Subject,
    ) -> Result<(), ResolveError> {
        for attribute in attributes {
            if let Use::Rejected(reason) =
                super::attributes::declaration_use(&attribute.value, subject)
            {
                return Err(ResolveError::Rejected(reason));
            }
        }
        Ok(())
    }

    fn warn_underlying_qualifiers<T>(&mut self, underlying: QualType, at: &Span<T>) {
        if !self.dialect.flavor().is_clang() {
            return;
        }
        let quals = self.ctypes.quals(underlying);
        let ignored = match (quals.is_const, quals.is_volatile) {
            (true, true) => "'const' and 'volatile' qualifiers",
            (true, false) => "'const' qualifier",
            (false, true) => "'volatile' qualifier",
            (false, false) => return,
        };
        let message = format!("{ignored} in enumeration underlying type ignored");
        self.warn(Warning::UnderlyingCvQualifierIgnored, &message, at);
    }

    pub(super) fn check_function_type_attributes<'a>(
        &mut self,
        attributes: impl IntoIterator<Item = &'a Span<Attribute>>,
        declared: QualType,
        declared_as: DeclaredAs,
    ) {
        let gcc = self.dialect.flavor().is_gcc();
        let points_to_function = self.ctypes.is_function(declared)
            || self
                .ctypes
                .pointee(declared)
                .is_some_and(|pointee| self.ctypes.is_function(pointee));
        for attribute in attributes {
            let Some((rule, spelling, applies_to)) =
                super::attributes::function_type_attribute(&attribute.value)
            else {
                continue;
            };
            let applies_to = match (rule, declared_as) {
                (FunctionTypeRule::NonNull, DeclaredAs::Parameter) if !gcc => {
                    let pointer = self.ctypes.is_pointer(declared)
                        || self.ctypes.is_array(declared)
                        || self.ctypes.is_function(declared);
                    (!pointer).then_some("pointer arguments")
                }
                (FunctionTypeRule::Prototype | FunctionTypeRule::NonNull, _) => {
                    (!points_to_function).then_some(applies_to)
                }
                (FunctionTypeRule::NoReturn, _) if gcc => {
                    let applies = declared_as == DeclaredAs::Function
                        || (points_to_function && !self.ctypes.is_function(declared));
                    (!applies).then_some(applies_to)
                }
                (FunctionTypeRule::NoReturn, _) => {
                    let mut reached = declared;
                    while let Some(next) = self
                        .ctypes
                        .pointee(reached)
                        .or_else(|| self.ctypes.element(reached).map(|(element, _)| element))
                    {
                        reached = next;
                    }
                    (!self.ctypes.is_function(reached)).then_some(applies_to)
                }
            };
            if let Some(applies_to) = applies_to {
                let message =
                    format!("'{spelling}' attribute ignored; it applies only to {applies_to}");
                self.warn(Warning::IgnoredAttributes, &message, attribute);
            }
        }
    }

    pub(super) fn check_attributes<'a>(
        &mut self,
        attributes: impl IntoIterator<Item = &'a Span<Attribute>>,
        subject: Subject,
    ) -> Result<(), ResolveError> {
        for attribute in attributes {
            match super::attributes::declaration_use(&attribute.value, subject) {
                Use::Unimplemented(reason) => return Err(ResolveError::Unimplemented(reason)),
                Use::Rejected(reason) => return Err(ResolveError::Rejected(reason)),
                Use::Inapplicable {
                    spelling,
                    applies_to,
                } => {
                    let message = match applies_to {
                        Some(subjects) => {
                            format!("'{spelling}' attribute ignored; it applies only to {subjects}")
                        }
                        None => format!("'{spelling}' attribute ignored"),
                    };
                    self.warn(Warning::IgnoredAttributes, &message, attribute);
                }
                Use::Unknown => {
                    if let Attribute::Unknown { name, .. } = &attribute.value
                        && !crate::attribute_support::spelling_registered(
                            name,
                            self.dialect.flavor(),
                            self.dialect.target(),
                        )
                    {
                        let message = format!("unknown attribute '{name}' ignored");
                        self.warn(Warning::UnknownAttributes, &message, attribute);
                    }
                }
                Use::UnsupportedDeclspec => {
                    if let Attribute::IgnoredDeclspec { name, .. } = &attribute.value {
                        let message = format!("__declspec attribute '{name}' is not supported");
                        self.warn(Warning::IgnoredAttributes, &message, attribute);
                    }
                }
                Use::Symbol | Use::Layout | Use::Ignored => {}
            }
        }
        Ok(())
    }
}

impl Elaborator<'_> {
    pub(super) fn defined_tag_type(&self, specifiers: &DeclarationSpecifiers) -> Option<TypeId> {
        match &specifiers.ty {
            TypeSpecifier::Tag(TagSpecifier::Definition(id)) => self.tag_ids.get(id).copied(),
            _ => None,
        }
    }

    pub(super) fn tag_by_id(
        tags: &[crate::ast::Span<TagDefinition>],
        id: TagId,
    ) -> Option<&crate::ast::Span<TagDefinition>> {
        tags.binary_search_by_key(&id, |tag| tag.value.id)
            .ok()
            .map(|index| &tags[index])
    }

    fn vector_count(
        &mut self,
        expression: &crate::ast::Expr,
        invalid: &'static str,
    ) -> Result<u64, ResolveError> {
        let value = self.constant_integer(expression)?;
        match u64::try_from(value) {
            Ok(count) if count != 0 => Ok(count),
            _ => Err(ResolveError::Rejected(invalid)),
        }
    }

    fn sve_fixed_vector(
        &mut self,
        sizeless: QualType,
        bits: &crate::ast::Expr,
    ) -> Result<QualType, ResolveError> {
        let name = match self.ctypes.canonical_kind(sizeless) {
            CTypeKind::Sizeless(name) => *name,
            CTypeKind::Vector {
                scalable: Some(_), ..
            } => {
                return Err(ResolveError::Rejected(
                    "'arm_sve_vector_bits' applied to a type which already has a size",
                ));
            }
            _ => {
                return Err(ResolveError::Rejected(
                    "'arm_sve_vector_bits' applied to non-SVE type",
                ));
            }
        };
        let target = self.dialect.target();
        let long_is_64 = super::ctype::rank_width(IntRank::Long, target) == 64;
        let element = match name {
            "svuint8_t" | "svmfloat8_t" => CTypeKind::UChar,
            "svbool_t" | "svint8_t" => CTypeKind::SChar,
            "svint16_t" | "svuint16_t" => CTypeKind::Int {
                rank: IntRank::Short,
                signed: name == "svint16_t",
            },
            "svint32_t" | "svuint32_t" => CTypeKind::Int {
                rank: IntRank::Int,
                signed: name == "svint32_t",
            },
            "svint64_t" | "svuint64_t" => CTypeKind::Int {
                rank: if long_is_64 {
                    IntRank::Long
                } else {
                    IntRank::LongLong
                },
                signed: name == "svint64_t",
            },
            "svfloat16_t" => CTypeKind::Float(FloatKind::Fp16),
            "svbfloat16_t" => CTypeKind::Float(FloatKind::BFloat16),
            "svfloat32_t" => CTypeKind::Float(FloatKind::Float),
            "svfloat64_t" => CTypeKind::Float(FloatKind::Double),
            _ => {
                return Err(ResolveError::Rejected(
                    "'arm_sve_vector_bits' applied to non-vector type",
                ));
            }
        };
        let fixed = match target.isa {
            crate::target::isa::TargetIsa::AArch64(isa) => match isa.sve_vector_bits {
                Some(crate::target::aarch64_isa::SveVectorBits::Fixed(fixed)) => Some(fixed),
                _ => None,
            },
            _ => None,
        };
        let requested = self.constant_integer(bits)?;
        let Some(fixed) = fixed.filter(|fixed| requested == num_bigint::BigInt::from(*fixed))
        else {
            self.warn(
                Warning::IgnoredAttributes,
                "unsupported SVE vector size",
                bits,
            );
            return Ok(sizeless);
        };
        let bytes = u64::from(fixed) / if name == "svbool_t" { 64 } else { 8 };
        let element = self.ctypes.qual(element);
        let element_bytes = self.storage(self.ir_type(element))?.size_bytes;
        let lanes = u32::try_from(bytes / element_bytes)
            .map_err(|_| ResolveError::Rejected("vector lane count is too large"))?;
        Ok(self
            .ctypes
            .qual(CTypeKind::Vector {
                element,
                lanes,
                bytes,
                scalable: Some(name),
            })
            .with(self.ctypes.quals(sizeless)))
    }

    fn machine_mode(&mut self, base: QualType, mode: &str) -> Result<QualType, ResolveError> {
        let name = mode
            .strip_prefix("__")
            .and_then(|name| name.strip_suffix("__"))
            .unwrap_or(mode);
        let mismatch =
            ResolveError::Rejected("type of machine mode does not match type of base type");
        let kind = match self.ctypes.canonical_kind(base).clone() {
            CTypeKind::Vector {
                element,
                bytes,
                scalable: _,
                ..
            } => {
                let element = self.machine_mode(element, mode)?;
                let element_bytes = self.storage(self.ir_type(element))?.size_bytes;
                if bytes % element_bytes != 0 {
                    return Err(ResolveError::Rejected(
                        "vector size is not a multiple of the machine mode size",
                    ));
                }
                let lanes = u32::try_from(bytes / element_bytes)
                    .map_err(|_| ResolveError::Rejected("vector lane count is too large"))?;
                CTypeKind::Vector {
                    element,
                    lanes,
                    bytes,
                    scalable: None,
                }
            }
            CTypeKind::Complex(component) => {
                let component_mode = match name {
                    "SC" => "SF",
                    "DC" => "DF",
                    "XC" => "XF",
                    "TC" => "TF",
                    "QI" | "HI" | "SI" | "DI" | "TI" | "SF" | "DF" | "XF" | "TF" | "byte"
                    | "word" | "unwind_word" | "pointer" => return Err(mismatch),
                    _ => return Err(ResolveError::Rejected("machine mode")),
                };
                let component = self.machine_mode(QualType::new(component), component_mode)?;
                CTypeKind::Complex(component.ty)
            }
            CTypeKind::Float(_) => {
                let long_double = self.dialect.target().long_double;
                CTypeKind::Float(match name {
                    "SF" => FloatKind::Float,
                    "DF" => FloatKind::Double,
                    "XF" if long_double == LongDoubleFormat::X87 => FloatKind::LongDouble,
                    "TF" if long_double == LongDoubleFormat::Binary128 => FloatKind::LongDouble,
                    "TF" if self.dialect.target().has_float128() => FloatKind::Float128,
                    "XF" | "TF" => {
                        return Err(ResolveError::Rejected("unsupported machine mode"));
                    }
                    "QI" | "HI" | "SI" | "DI" | "TI" | "byte" | "word" | "unwind_word"
                    | "pointer" => {
                        return Err(mismatch);
                    }
                    _ => return Err(ResolveError::Rejected("machine mode")),
                })
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "the arm matches kind again and rejects every kind that is not an integer or enum"
            )]
            kind => {
                let signed = match kind {
                    CTypeKind::Bool | CTypeKind::UChar => false,
                    CTypeKind::SChar => true,
                    CTypeKind::Char => self.dialect.target().char_signed,
                    CTypeKind::Int { signed, .. } => signed,
                    CTypeKind::Enum(_) => {
                        let underlying = self
                            .ctypes
                            .enum_underlying(base)
                            .ok_or(ResolveError::Rejected("incomplete enum type"))?;
                        return self.machine_mode(underlying.with(base.quals), mode);
                    }
                    _ => {
                        return Err(ResolveError::Rejected(
                            "mode attribute only supported for integer and floating-point types",
                        ));
                    }
                };
                let width = match name {
                    "QI" | "byte" => 8,
                    "HI" => 16,
                    "SI" => 32,
                    "DI" => 64,
                    "TI" => 128,
                    "word" | "unwind_word" | "pointer" => self.dialect.target().pointer_width,
                    "SF" | "DF" | "XF" | "TF" => return Err(mismatch),
                    _ => return Err(ResolveError::Rejected("machine mode")),
                };
                self.integer_of_width(width, signed)?
            }
        };
        Ok(self.ctypes.qual(kind).with(base.quals))
    }

    // clang's getIntTypeByWidth order: the first standard type of that width wins
    fn integer_of_width(&self, width: u32, signed: bool) -> Result<CTypeKind, ResolveError> {
        let target = self.dialect.target();
        let rank = if width == 8 {
            return Ok(if signed {
                CTypeKind::SChar
            } else {
                CTypeKind::UChar
            });
        } else if width == target.short_width {
            IntRank::Short
        } else if width == target.int_width {
            IntRank::Int
        } else if width == target.long_width {
            IntRank::Long
        } else if width == target.long_long_width {
            IntRank::LongLong
        } else if width == 128 {
            IntRank::Int128
        } else {
            return Err(ResolveError::Rejected(
                "no integer type of the machine mode's width",
            ));
        };
        Ok(CTypeKind::Int { rank, signed })
    }

    pub(super) fn folded_integer(
        &mut self,
        expr: &crate::ast::Expr,
    ) -> Result<BigInt, ResolveError> {
        let folds = self.flavor().is_clang();
        let previous = std::mem::replace(&mut self.fold_const_objects, folds);
        let result = self.constant_integer(expr);
        self.fold_const_objects = previous;
        result
    }

    pub(super) fn constant_integer(
        &mut self,
        e: &crate::ast::Expr,
    ) -> Result<BigInt, ResolveError> {
        let value = self.constant_value(e)?;
        super::fold::integer_constant(&value, self.fold_target()).ok_or(ResolveError::Rejected(
            "nonconstant or undefined integer expression",
        ))
    }
}

impl TypeResolver {
    pub(super) fn alias(&self, binding: BindingId) -> Option<QualType> {
        self.aliases.get(&binding).copied()
    }
}

impl Elaborator<'_> {
    pub(super) fn explicitly_signed(&self, specifier: &TypeSpecifier) -> bool {
        match specifier {
            TypeSpecifier::Integer(
                IntegerType::Ranked {
                    signed: Some(true), ..
                }
                | IntegerType::Char { signed: Some(true) },
            ) => true,
            TypeSpecifier::Named(name) => self
                .references
                .get(&name.id)
                .is_some_and(|binding| self.signed_aliases.contains(binding)),
            TypeSpecifier::Mode(mode) => self.explicitly_signed(&mode.base),
            _ => false,
        }
    }

    fn bit_field_type(
        &mut self,
        resolved: QualType,
        specifier: &TypeSpecifier,
    ) -> Result<QualType, ResolveError> {
        let plain_signed = match self.ctypes.canonical_kind(resolved).integer() {
            Some(IntegerKind::Char | IntegerKind::Int { signed: true, .. }) => true,
            Some(
                IntegerKind::Bool
                | IntegerKind::SChar
                | IntegerKind::UChar
                | IntegerKind::Int { .. }
                | IntegerKind::BitInt { .. },
            )
            | None => false,
        };
        if !self.dialect.options().layout.unsigned_bitfields
            || self.explicitly_signed(specifier)
            || !plain_signed
        {
            return Ok(resolved);
        }
        let quals = self.ctypes.quals(resolved);
        Ok(self.ctypes.unsigned_counterpart(resolved)?.with(quals))
    }

    fn referenced_tag(
        &mut self,
        kind: TagKind,
        name: &Span<String>,
    ) -> Result<TypeId, ResolveError> {
        let binding = self
            .tag_binding(name)
            .ok_or(ResolveError::Internal("unresolved tag reference"))?;
        match self.tag_bindings.get(&binding).copied() {
            Some(id) => self.same_tag_kind(kind, id),
            None => {
                let id = self.push(incomplete_tag(kind), name);
                self.definitions[id.0 as usize].name = Some(name.value.clone());
                self.tag_bindings.insert(binding, id);
                Ok(id)
            }
        }
    }

    fn tag_binding(&self, name: &Span<String>) -> Option<BindingId> {
        self.references
            .get(&name.id)
            .or_else(|| self.declarations.get(&name.id))
            .copied()
    }

    fn same_tag_kind(&self, kind: TagKind, id: TypeId) -> Result<TypeId, ResolveError> {
        let declared = match &self.definitions[id.0 as usize].kind {
            TypeDefinitionKind::Record {
                kind: RecordKind::Struct,
                ..
            } => TagKind::Struct,
            TypeDefinitionKind::Record {
                kind: RecordKind::Union,
                ..
            } => TagKind::Union,
            TypeDefinitionKind::Enum { .. } => TagKind::Enum,
            TypeDefinitionKind::Alias(_) => {
                return Err(ResolveError::Internal("tag bound to an alias"));
            }
        };
        if declared == kind {
            Ok(id)
        } else {
            Err(ResolveError::Rejected(
                "use of tag with a kind that does not match its previous declaration",
            ))
        }
    }
}

impl TypeResolver {
    pub(super) fn fold_overflow(
        &self,
        anchor: &Site,
        op: crate::ir::ArithOp,
        left: Operand,
        right: Operand,
        result: Type,
        ty: &Type,
    ) -> Result<ValueKind, ResolveError> {
        let overflow = Value {
            ty: ty.clone(),
            node: anchor.derive(ValueKind::Overflow {
                op,
                left: Box::new(left.value),
                right: Box::new(right.value),
                result: crate::ir::OverflowResult::Discard(result),
            }),
        };
        let n = super::fold::integer_constant(&overflow, self.fold_target())
            .ok_or(ResolveError::Rejected("builtin call is not a constant"))?;
        Ok(ValueKind::Constant(super::fold::integer_number(ty, n)))
    }

    pub(super) fn fold_vector_conversion(
        &mut self,
        context: &super::numeric::Context,
        operand: Operand,
        c: QualType,
        anchor: &Site,
    ) -> Result<ValueKind, ResolveError> {
        let (Some(from), Some(to)) = (self.vector_element(operand.c), self.vector_element(c))
        else {
            return Err(ResolveError::Rejected("convertvector operand type"));
        };
        let mut members = Vec::new();
        for (index, lane) in self
            .constant_lanes(&operand.value, anchor)?
            .into_iter()
            .enumerate()
        {
            let lane = self.arithmetic_conversion(
                context,
                Operand {
                    c: from,
                    value: lane,
                },
                to,
                crate::ir::ConversionReason::Explicit,
            )?;
            members.push(crate::ir::AggregateMember {
                target: crate::ir::AggregateTarget::Index(index as u64),
                value: lane.value,
            });
        }
        Ok(ValueKind::Aggregate {
            members,
            zero_fill: false,
        })
    }

    pub(super) fn fold_shuffle(
        &self,
        left: Operand,
        right: Operand,
        mask: &[Option<u32>],
        anchor: &Site,
    ) -> Result<ValueKind, ResolveError> {
        let mut lanes = self.constant_lanes(&left.value, anchor)?;
        lanes.extend(self.constant_lanes(&right.value, anchor)?);
        let mut members = Vec::new();
        for (index, lane) in mask.iter().enumerate() {
            if let Some(lane) = lane {
                let value = lanes
                    .get(*lane as usize)
                    .cloned()
                    .ok_or(ResolveError::Rejected("shuffle builtin lane index"))?;
                members.push(crate::ir::AggregateMember {
                    target: crate::ir::AggregateTarget::Index(index as u64),
                    value,
                });
            }
        }
        let zero_fill = members.len() < mask.len();
        Ok(ValueKind::Aggregate { members, zero_fill })
    }

    pub(super) fn constant_mask_builtin(
        op: super::builtins::MaskRegister,
        record: &str,
        operands: &[BigInt],
        ty: &Type,
    ) -> Result<BigInt, ResolveError> {
        use super::builtins::{MaskOp, MaskRegister, MaskTest};
        let rejected = ResolveError::Rejected("mask builtin call is not a constant");
        let width = match op {
            MaskRegister::Test(_) => match &record[record.len() - 2..] {
                "qi" => 8,
                "hi" => 16,
                "si" => 32,
                "di" => 64,
                _ => return Err(rejected),
            },
            _ => match ty {
                Type::Numeric(NumericType::Integer { width, .. }) => *width,
                _ => return Err(rejected),
            },
        };
        let modulus = BigInt::from(1u8) << width;
        let ones = &modulus - 1u8;
        let mask = |value: &BigInt| ((value % &modulus) + &modulus) % &modulus;
        let operand = |index: usize| operands.get(index).map(mask).ok_or(rejected.clone());
        let truth = |holds: bool| BigInt::from(u8::from(holds));
        Ok(match op {
            MaskRegister::Test(test) => {
                let (left, right) = (operand(0)?, operand(1)?);
                match test {
                    MaskTest::OrAllOnes => truth((left | right) == ones),
                    MaskTest::OrZero => truth((left | right).sign() == Sign::NoSign),
                    MaskTest::AndNotZero => truth(((&ones ^ left) & right).sign() == Sign::NoSign),
                    MaskTest::AndZero => truth((left & right).sign() == Sign::NoSign),
                }
            }
            MaskRegister::Logic(op) => match op {
                MaskOp::And => operand(0)? & operand(1)?,
                MaskOp::AndNot => (&ones ^ operand(0)?) & operand(1)?,
                MaskOp::Or => operand(0)? | operand(1)?,
                MaskOp::Xor => operand(0)? ^ operand(1)?,
                MaskOp::Xnor => &ones ^ (operand(0)? ^ operand(1)?),
                MaskOp::Not => &ones ^ operand(0)?,
                MaskOp::Move => operand(0)?,
                MaskOp::Add => mask(&(operand(0)? + operand(1)?)),
                MaskOp::Unpack => {
                    let half = width / 2;
                    let low = (BigInt::from(1u8) << half) - 1u8;
                    mask(&(operand(0)? << half)) | (operand(1)? & low)
                }
                MaskOp::ShiftLeft | MaskOp::ShiftRight => {
                    let shift = operands.get(1).ok_or(rejected.clone())?;
                    let shift = u32::try_from(shift).map_err(|_| rejected.clone())? & 0xff;
                    if shift >= width {
                        BigInt::ZERO
                    } else if op == MaskOp::ShiftLeft {
                        mask(&(operand(0)? << shift))
                    } else {
                        operand(0)? >> shift
                    }
                }
            },
        })
    }

    pub(super) fn fold_strings(
        builtin: super::builtins::ConstantBuiltin,
        strings: &[impl AsRef<[u32]>],
        count: Option<BigInt>,
        ty: &Type,
    ) -> Result<ValueKind, ResolveError> {
        use super::builtins::ConstantBuiltin;
        let rejected = ResolveError::Rejected("builtin call is not a constant");
        fn terminated(units: &[u32]) -> &[u32] {
            let end = units
                .iter()
                .position(|unit| *unit == 0)
                .unwrap_or(units.len());
            &units[..end]
        }
        let n: BigInt = match (builtin, strings) {
            (ConstantBuiltin::Strlen, [string]) => terminated(string.as_ref()).len().into(),
            (ConstantBuiltin::Strcmp, [left, right]) => {
                ordering(terminated(left.as_ref()).cmp(terminated(right.as_ref())))
            }
            (ConstantBuiltin::Memcmp, [left, right]) => {
                let (left, right) = (left.as_ref(), right.as_ref());
                let count = count.ok_or(rejected.clone())?;
                let count = usize::try_from(&count).map_err(|_| rejected.clone())?;
                let mut result = std::cmp::Ordering::Equal;
                for index in 0..count {
                    let (Some(left), Some(right)) = (left.get(index), right.get(index)) else {
                        return Err(rejected);
                    };
                    result = left.cmp(right);
                    if result.is_ne() {
                        break;
                    }
                }
                ordering(result)
            }
            _ => return Err(rejected),
        };
        Ok(ValueKind::Constant(super::fold::integer_number(ty, n)))
    }

    pub(super) fn fold_numeric_builtin(
        &self,
        builtin: super::builtins::ConstantBuiltin,
        values: &[Value],
        ty: &Type,
    ) -> Result<ValueKind, ResolveError> {
        use super::builtins::ConstantBuiltin;
        let rejected = ResolveError::Rejected("builtin call is not a constant");
        let first = values.first().ok_or(rejected.clone())?;
        let target = self.fold_target();
        Ok(match builtin {
            ConstantBuiltin::Abs => {
                let n = super::fold::integer_constant(first, target).ok_or(rejected.clone())?;
                let bits = self.measured_storage(ty, false, true)?.size_bytes * 8;
                let magnitude = n.magnitude().clone();
                if magnitude >= num_bigint::BigUint::from(1u8) << (bits - 1) {
                    return Err(rejected);
                }
                ValueKind::Constant(Number::Integer(magnitude))
            }
            ConstantBuiltin::Expect => {
                let n = super::fold::integer_constant(first, target).ok_or(rejected)?;
                ValueKind::Constant(super::fold::integer_number(ty, n))
            }
            _ => {
                let Type::Numeric(NumericType::Float(format)) = ty else {
                    return Err(rejected);
                };
                let bits =
                    super::fold::float_builtin(builtin, *format, values, target).ok_or(rejected)?;
                ValueKind::Constant(Number::FloatBits(bits))
            }
        })
    }
}

impl Elaborator<'_> {
    pub(super) fn constant_value(&mut self, e: &crate::ast::Expr) -> Result<Operand, ResolveError> {
        let context = super::numeric::Context::for_dialect(&self.dialect);
        use crate::ast::ExprKind;
        let id = self.place_id(e).map_err(|error| {
            if !matches!(error, ResolveError::Unimplemented(_)) && !self.unbound_builtin_name(e) {
                return error;
            }
            // an untyped root has no HIR site for the constant-expression diagnostic
            let mut first = e;
            while let ExprKind::Paren(inner)
            | ExprKind::Unary { operand: inner, .. }
            | ExprKind::Binary { left: inner, .. }
            | ExprKind::Cast { value: inner, .. } = &first.value
            {
                first = inner;
            }
            match first.value {
                ExprKind::Assign { .. } | ExprKind::Postfix { .. } => {
                    ResolveError::Rejected("nonliteral numeric expression")
                }
                ExprKind::Identifier(_)
                    if self.object(first).is_none() && self.constant(first).is_none() =>
                {
                    ResolveError::Rejected("nonconstant or unknown identifier")
                }
                _ => error,
            }
        })?;
        self.fold(&context, id)
    }
}

impl TypeResolver {
    pub(super) fn pointer_address(&self, operand: &Operand) -> Result<BigInt, ResolveError> {
        super::fold::pointer_address(&operand.value, self.fold_target()).ok_or(
            ResolveError::Rejected("nonconstant pointer in an integer constant expression"),
        )
    }

    fn pointee_size(&self, pointer: QualType) -> Result<BigInt, ResolveError> {
        let pointee = self.ctypes.pointee(pointer).ok_or(ResolveError::Internal(
            "pointer arithmetic on a non-pointer",
        ))?;
        if self.ctypes.is_void(pointee) || self.ctypes.is_function(pointee) {
            return Ok(BigInt::from(1u8));
        }
        Ok(self.storage(self.ir_type(pointee))?.size_bytes.into())
    }

    fn constant_truth(&mut self, site: &Site, truth: bool) -> Operand {
        let int = self.ctypes.int();
        self.operand(
            site,
            int,
            ValueKind::Constant(Number::SignedInteger(u8::from(truth).into())),
        )
    }

    pub(super) fn constant_pointer(
        &mut self,
        site: &Site,
        c: QualType,
        address: BigInt,
    ) -> Result<Operand, ResolveError> {
        let modulus = BigInt::from(1u8) << self.fold_target().pointer_width;
        let address = ((address % &modulus) + &modulus) % &modulus;
        let size = self.ctypes.size_type(self.dialect.target());
        let integer = self.operand(
            site,
            size,
            ValueKind::Constant(Number::SignedInteger(address)),
        );
        Ok(Operand {
            value: super::numeric::conversion(
                integer.value,
                self.ir_type(c),
                crate::ir::ConversionKind::IntToPtr,
                crate::ir::ConversionReason::Explicit,
                crate::ir::ConversionSema::Exact,
            ),
            c,
        })
    }

    pub(super) fn constant_pointer_binary(
        &mut self,
        site: &Site,
        c: QualType,
        op: crate::const_expr::BinaryOp,
        left: Operand,
        right: Operand,
    ) -> Result<Operand, ResolveError> {
        use crate::const_expr::BinaryOp;
        let target = self.fold_target();
        let (left_pointer, right_pointer) = (
            self.ctypes.is_pointer(left.c),
            self.ctypes.is_pointer(right.c),
        );
        let truth = |this: &Self, operand: &Operand, pointer: bool| -> Result<bool, ResolveError> {
            let value = if pointer {
                this.pointer_address(operand)?
            } else {
                super::fold::integer_constant(&operand.value, target).ok_or(
                    ResolveError::Rejected("nonconstant operand in an integer constant expression"),
                )?
            };
            Ok(value.sign() != Sign::NoSign)
        };
        match op {
            BinaryOp::And | BinaryOp::Or => {
                let left = truth(self, &left, left_pointer)?;
                let right = truth(self, &right, right_pointer)?;
                Ok(self.constant_truth(
                    site,
                    if op == BinaryOp::And {
                        left && right
                    } else {
                        left || right
                    },
                ))
            }
            BinaryOp::Add | BinaryOp::Sub if left_pointer != right_pointer => {
                if right_pointer && op == BinaryOp::Sub {
                    return Err(ResolveError::Rejected("integer minus pointer"));
                }
                let (pointer, integer) = if left_pointer {
                    (left, right)
                } else {
                    (right, left)
                };
                let base = self.pointer_address(&pointer)?;
                let count = super::fold::integer_constant(&integer.value, target).ok_or(
                    ResolveError::Rejected("nonconstant offset in an integer constant expression"),
                )?;
                let delta = count * self.pointee_size(pointer.c)?;
                let address = if op == BinaryOp::Sub {
                    base - delta
                } else {
                    base + delta
                };
                self.constant_pointer(site, pointer.c, address)
            }
            BinaryOp::Sub => {
                let size = self.pointee_size(left.c)?;
                if size.sign() == Sign::NoSign {
                    return Err(ResolveError::Rejected(
                        "subtraction of pointers to a zero-sized type in a constant expression",
                    ));
                }
                let difference = self.pointer_address(&left)? - self.pointer_address(&right)?;
                let bits = target.pointer_width;
                let modulus = BigInt::from(1u8) << bits;
                let half = BigInt::from(1u8) << (bits - 1);
                let difference = ((difference % &modulus) + &modulus) % &modulus;
                let difference = if difference >= half {
                    difference - modulus
                } else {
                    difference
                };
                let ty = self.ir_type(c);
                Ok(self.operand(
                    site,
                    c,
                    ValueKind::Constant(super::fold::integer_number(&ty, difference / size)),
                ))
            }
            BinaryOp::Less
            | BinaryOp::LessEqual
            | BinaryOp::Greater
            | BinaryOp::GreaterEqual
            | BinaryOp::Equal
            | BinaryOp::NotEqual => {
                let (left, right) = (self.pointer_address(&left)?, self.pointer_address(&right)?);
                let result = match op {
                    BinaryOp::Less => left < right,
                    BinaryOp::LessEqual => left <= right,
                    BinaryOp::Greater => left > right,
                    BinaryOp::GreaterEqual => left >= right,
                    BinaryOp::Equal => left == right,
                    _ => left != right,
                };
                Ok(self.constant_truth(site, result))
            }
            _ => Err(ResolveError::Rejected(
                "pointer operand in an integer constant expression",
            )),
        }
    }

    pub(super) fn constant_pointer_cast(
        &mut self,
        operand: Operand,
        to: QualType,
        cast: super::ctype::convert::CastKind,
    ) -> Result<Operand, ResolveError> {
        use super::ctype::convert::{CastKind, EnumTail};
        use crate::ir::{CompareOp, ConversionKind, ConversionReason, ConversionSema};
        let to = self.ctypes.unqualified(to);
        let ty = self.ir_type(to);
        let reason = ConversionReason::Explicit;
        let (kind, operand) = match cast {
            CastKind::NullPointer => {
                let node = operand.value.node.derive(ValueKind::Null);
                return Ok(Operand {
                    value: Value { ty, node },
                    c: to,
                });
            }
            CastKind::PtrToBool => {
                let null = Value {
                    ty: operand.value.ty.clone(),
                    node: operand.value.node.derive(ValueKind::Null),
                };
                let anchor = null.node.derive(());
                let node = anchor.with_value(ValueKind::Compare {
                    op: CompareOp::Ne,
                    left: Box::new(operand.value),
                    right: Box::new(null),
                    exceptions: None,
                    reason: Some(reason),
                });
                return Ok(Operand {
                    value: Value { ty, node },
                    c: to,
                });
            }
            CastKind::Pointer => (ConversionKind::PointerCast, operand),
            CastKind::PtrToInt => (ConversionKind::PtrToInt, operand),
            CastKind::IntToPtr => (ConversionKind::IntToPtr, operand),
            CastKind::EnumToInt(EnumTail::IntToPtr) => {
                (ConversionKind::IntToPtr, self.enum_operand(operand))
            }
            _ => {
                return Err(ResolveError::Unimplemented(
                    "pointer conversion in a constant expression",
                ));
            }
        };
        if let (Type::Pointer { space: from, .. }, Type::Pointer { space, .. }) =
            (&operand.value.ty, &ty)
            && from != space
        {
            return Err(ResolveError::Unimplemented(
                "address space cast in a constant expression",
            ));
        }
        Ok(Operand {
            value: super::numeric::conversion(
                operand.value,
                ty,
                kind,
                reason,
                ConversionSema::Exact,
            ),
            c: to,
        })
    }
}

impl Elaborator<'_> {
    pub(super) fn object_alignment(&mut self, e: &crate::ast::Expr, natural: u64) -> u64 {
        let mut operand = e;
        while let crate::ast::ExprKind::Paren(inner) = &operand.value {
            operand = inner;
        }
        if let crate::ast::ExprKind::Member { base, field, arrow } = &operand.value {
            let record = self.expression_type(base).ok().and_then(|base| {
                if *arrow {
                    self.ctypes.pointee(base)
                } else {
                    Some(base)
                }
            });
            return record
                .and_then(|record| self.field_alignment(record, &field.value))
                .unwrap_or(natural);
        }
        let requested = self
            .references
            .get(&operand.id)
            .and_then(|id| self.entities.request(id).alignment);
        let Some(requested) = requested else {
            return natural;
        };
        self.declared_alignment(requested, natural)
    }

    // gcc's min_align_of_type limits _Alignof to BIGGEST_ALIGNMENT unless an attribute raised it
    fn gcc_capped_alignment(&self, c: QualType, ty: &Type, abi: u64) -> u64 {
        let target = self.dialect.target();
        if !self.flavor().is_gcc() || !target.family.is_x86() {
            return abi;
        }
        let biggest = target.isa.vector_register_bytes().max(16);
        if abi <= biggest {
            return abi;
        }
        let user_aligned = self
            .qualified_storage(ty.clone(), false)
            .and_then(|storage| self.gcc_shape(c, ty, storage))
            .is_ok_and(|shape| shape.user_aligned);
        if user_aligned { abi } else { biggest }
    }

    pub(super) fn preferred_alignment(
        &self,
        e: &crate::ast::Expr,
        c: QualType,
        ty: &Type,
        abi: u64,
    ) -> u64 {
        use crate::ast::ExprKind;
        let gnu = matches!(
            e.value,
            ExprKind::AlignOf {
                preferred: true,
                ..
            } | ExprKind::AlignOfExpr(_, true)
        );
        if matches!(
            e.value,
            ExprKind::AlignOf {
                preferred: false,
                ..
            }
        ) {
            return self.gcc_capped_alignment(c, ty, abi);
        }
        if !gnu || self.dialect.target().family != TargetFamily::X86 {
            return abi;
        }
        let mut scalar = ty;
        loop {
            scalar = match scalar {
                Type::Array { element, .. } | Type::VariableArray { element, .. } => element,
                Type::Defined(id) => match &self.definitions[id.0 as usize].kind {
                    crate::ir::TypeDefinitionKind::Enum {
                        underlying: Some(underlying),
                        ..
                    } => underlying,
                    _ => break,
                },
                _ => break,
            };
        }
        match scalar {
            Type::Numeric(NumericType::Integer {
                width: 33..=64,
                bit_precise: true,
                ..
            }) if self.flavor().is_gcc() => abi.max(8),
            Type::Numeric(NumericType::Integer {
                bit_precise: true, ..
            }) => abi,
            Type::Numeric(NumericType::Integer { width: 64, .. })
            | Type::Numeric(NumericType::Float(crate::ir::FloatType::F64)) => abi.max(8),
            _ => abi,
        }
    }

    pub(super) fn function_alignment(&mut self, e: &crate::ast::Expr) -> u64 {
        let natural = match self.dialect.flavor() {
            CompilerFlavor::Clang => 4,
            _ => 1,
        };
        self.object_alignment(e, natural)
    }

    pub(super) fn object(&self, e: &crate::ast::Expr) -> Option<QualType> {
        let id = self.references.get(&e.id)?;
        self.entities
            .ty(id)
            .or_else(|| self.prototype_parameters.get(id).copied())
    }

    pub(super) fn constant(&self, e: &crate::ast::Expr) -> Option<&Operand> {
        let id = self.references.get(&e.id)?;
        self.constants.get(id).or_else(|| {
            self.fold_const_objects
                .then(|| self.folded_objects.get(id))
                .flatten()
        })
    }
}

impl TypeResolver {
    pub(super) fn folds_object_bounds(
        &self,
        global: bool,
        storage: crate::ast::StorageClass,
    ) -> bool {
        use crate::ast::StorageClass;
        self.flavor().is_clang()
            && (global || matches!(storage, StorageClass::Static | StorageClass::Extern))
    }

    pub(super) fn folding_const_objects<T>(&mut self, f: impl FnOnce(&mut Self) -> T) -> T {
        let folds = self.flavor().is_clang();
        let previous = std::mem::replace(&mut self.fold_const_objects, folds);
        let result = f(self);
        self.fold_const_objects = previous;
        result
    }
}

impl Elaborator<'_> {
    pub(super) fn declare_folded_object(
        &mut self,
        node: crate::ast::NodeId,
        initializer: &crate::ast::Expr,
        c: QualType,
        value: BigInt,
    ) {
        let quals = self.ctypes.quals(c);
        let c = self.ctypes.unqualified(c);
        let Some(id) = self.declarations.get(&node).copied() else {
            return;
        };
        let Type::Numeric(NumericType::Integer { width, signed, .. }) = self.ir_type(c) else {
            return;
        };
        if !quals.is_const || quals.is_volatile {
            return;
        }
        let modulus = BigInt::from(1u8) << width;
        let mut value = ((value % &modulus) + &modulus) % &modulus;
        if signed && value >= (&modulus >> 1u32) {
            value -= modulus;
        }
        let ty = self.ir_type(c);
        self.folded_objects.insert(
            id,
            Operand {
                c,
                value: Value {
                    ty,
                    node: initializer.derive(ValueKind::Constant(Number::SignedInteger(value))),
                },
            },
        );
    }

    pub(super) fn declare_constant(&mut self, node: crate::ast::NodeId, operand: Operand) {
        if let Some(&id) = self.declarations.get(&node) {
            self.constants.insert(id, operand);
        }
    }

    pub(super) fn is_constant(&mut self, e: &crate::ast::Expr) -> bool {
        self.constant_value(e).is_ok_and(|value| is_folded(&value))
    }

    pub(super) fn gcc_comma_operand(&self, e: &crate::ast::Expr) -> bool {
        use crate::ast::ExprKind;
        let mut operand = e;
        while let ExprKind::Paren(inner) = &operand.value {
            operand = inner;
        }
        self.dialect.flavor().is_gcc() && matches!(operand.value, ExprKind::Comma { .. })
    }

    pub(super) fn builtin_constant_p(&mut self, e: &crate::ast::Expr) -> bool {
        !self.gcc_comma_operand(e) && (self.is_constant(e) || self.string_literal_start(e))
    }

    fn string_literal_start(&mut self, e: &crate::ast::Expr) -> bool {
        use crate::ast::ExprKind;
        use crate::const_expr::{BinaryOp, UnaryOp};
        match &e.value {
            ExprKind::StringLiteral(_) => true,
            ExprKind::Cast { .. }
                if self.dialect.flavor().is_clang()
                    && let Some(id) = self.recorded_expr(e.id)
                    && (self.ctypes.is_void(self.hir[id].ty)
                        || matches!(self.hir[id].kind, super::hir::ExprKind::UnionCast { .. })) =>
            {
                false
            }
            ExprKind::Paren(inner) | ExprKind::Cast { value: inner, .. } => {
                self.builtin_constant_p(inner)
            }
            ExprKind::Unary {
                op: UnaryOp::AddrOf,
                operand,
            } => match &operand.value {
                ExprKind::Unary {
                    op: UnaryOp::Deref,
                    operand,
                } => self.string_literal_start(operand),
                ExprKind::Index { base, index } => {
                    self.is_zero(index) && self.string_literal_start(base)
                }
                _ => false,
            },
            ExprKind::Binary {
                op: BinaryOp::Add,
                left,
                right,
            } => {
                (self.is_zero(right) && self.string_literal_start(left))
                    || (self.is_zero(left) && self.string_literal_start(right))
            }
            ExprKind::Binary {
                op: BinaryOp::Sub,
                left,
                right,
            } => self.is_zero(right) && self.string_literal_start(left),
            ExprKind::Conditional {
                condition,
                then_value,
                else_value,
            } => match self.constant_integer(condition) {
                Ok(value) if value.sign() == Sign::NoSign => self.builtin_constant_p(else_value),
                Ok(_) => self.builtin_constant_p(then_value.as_ref().unwrap_or(condition)),
                Err(_) => false,
            },
            ExprKind::Comma { right, .. } if self.dialect.flavor().is_clang() => {
                self.builtin_constant_p(right)
            }
            _ => false,
        }
    }

    fn is_zero(&mut self, e: &crate::ast::Expr) -> bool {
        self.constant_integer(e)
            .is_ok_and(|value| value.sign() == Sign::NoSign)
    }

    pub(super) fn generic_selection<'e>(
        &mut self,
        controlling: &'e crate::ast::GenericControl,
        associations: &'e [crate::ast::GenericAssociation],
    ) -> Result<&'e crate::ast::Expr, ResolveError> {
        use crate::ast::GenericControl;
        let controlling = match controlling {
            GenericControl::Type { ty } => self.unevaluated_type_name(ty)?,
            GenericControl::Expr(expr) => {
                let ty = self.expression_type(expr)?;
                self.ctypes.lvalue_conversion(ty)
            }
        };
        self.select_association(controlling, associations)
    }

    // N3348: generic selection bounds are neither evaluated nor required to be constant.
    fn unevaluated_type_name(&mut self, name: &TypeName) -> Result<QualType, ResolveError> {
        let provisional = std::mem::replace(&mut self.provisional_extents, true);
        let resolved = self.resolve_type_name(name);
        self.provisional_extents = provisional;
        resolved
    }

    // c2y matches a type-name operand as written; only an expression operand is lvalue-converted.
    pub(super) fn select_association<'e>(
        &mut self,
        controlling: QualType,
        associations: &'e [crate::ast::GenericAssociation],
    ) -> Result<&'e crate::ast::Expr, ResolveError> {
        use crate::ast::GenericAssociation;
        let mut selected = None;
        let mut fallback = None;
        for association in associations {
            match association {
                GenericAssociation::Default(value) => fallback = Some(value),
                GenericAssociation::Type { ty, value } => {
                    let ty = self.unevaluated_type_name(ty)?;
                    if self.ctypes.compatible(ty, controlling) {
                        if selected.is_some() {
                            return Err(ResolveError::Rejected("ambiguous generic selection"));
                        }
                        selected = Some(value);
                    }
                }
            }
        }
        selected
            .or(fallback)
            .ok_or(ResolveError::Rejected("unselected generic association"))
    }

    pub(super) fn merge_redeclaration(
        &mut self,
        id: BindingId,
        previous: Option<QualType>,
        declared: QualType,
    ) -> Result<Option<&'static str>, ResolveError> {
        let Some(previous) = previous else {
            return Ok(None);
        };
        if let Some(composite) = self.ctypes.composite(previous, declared) {
            self.entities.declare(id, composite, false);
            return Ok(None);
        }
        let message = self.conflict_message(previous, declared)?;
        self.entities.declare(id, previous, false);
        Ok(Some(message))
    }

    /// The conflict table in wiki/concepts/ir/declarations.md: a return or object type may differ only
    /// where the layouts coincide, but a prototyped parameter list may always
    /// differ, because MSVC warns (C4028/C4030/C4031/C4052) rather than rejecting.
    fn conflict_message(
        &mut self,
        previous: QualType,
        declared: QualType,
    ) -> Result<&'static str, ResolveError> {
        if self.ctypes.is_function(previous)
            && self.ctypes.function_convention(previous)
                != self.ctypes.function_convention(declared)
        {
            return Err(ResolveError::Rejected(
                "function redeclared with a different calling convention",
            ));
        }
        let returns = self
            .ctypes
            .function_parts(previous)
            .map(|(ret, ..)| ret)
            .zip(self.ctypes.function_parts(declared).map(|(ret, ..)| ret));
        if let Some((previous_return, declared_return)) = returns {
            if self.ctypes.compatible(previous_return, declared_return) {
                return Ok("function redeclared with a different parameter list");
            }
            if same_layout(
                &self.ir_type(previous_return),
                &self.ir_type(declared_return),
            ) {
                return Ok(
                    "function redeclared with a different integer return type of the same size",
                );
            }
            return Err(ResolveError::Rejected(
                "conflicting types for function redeclaration",
            ));
        }
        if same_layout(&self.ir_type(previous), &self.ir_type(declared)) {
            return Ok("redeclaration with a different integer type of the same size");
        }
        Err(ResolveError::Rejected(
            "conflicting types for redeclaration",
        ))
    }
}

impl TypeResolver {
    pub(super) fn require_modifiable_lvalue(&self, q: QualType) -> Result<(), ResolveError> {
        if self.ctypes.is_array(q) {
            return Err(ResolveError::Rejected("cannot assign to an array type"));
        }
        if self.ctypes.quals(q).is_const {
            return Err(ResolveError::Rejected(
                "cannot assign to a const-qualified lvalue",
            ));
        }
        if self.has_const_member(q, &mut Vec::new()) {
            return Err(ResolveError::Rejected(
                "cannot assign to a variable with a const-qualified member",
            ));
        }
        Ok(())
    }

    fn has_const_member(&self, q: QualType, seen: &mut Vec<TypeId>) -> bool {
        let CTypeKind::Record { id, .. } = self.ctypes.canonical_kind(q) else {
            return false;
        };
        let id = *id;
        if seen.contains(&id) {
            return false;
        }
        seen.push(id);
        self.record_fields.get(&id).is_some_and(|fields| {
            fields.iter().any(|field| {
                self.ctypes.quals(*field).is_const || self.has_const_member(*field, seen)
            })
        })
    }

    fn integer_fits(&self, value: &BigInt, q: QualType) -> bool {
        let q = self.ctypes.enum_underlying(q).unwrap_or(q);
        let Some((width, signed)) = self.ir_type(q).integer_bits() else {
            return false;
        };
        let limit = BigInt::from(1u8) << (width - u32::from(signed));
        let min = if signed { -&limit } else { BigInt::ZERO };
        *value >= min && *value < limit
    }

    fn wider_integers(&mut self, q: QualType) -> Vec<QualType> {
        let q = self.ctypes.enum_underlying(q).unwrap_or(q);
        let Type::Numeric(NumericType::Integer { width, signed, .. }) = self.ir_type(q) else {
            return Vec::new();
        };
        let candidates: Vec<QualType> = [IntRank::Int, IntRank::Long, IntRank::LongLong]
            .into_iter()
            .map(|rank| self.ctypes.qual(CTypeKind::Int { rank, signed }))
            .collect();
        candidates
            .into_iter()
            .filter(|&wider| {
                matches!(self.ir_type(wider), Type::Numeric(NumericType::Integer { width: w, .. }) if w > width)
            })
            .collect()
    }

    fn field_alignment(&self, q: QualType, name: &str) -> Option<u64> {
        let CTypeKind::Record { id, .. } = self.ctypes.canonical_kind(q) else {
            return None;
        };
        let TypeDefinitionKind::Record {
            fields: Some(fields),
            ..
        } = &self.definitions[id.0 as usize].kind
        else {
            return None;
        };
        let types = self.record_fields.get(id)?;
        let alignments = self.field_alignments.get(id)?;
        for (index, field) in fields.iter().enumerate() {
            if field.name.as_deref() == Some(name) {
                return alignments.get(index).copied();
            }
            if field.name.is_none()
                && let Some(found) = self.field_alignment(*types.get(index)?, name)
            {
                return Some(found);
            }
        }
        None
    }

    pub(super) fn union_cast_member(
        &self,
        to: QualType,
        from: QualType,
    ) -> Result<Option<usize>, ResolveError> {
        let CTypeKind::Record { id, union: true } = self.ctypes.canonical_kind(to) else {
            return Ok(None);
        };
        if self.ctypes.compatible_unqualified(from, to) {
            return Ok(None);
        }
        if self.dialect.flavor().is_msvc() {
            return Err(ResolveError::Rejected(
                "cast from a member to a union is not supported by MSVC",
            ));
        }
        let TypeDefinitionKind::Record {
            fields: Some(fields),
            ..
        } = &self.definitions[id.0 as usize].kind
        else {
            return Err(ResolveError::Rejected("cast to incomplete union type"));
        };
        let from = self.ctypes.unqualified_view(from);
        fields
            .iter()
            .zip(self.record_fields.get(id).into_iter().flatten())
            .position(|(field, member)| {
                field.name.is_some() && self.ctypes.unqualified_view(*member) == from
            })
            .map(Some)
            .ok_or(ResolveError::Rejected(
                "cast to union type from type not present in union",
            ))
    }
}

impl Elaborator<'_> {
    pub(super) fn offsetof_member<'e>(
        &mut self,
        root: Type,
        member: &'e crate::ast::Expr,
    ) -> Result<OffsetOfPath<'e>, ResolveError> {
        use crate::ast::ExprKind;
        match &member.value {
            ExprKind::Identifier(name) => {
                let (ty, offset) = self.offsetof_field(root, name)?;
                Ok(OffsetOfPath {
                    ty,
                    offset,
                    runtime_indices: Vec::new(),
                })
            }
            ExprKind::Member {
                base,
                field,
                arrow: false,
            } => {
                let path = self.offsetof_member(root, base)?;
                let (ty, field_offset) = self.offsetof_field(path.ty, &field.value)?;
                Ok(OffsetOfPath {
                    ty,
                    offset: path.offset.wrapping_add(field_offset),
                    runtime_indices: path.runtime_indices,
                })
            }
            ExprKind::Index { base, index } => {
                let mut path = self.offsetof_member(root, base)?;
                let Type::Array { element, .. } = path.ty else {
                    return Err(ResolveError::Rejected("offsetof index of non-array"));
                };
                let size = self.storage((*element).clone())?.size_bytes;
                path.ty = *element;
                match self.constant_integer(index) {
                    Ok(constant) => {
                        let wrapped = u64::try_from(constant & BigInt::from(u64::MAX))
                            .map_err(|_| ResolveError::Internal("offsetof index out of range"))?;
                        path.offset = path.offset.wrapping_add(size.wrapping_mul(wrapped));
                    }
                    Err(_) => path.runtime_indices.push((index, size)),
                }
                Ok(path)
            }
            _ => Err(ResolveError::Rejected("offsetof member path")),
        }
    }
}

impl TypeResolver {
    pub(super) fn field_offset(&self, ty: &Type, index: usize) -> Option<u64> {
        let Type::Defined(id) = ty else {
            return None;
        };
        let Some(TypeDefinition {
            kind:
                TypeDefinitionKind::Record {
                    layout: Some(layout),
                    ..
                },
            ..
        }) = self.definitions.get(id.0 as usize)
        else {
            return None;
        };
        layout.offsets.get(index).copied()
    }

    pub(super) fn offsetof_field(&self, ty: Type, name: &str) -> Result<(Type, u64), ResolveError> {
        let Type::Defined(id) = ty else {
            return Err(ResolveError::Rejected("offsetof field of non-record"));
        };
        if self.record_fields(id).is_none() {
            return Err(ResolveError::Rejected("offsetof incomplete or non-record"));
        }
        let (field, offset) = self
            .offsetof_lookup(id, name)
            .ok_or(ResolveError::Rejected("unknown offsetof member"))?;
        if field.bit_width.is_some() {
            return Err(ResolveError::Rejected("offsetof bit-field"));
        }
        Ok((field.ty.clone(), offset))
    }

    fn offsetof_lookup(&self, id: TypeId, name: &str) -> Option<(&Field, u64)> {
        let (fields, offsets) = self.record_fields(id)?;
        fields
            .iter()
            .zip(offsets)
            .find_map(|(field, &offset)| match (&field.name, &field.ty) {
                (Some(field_name), _) if field_name == name => Some((&field.value, offset)),
                (None, Type::Defined(inner)) => self
                    .offsetof_lookup(*inner, name)
                    .map(|(field, inner_offset)| (field, offset + inner_offset)),
                _ => None,
            })
    }
}

impl Elaborator<'_> {
    pub(super) fn ms_asm_field(
        &self,
        name: &str,
        declared_before: BindingId,
    ) -> Result<Option<(Type, u64)>, ResolveError> {
        let mut tags = self
            .tag_bindings
            .iter()
            .filter(|(binding, _)| binding.0 < declared_before.0)
            .collect::<Vec<_>>();
        tags.sort_by_key(|(binding, _)| std::cmp::Reverse(binding.0));
        let mut shadowed = HashSet::new();
        let mut records = Vec::new();
        for (_, id) in tags {
            let definition = &self.definitions[id.0 as usize];
            if matches!(definition.kind, TypeDefinitionKind::Record { .. })
                && let Some(name) = &definition.name
                && shadowed.insert(name.as_str())
            {
                self.with_anonymous_records(*id, &mut records);
            }
        }
        let mut hits = records
            .into_iter()
            .filter_map(|id| self.flattened_field(id, name));
        match (hits.next(), hits.next()) {
            (hit, None) => Ok(hit),
            (_, Some(_)) => Err(ResolveError::Rejected("ambiguous member name in `__asm`")),
        }
    }
}

impl TypeResolver {
    pub(super) fn fold_field(
        &self,
        record: &Type,
        index: usize,
    ) -> Result<(Type, u64), ResolveError> {
        let Type::Defined(id) = record else {
            return Err(ResolveError::Rejected("offsetof field of non-record"));
        };
        let (fields, offsets) = self
            .record_fields(*id)
            .ok_or(ResolveError::Rejected("offsetof incomplete or non-record"))?;
        let (field, offset) = fields
            .get(index)
            .zip(offsets.get(index))
            .ok_or(ResolveError::Rejected("unknown offsetof member"))?;
        Ok((field.ty.clone(), *offset))
    }

    fn record_fields(&self, id: TypeId) -> Option<(&[Span<Field>], &[u64])> {
        match self.definitions.get(id.0 as usize) {
            Some(TypeDefinition {
                kind:
                    TypeDefinitionKind::Record {
                        fields: Some(fields),
                        layout: Some(layout),
                        ..
                    },
                ..
            }) => Some((fields, &layout.offsets)),
            _ => None,
        }
    }

    fn with_anonymous_records(&self, id: TypeId, records: &mut Vec<TypeId>) {
        if records.contains(&id) {
            return;
        }
        records.push(id);
        for field in self.record_fields(id).map_or(&[][..], |(fields, _)| fields) {
            if let (None, Type::Defined(inner)) = (&field.name, &field.ty) {
                self.with_anonymous_records(*inner, records);
            }
        }
    }

    fn flattened_field(&self, id: TypeId, name: &str) -> Option<(Type, u64)> {
        let (fields, offsets) = self.record_fields(id)?;
        fields
            .iter()
            .zip(offsets)
            .find_map(|(field, offset)| match (&field.name, &field.ty) {
                (Some(field_name), ty) if field_name == name && field.bit_width.is_none() => {
                    Some((ty.clone(), *offset))
                }
                (None, Type::Defined(inner)) => self
                    .flattened_field(*inner, name)
                    .map(|(ty, inner_offset)| (ty, offset + inner_offset)),
                _ => None,
            })
    }
}

impl Elaborator<'_> {
    pub fn define_alias<'a, T>(
        &mut self,
        declarator: &Span<T>,
        name: String,
        resolved: QualType,
        explicitly_signed: bool,
        attributes: impl IntoIterator<Item = &'a Span<Attribute>>,
    ) -> Result<TypeId, ResolveError> {
        let node = declarator.id;
        let binding = *self
            .declarations
            .get(&node)
            .ok_or(ResolveError::Internal("unresolved typedef declaration"))?;
        if explicitly_signed {
            self.signed_aliases.insert(binding);
        }
        let attributes: Vec<_> = attributes.into_iter().collect();
        if transparent(attributes.iter().copied())
            && let CTypeKind::Record { id, union: true } = *self.ctypes.canonical_kind(resolved)
        {
            self.mark_transparent(id);
        }
        if let Some((id, alias)) = self.alias_definitions.get(&node).copied() {
            self.aliases.insert(binding, alias);
            return Ok(id);
        }
        if let Some(previous) = self.alias(binding)
            && let CTypeKind::Typedef { underlying, .. } = *self.ctypes.kind(previous.ty)
            && !self.typedef_redefinition_allowed(underlying, resolved)
        {
            return Err(ResolveError::Rejected(
                "typedef redefinition with different types",
            ));
        }
        let previous = self
            .alias(binding)
            .and_then(|previous| self.ctypes.typedef_alignment(previous));
        let alignment = requested_alignment(self, attributes)?.max(previous);
        let ty = self.ir_type(resolved);
        let id = self.push(TypeDefinitionKind::Alias(ty), declarator);
        self.definitions[id.0 as usize].name = Some(name.clone());
        let alias = self.ctypes.qual(CTypeKind::Typedef {
            name: name.clone(),
            underlying: resolved,
            alignment,
        });
        self.aliases.insert(binding, alias);
        self.alias_definitions.insert(node, (id, alias));
        Ok(id)
    }

    fn typedef_redefinition_allowed(&self, previous: QualType, redefined: QualType) -> bool {
        self.ctypes.compatible(previous, redefined)
            || self.flavor().is_msvc()
                && same_layout(&self.ir_type(previous), &self.ir_type(redefined))
    }

    pub(super) fn reject_variably_modified_redefinition(
        &self,
        node: crate::ast::NodeId,
        resolved: QualType,
    ) -> Result<(), ResolveError> {
        let Some(previous) = self
            .declarations
            .get(&node)
            .and_then(|binding| self.alias(*binding))
        else {
            return Ok(());
        };
        if self.ctypes.is_variably_modified(previous) || self.ctypes.is_variably_modified(resolved)
        {
            return Err(ResolveError::Rejected(
                "redefinition of typedef for variably-modified type",
            ));
        }
        Ok(())
    }

    // declarator-position type attributes change only their own declarator's base type
    pub fn resolve_declarator(
        &mut self,
        specifiers: &DeclarationSpecifiers,
        declarator: &Declarator,
        attributes: &[Span<Attribute>],
    ) -> Result<QualType, ResolveError> {
        let own = declarator
            .grouped_attributes()
            .into_iter()
            .chain(attributes)
            .collect::<Vec<_>>();
        let resolved = if !own
            .iter()
            .any(|attribute| attribute.value.is_type_attribute())
        {
            self.resolve(specifiers, declarator)?
        } else {
            let specifiers = DeclarationSpecifiers {
                ty: specifiers.ty.clone().with_type_attributes(own),
                ..specifiers.clone()
            };
            self.resolve(&specifiers, declarator)?
        };
        self.apply_convention(resolved, attributes)
    }

    pub(super) fn calling_convention<'a>(
        &mut self,
        attributes: impl IntoIterator<Item = &'a Span<Attribute>>,
    ) -> Result<Option<CallConv>, ResolveError> {
        use crate::ast::{CallingConvention as Convention, PcsConvention};
        let target = self.dialect.target();
        let family = target.family;
        let windows = target.os == TargetOs::Windows;
        let x86 = family == TargetFamily::X86;
        let x86_family = family.is_x86();
        let preserve_family = matches!(family, TargetFamily::X86_64 | TargetFamily::AArch64);
        let default_regparm = target.abi.default_regparm;
        let default_convention = target.abi.default_convention;
        let mut regparm = None;
        let mut sse_regparm = false;
        let mut calling = None;
        for attribute in attributes {
            let selected = match &attribute.value {
                Attribute::CallingConvention(convention) => match convention {
                    Convention::MsAbi if windows => Some(CallConv::C),
                    Convention::MsAbi if preserve_family => Some(CallConv::Win64),
                    Convention::SysVAbi if !windows => Some(CallConv::C),
                    Convention::SysVAbi if family == TargetFamily::X86_64 => Some(CallConv::SysV64),
                    Convention::MsAbi | Convention::SysVAbi => None,
                    Convention::Aarch64VectorPcs if family == TargetFamily::AArch64 => {
                        Some(CallConv::Aarch64VectorPcs)
                    }
                    Convention::Aarch64SvePcs if family == TargetFamily::AArch64 => {
                        Some(CallConv::Aarch64SvePcs)
                    }
                    Convention::PreserveMost if preserve_family => Some(CallConv::PreserveMost),
                    Convention::PreserveAll if preserve_family => Some(CallConv::PreserveAll),
                    Convention::PreserveNone if preserve_family => Some(CallConv::PreserveNone),
                    Convention::Pcs(pcs) if family == TargetFamily::Arm32 && !windows => {
                        Some(match pcs {
                            PcsConvention::Aapcs => CallConv::Aapcs,
                            PcsConvention::AapcsVfp => CallConv::AapcsVfp,
                        })
                    }
                    Convention::RegParm(expr) if x86 => {
                        let count = match u8::try_from(self.constant_integer(expr)?) {
                            Ok(n @ 0..=3) => n,
                            _ => {
                                return Err(ResolveError::Rejected(
                                    "regparm count must be between 0 and 3",
                                ));
                            }
                        };
                        regparm = Some(count);
                        None
                    }
                    Convention::SseRegParm => {
                        sse_regparm |= x86 && self.flavor().is_gcc();
                        None
                    }
                    Convention::Aarch64VectorPcs
                    | Convention::Aarch64SvePcs
                    | Convention::PreserveMost
                    | Convention::PreserveAll
                    | Convention::PreserveNone
                    | Convention::RegParm(_)
                    | Convention::Pcs(_) => None,
                    Convention::Cdecl
                    | Convention::Vectorcall
                    | Convention::Regcall
                    | Convention::Stdcall
                    | Convention::Fastcall
                    | Convention::Thiscall
                        if !x86_family =>
                    {
                        None
                    }
                    Convention::Cdecl
                        if family == TargetFamily::X86_64
                            && default_convention == CallConv::Win64 =>
                    {
                        Some(CallConv::Win64)
                    }
                    Convention::Cdecl => Some(CallConv::C),
                    Convention::Vectorcall => Some(CallConv::X86Vectorcall),
                    Convention::Regcall => Some(CallConv::X86Regcall),
                    Convention::Stdcall if x86 => Some(CallConv::X86Stdcall),
                    Convention::Fastcall if x86 => Some(CallConv::X86Fastcall),
                    Convention::Thiscall if x86 => Some(CallConv::X86Thiscall),
                    Convention::Stdcall | Convention::Fastcall | Convention::Thiscall => {
                        Some(CallConv::C)
                    }
                },
                _ => None,
            };
            calling = selected.or(calling);
        }
        if let Some(count) = regparm
            && count != default_regparm
            && let base @ (CallConv::C | CallConv::X86Stdcall) =
                calling.unwrap_or(default_convention)
        {
            calling = Some(CallConv::X86Regparm {
                count,
                stdcall: base == CallConv::X86Stdcall,
            });
        }
        if sse_regparm {
            calling = Some(calling.unwrap_or(CallConv::C).with_sse_regparm());
        }
        Ok(calling)
    }
}

impl TypeResolver {
    pub(super) fn default_convention(&self, name: Option<&str>) -> CallConv {
        let target = self.dialect.target();
        match name {
            Some("main" | "wmain") if !target.abi.main_takes_default_convention => CallConv::C,
            Some("WinMain" | "wWinMain" | "DllMain") if self.is_msvcrt_entry_point_scope() => {
                match target.family {
                    TargetFamily::X86 => CallConv::X86Stdcall,
                    _ => CallConv::C,
                }
            }
            _ => target.abi.default_convention,
        }
    }

    fn is_msvcrt_entry_point_scope(&self) -> bool {
        self.dialect.target().environment == TargetEnvironment::Msvc
            && !self.prototype_scope
            && (!self.typedef_scope || self.dialect.flavor().is_msvc())
    }

    pub(super) fn inherit_convention(&mut self, id: BindingId, declared: QualType) -> QualType {
        let Some(previous) = self.entities.ty(&id) else {
            return declared;
        };
        let convention = self.ctypes.function_convention(previous);
        if convention == CallConv::C || self.ctypes.function_convention(declared) != CallConv::C {
            return declared;
        }
        self.ctypes
            .with_convention(declared, convention)
            .unwrap_or(declared)
    }
}

impl Elaborator<'_> {
    pub(super) fn apply_convention<'a>(
        &mut self,
        q: QualType,
        attributes: impl IntoIterator<Item = &'a Span<Attribute>>,
    ) -> Result<QualType, ResolveError> {
        Ok(match self.calling_convention(attributes)? {
            Some(convention) => self.ctypes.with_convention(q, convention).unwrap_or(q),
            None => q,
        })
    }

    pub fn resolve(
        &mut self,
        specifiers: &DeclarationSpecifiers,
        declarator: &Declarator,
    ) -> Result<QualType, ResolveError> {
        let enclosing = std::mem::replace(
            &mut self.typedef_scope,
            specifiers.storage == StorageClass::Typedef,
        );
        let resolved = self.resolve_declared(specifiers, declarator);
        self.typedef_scope = enclosing;
        resolved
    }

    fn resolve_declared(
        &mut self,
        specifiers: &DeclarationSpecifiers,
        declarator: &Declarator,
    ) -> Result<QualType, ResolveError> {
        if declarator.is_derived() && has_machine_mode(&specifiers.ty) {
            return Err(ResolveError::Rejected(
                "mode attribute only supported for integer and floating-point types",
            ));
        }
        let base = self.base(&specifiers.ty)?;
        let base = match &specifiers.type_macro {
            Some(name) => self.ctypes.qual(CTypeKind::Macro {
                name: name.to_string(),
                underlying: base,
            }),
            None => base,
        };
        let base = self.qualify(base, &specifiers.qualifiers)?;
        let convention = self.calling_convention(&specifiers.attributes)?;
        let resolved = match convention {
            Some(convention) if has_function_declarator(declarator) => {
                self.derive(declarator, base, Some(convention))?
            }
            Some(convention) => {
                let base = self
                    .ctypes
                    .with_convention(base, convention)
                    .unwrap_or(base);
                self.derive(declarator, base, None)?
            }
            None => self.derive(declarator, base, None)?,
        };
        Ok(if specifiers.is_constexpr {
            resolved.with(Qualifiers::CONST)
        } else {
            resolved
        })
    }

    pub fn resolve_type_name(&mut self, name: &TypeName) -> Result<QualType, ResolveError> {
        let resolved = self.resolve(&name.specifiers, &name.declarator)?;
        if !self.dialect.flavor().is_gcc() {
            return Ok(resolved);
        }
        let aligned = name
            .specifiers
            .attributes
            .iter()
            .filter(|attribute| matches!(attribute.value, Attribute::Aligned(_)));
        let Some(alignment) = requested_alignment(self, aligned)? else {
            return Ok(resolved);
        };
        let spelling = self.ctypes.spelling(resolved, &self.definitions);
        Ok(self.ctypes.qual(CTypeKind::Typedef {
            name: spelling,
            underlying: resolved,
            alignment: Some(alignment),
        }))
    }

    fn base(&mut self, specifier: &TypeSpecifier) -> Result<QualType, ResolveError> {
        let kind = match specifier {
            TypeSpecifier::Void => CTypeKind::Void,
            TypeSpecifier::Inferred => {
                return self.inferred.take().ok_or(ResolveError::Rejected(
                    "'auto' type inference is not allowed here",
                ));
            }
            TypeSpecifier::Atomic(inner) => {
                let inner = self.resolve(&inner.specifiers, &inner.declarator)?;
                CTypeKind::AtomicSpecifier(inner)
            }
            TypeSpecifier::TypeOf(operand) | TypeSpecifier::TypeOfUnqual(operand) => {
                let unqualified = matches!(specifier, TypeSpecifier::TypeOfUnqual(_));
                let resolved = self.typeof_operand(operand)?;
                let spelling = match operand {
                    TypeOfOperand::Expression(expr) => expr.value.to_string(),
                    TypeOfOperand::Type(_) => self.ctypes.spelling(resolved, &self.definitions),
                };
                let keyword = if unqualified {
                    "typeof_unqual"
                } else {
                    "typeof"
                };
                CTypeKind::TypeOf {
                    spelling: format!("{keyword}({spelling})"),
                    underlying: if unqualified {
                        self.ctypes.unqualified(resolved)
                    } else {
                        resolved
                    },
                }
            }
            TypeSpecifier::Named(name) => {
                return self
                    .references
                    .get(&name.id)
                    .and_then(|binding| self.alias(*binding))
                    .ok_or(ResolveError::Internal("unknown typedef"));
            }
            TypeSpecifier::Tag(TagSpecifier::Definition(id)) => {
                let tags = std::sync::Arc::clone(&self.tags);
                let tag = Self::tag_by_id(&tags, *id)
                    .ok_or(ResolveError::Internal("unknown tag definition"))?;
                let id = self.define_tag(tag)?;
                tag_kind(tag.kind, id)
            }
            TypeSpecifier::Tag(TagSpecifier::Reference {
                kind,
                name,
                fixed_type,
            }) => {
                let id = self.referenced_tag(*kind, name)?;
                let unfixed = |types: &Self| {
                    matches!(
                        types.definitions[id.0 as usize].kind,
                        TypeDefinitionKind::Enum {
                            underlying: None,
                            ..
                        }
                    )
                };
                if let Some(fixed_type) = fixed_type
                    && unfixed(self)
                {
                    let underlying =
                        self.resolve(&fixed_type.specifiers, &fixed_type.declarator)?;
                    self.warn_underlying_qualifiers(underlying, name);
                    let underlying_ty =
                        self.object_type(underlying, "void enum underlying type")?;
                    let layout = self.storage(underlying_ty.clone())?;
                    if unfixed(self) {
                        self.ctypes.set_enum_underlying(id, underlying);
                        self.definitions[id.0 as usize].kind = TypeDefinitionKind::Enum {
                            underlying: Some(underlying_ty),
                            enumerators: None,
                            layout: Some(layout),
                        };
                    }
                }
                tag_kind(*kind, id)
            }
            TypeSpecifier::Bool => CTypeKind::Bool,
            TypeSpecifier::Complex(inner) => {
                let component = self.base(inner)?;
                let component = self.ctypes.canonical(component).ty;
                let kind = self.ctypes.kind(component);
                let valid = match kind.integer() {
                    Some(
                        IntegerKind::Char
                        | IntegerKind::SChar
                        | IntegerKind::UChar
                        | IntegerKind::Int { .. }
                        | IntegerKind::BitInt { .. },
                    ) => true,
                    Some(IntegerKind::Bool) => false,
                    None => matches!(kind, CTypeKind::Float(_)),
                };
                if !valid {
                    return Err(ResolveError::Rejected("complex component type"));
                }
                CTypeKind::Complex(component)
            }
            TypeSpecifier::Imaginary(inner) => {
                let component = self.base(inner)?;
                match self.ctypes.canonical_kind(component) {
                    CTypeKind::Float(kind) if !kind.is_decimal() => CTypeKind::Imaginary(*kind),
                    _ => {
                        return Err(ResolveError::Rejected(
                            "imaginary component must be a real floating type",
                        ));
                    }
                }
            }
            TypeSpecifier::Integer(IntegerType::Char { signed }) => match signed {
                None => CTypeKind::Char,
                Some(true) => CTypeKind::SChar,
                Some(false) => CTypeKind::UChar,
            },
            TypeSpecifier::Integer(IntegerType::Ranked { rank, signed }) => CTypeKind::Int {
                rank: match rank {
                    IntegerRank::Short => IntRank::Short,
                    IntegerRank::Int => IntRank::Int,
                    IntegerRank::Long => IntRank::Long,
                    IntegerRank::LongLong => IntRank::LongLong,
                    IntegerRank::Int128 => {
                        if self.dialect.target().pointer_width <= 32
                            && !self.dialect.options().force_enable_int128
                        {
                            return Err(ResolveError::Rejected(
                                "__int128 is not supported on this target",
                            ));
                        }
                        IntRank::Int128
                    }
                },
                signed: *signed != Some(false),
            },
            TypeSpecifier::Integer(IntegerType::BitInt { width, signed }) => {
                let width = u32::try_from(self.constant_integer(width)?)
                    .map_err(|_| ResolveError::Rejected("invalid _BitInt width"))?;
                if width < if *signed { 2 } else { 1 } || width > super::validate::BIT_INT_MAX_WIDTH
                {
                    return Err(ResolveError::Rejected("invalid _BitInt width"));
                }
                CTypeKind::BitInt {
                    width,
                    signed: *signed,
                }
            }
            TypeSpecifier::Floating(float) => CTypeKind::Float(match float {
                FloatingType::BFloat16 => FloatKind::BFloat16,
                FloatingType::Float16 => FloatKind::Float16,
                FloatingType::Fp16 => FloatKind::Fp16,
                FloatingType::Float => FloatKind::Float,
                FloatingType::Double => FloatKind::Double,
                FloatingType::LongDouble => FloatKind::LongDouble,
                FloatingType::Float32 => FloatKind::Float32,
                FloatingType::Float64 => FloatKind::Float64,
                FloatingType::Float32x => FloatKind::Float32x,
                FloatingType::Float64x if self.dialect.target().float64x_format().is_some() => {
                    FloatKind::Float64x
                }
                FloatingType::Float128 if self.dialect.target().has_float128() => {
                    FloatKind::Float128
                }
                FloatingType::Float128Ext => FloatKind::Float128,
                FloatingType::Float80
                    if self.dialect.target().long_double == LongDoubleFormat::X87 =>
                {
                    FloatKind::LongDouble
                }
                FloatingType::Decimal32 => FloatKind::Decimal32,
                FloatingType::Decimal64 => FloatKind::Decimal64,
                FloatingType::Decimal64x => FloatKind::Decimal64x,
                FloatingType::Decimal128 => FloatKind::Decimal128,
                FloatingType::Float64x | FloatingType::Float128 | FloatingType::Float80 => {
                    return Err(ResolveError::Rejected(
                        "floating type is not supported on this target",
                    ));
                }
            }),
            TypeSpecifier::Mode(mode) => {
                let base = self.base(&mode.base)?;
                return self.machine_mode(base, &mode.mode);
            }
            TypeSpecifier::Vector(crate::ast::VectorType {
                element,
                size: crate::ast::VectorSize::SveBits(bits),
            }) => {
                let element = self.base(element)?;
                return self.sve_fixed_vector(element, bits);
            }
            TypeSpecifier::Vector(vector) => {
                let element = self.base(&vector.element)?;
                let kind = self.ctypes.canonical_kind(element);
                let valid = match kind.integer() {
                    Some(
                        IntegerKind::Char
                        | IntegerKind::SChar
                        | IntegerKind::UChar
                        | IntegerKind::Int { .. },
                    ) => true,
                    Some(IntegerKind::BitInt { width, .. }) => {
                        if !width.is_power_of_two() {
                            return Err(ResolveError::Rejected(
                                "'_BitInt' vector element width must be a power of 2",
                            ));
                        }
                        self.dialect.flavor() == CompilerFlavor::Clang
                    }
                    Some(IntegerKind::Bool) => false,
                    None => match kind {
                        CTypeKind::Float(kind) => {
                            !kind.is_decimal() || self.dialect.flavor() == CompilerFlavor::Gcc
                        }
                        _ => false,
                    },
                };
                if !valid {
                    return Err(ResolveError::Rejected(
                        "vector element must be an integer or real floating type",
                    ));
                }
                let element_bytes = self.storage(self.ir_type(element))?.size_bytes;
                let (bytes, lanes) = match &vector.size {
                    crate::ast::VectorSize::Bytes(expression) => {
                        let bytes = self
                            .vector_count(expression, "vector_size must be a positive constant")?;
                        if bytes % element_bytes != 0 {
                            return Err(ResolveError::Rejected(
                                "vector_size must be a multiple of the element size",
                            ));
                        }
                        (bytes, bytes / element_bytes)
                    }
                    crate::ast::VectorSize::Lanes(expression) => {
                        let lanes = self.vector_count(
                            expression,
                            "ext_vector_type must be a positive constant",
                        )?;
                        (lanes * element_bytes, lanes)
                    }
                    crate::ast::VectorSize::SveBits(_) => {
                        return Err(ResolveError::Internal("SVE vector size"));
                    }
                };
                let lanes = u32::try_from(lanes)
                    .map_err(|_| ResolveError::Rejected("vector lane count is too large"))?;
                CTypeKind::Vector {
                    element: self.ctypes.canonical(element).local_unqualified(),
                    lanes,
                    bytes,
                    scalable: None,
                }
            }
            TypeSpecifier::FixedPoint(fixed) => CTypeKind::FixedPoint(FixedType {
                kind: match fixed.kind {
                    FixedPointKind::Fract => FixedKind::Fract,
                    FixedPointKind::Accum => FixedKind::Accum,
                },
                rank: match fixed.rank {
                    FixedPointRank::Short => FixedRank::Short,
                    FixedPointRank::Default => FixedRank::Default,
                    FixedPointRank::Long => FixedRank::Long,
                    FixedPointRank::LongLong => FixedRank::LongLong,
                },
                signed: fixed.signed,
                saturating: fixed.saturated,
            }),
            TypeSpecifier::TargetBuiltin(name) if name == "__builtin_va_list" => {
                return Ok(self
                    .resolver
                    .ctypes
                    .va_list_type(self.resolver.dialect.target()));
            }
            TypeSpecifier::TargetBuiltin(name) if name == "__builtin_ms_va_list" => {
                if !self.has_ms_va_list() {
                    return Err(ResolveError::Rejected(
                        "unknown type name '__builtin_ms_va_list'",
                    ));
                }
                let char_type = self.ctypes.qual(CTypeKind::Char);
                return Ok(self.ctypes.pointer(char_type));
            }
            TypeSpecifier::TargetBuiltin(name) => {
                return self
                    .gcc_target_type(name)
                    .ok_or(ResolveError::Rejected("unknown type name"));
            }
        };
        Ok(self.ctypes.qual(kind))
    }

    fn typeof_operand(&mut self, operand: &TypeOfOperand) -> Result<QualType, ResolveError> {
        match operand {
            TypeOfOperand::Type(ty) => self.resolve_type_name(ty),
            TypeOfOperand::Expression(expr) => self.typeof_expression(expr),
        }
    }

    pub(super) fn typeof_expression(
        &mut self,
        e: &crate::ast::Expr,
    ) -> Result<QualType, ResolveError> {
        let typed = self.typed(e)?;
        if typed.bits.is_some() {
            return Err(ResolveError::Rejected("typeof applied to a bit-field"));
        }
        Ok(typed.c)
    }

    fn derive(
        &mut self,
        declarator: &Declarator,
        q: QualType,
        innermost: Option<CallConv>,
    ) -> Result<QualType, ResolveError> {
        match declarator {
            Declarator::Name(_) | Declarator::Abstract => Ok(q),
            Declarator::Grouped(inner) => self.derive(inner, q, innermost),
            Declarator::Attributed { inner, attributes } => {
                let q = self.apply_convention(q, attributes)?;
                self.derive(inner, q, innermost)
            }
            Declarator::Pointer {
                inner,
                qualifiers,
                attributes,
            } => {
                let q = self.apply_convention(q, attributes)?;
                let pointer = self.ctypes.pointer(q);
                let q = self.qualify(pointer, qualifiers)?;
                self.derive(inner, q, innermost)
            }
            Declarator::BlockPointer {
                inner,
                qualifiers,
                attributes,
            } => {
                let q = self.apply_convention(q, attributes)?;
                let pointer = self.ctypes.block_pointer(q);
                let q = self.qualify(pointer, qualifiers)?;
                self.derive(inner, q, innermost)
            }
            Declarator::Array { .. } => {
                let mut extents = Vec::new();
                let mut core = declarator;
                while let Declarator::Array { inner, size, .. } = core {
                    extents.push(match size {
                        ArraySize::Unspecified => Extent::Incomplete,
                        ArraySize::Star => Extent::Variable(None),
                        ArraySize::Expression(expr) => match self.extents.get(&expr.id) {
                            Some(_) if self.signature_parameters => Extent::Variable(None),
                            Some(extent) => Extent::Variable(Some(*extent)),
                            None => match self.constant_integer(expr) {
                                Ok(length) => {
                                    let length = u64::try_from(length).map_err(|_| {
                                        ResolveError::Rejected("invalid array length")
                                    })?;
                                    if length == 0
                                        && self.flavor().is_msvc()
                                        && !self.features().ms_extensions
                                    {
                                        return Err(ResolveError::Rejected(
                                            "zero-size array is not allowed with /Za",
                                        ));
                                    }
                                    Extent::Fixed(length)
                                }
                                Err(_) if self.prototype_scope || self.provisional_extents => {
                                    Extent::Variable(None)
                                }
                                Err(error) => return Err(error),
                            },
                        },
                    });
                    core = inner;
                }
                let (core, mut q, _) = self.apply_pointers(core, q)?;
                for extent in extents {
                    if self.ctypes.is_void(q) {
                        return Err(ResolveError::Rejected("void array element"));
                    }
                    if matches!(self.ctypes.canonical_kind(q), CTypeKind::Sizeless(_)) {
                        return Err(ResolveError::Rejected(
                            "array elements cannot have a sizeless type",
                        ));
                    }
                    if let Ok(natural) = self.storage(self.ir_type(q)) {
                        let storage = match self.ctypes.typedef_alignment(q) {
                            Some(_) => self.typedef_storage(q, natural)?,
                            None => natural,
                        };
                        if storage.size_bytes % u64::from(storage.alignment_bytes) != 0 {
                            return Err(ResolveError::Rejected(
                                "array element size is not a multiple of its alignment",
                            ));
                        }
                    }
                    q = self.ctypes.qual(CTypeKind::Array { element: q, extent });
                }
                self.derive(core, q, innermost)
            }
            Declarator::Function { inner, parameters } => {
                let mut params = Vec::new();
                let mut shadowed = Vec::new();
                let resolved_all = parameters.parameters().iter().try_for_each(|parameter| {
                    let signature = std::mem::replace(&mut self.signature_parameters, true);
                    let resolved =
                        self.resolve_parameter(&parameter.specifiers, &parameter.declarator);
                    self.signature_parameters = signature;
                    let resolved = resolved?;
                    if self.ctypes.is_void(resolved) {
                        return Err(ResolveError::Rejected("void parameter"));
                    }
                    if let Some(&binding) = self.declarations.get(&parameter.id) {
                        let declared_array =
                            parameter.declarator.array_parameter().unwrap_or_default();
                        let adjusted =
                            self.adjusted_parameter(resolved, declared_array.qualifiers.into());
                        shadowed
                            .push((binding, self.prototype_parameters.insert(binding, adjusted)));
                    }
                    params.push(match parameters {
                        ParameterList::IdentifierList { .. } => self.promoted_parameter(resolved),
                        _ => resolved,
                    });
                    Ok(())
                });
                for (binding, previous) in shadowed.into_iter().rev() {
                    match previous {
                        Some(previous) => self.prototype_parameters.insert(binding, previous),
                        None => self.prototype_parameters.remove(&binding),
                    };
                }
                resolved_all?;
                let prototyped = match parameters {
                    ParameterList::IdentifierList { .. } => false,
                    ParameterList::Empty => self.dialect.features().empty_parens_are_prototype,
                    ParameterList::Prototype { .. } | ParameterList::Void => true,
                };
                let (core, ret, return_convention) = self.apply_pointers(inner, q)?;
                let variadic = parameters.is_variadic();
                let convention = self.default_convention(direct_name(core));
                let q = self.ctypes.qual(CTypeKind::Function {
                    ret,
                    params,
                    variadic,
                    prototyped,
                    convention: if variadic && !convention.admits_variadic() {
                        CallConv::C
                    } else {
                        convention
                    },
                });
                let q = match return_convention {
                    Some(convention) => self.ctypes.with_convention(q, convention).unwrap_or(q),
                    None => q,
                };
                let q = match innermost {
                    Some(convention) if !has_function_declarator(core) => {
                        self.ctypes.with_convention(q, convention).unwrap_or(q)
                    }
                    _ => q,
                };
                self.derive(core, q, innermost)
            }
        }
    }

    pub(super) fn resolve_parameter(
        &mut self,
        specifiers: &DeclarationSpecifiers,
        declarator: &Declarator,
    ) -> Result<QualType, ResolveError> {
        let enclosing = std::mem::replace(&mut self.prototype_scope, true);
        let resolved = self.resolve(specifiers, declarator);
        self.prototype_scope = enclosing;
        resolved
    }
}

impl TypeResolver {
    pub(super) fn promoted_parameter(&mut self, declared: QualType) -> QualType {
        let adjusted = self.ctypes.adjust_parameter(declared);
        let promoted = self
            .ctypes
            .default_promotion(adjusted, self.dialect.target());
        self.ctypes.unqualified(promoted)
    }

    pub(super) fn parameter_shape(
        &mut self,
        resolved: QualType,
        declared_array: ArrayDeclarator,
    ) -> Result<ParameterShape, ResolveError> {
        let written = self.object_type(resolved, "void parameter")?;
        let extent = match &written {
            Type::Array { length, .. } => {
                Some(length.map_or(ArrayExtent::Unspecified, ArrayExtent::Fixed))
            }
            Type::VariableArray { extent, .. } => Some(ArrayExtent::Variable(*extent)),
            #[expect(
                slate::sensitive_wildcard,
                reason = "array parameters are the ones adjusted to pointers that take the declarator's qualifiers; every other parameter keeps its own"
            )]
            _ => None,
        };
        let qualifiers = match extent {
            Some(_) => declared_array.qualifiers.into(),
            None => self.ctypes.quals(resolved),
        };
        let array = extent.map(|extent| ArrayParameter {
            extent,
            guaranteed: declared_array.is_static,
        });
        let adjusted = self.adjusted_parameter(resolved, qualifiers);
        Ok(ParameterShape {
            ty: self.ir_type(adjusted),
            adjusted,
            qualifiers,
            array,
        })
    }

    pub(super) fn adjusted_parameter(&mut self, q: QualType, array: Qualifiers) -> QualType {
        if let Some((element, _)) = self.ctypes.element(q) {
            return self.ctypes.pointer(element).with(array);
        }
        if self.ctypes.is_function(q) {
            return self.ctypes.pointer(q);
        }
        q
    }
}

impl Elaborator<'_> {
    fn apply_pointers<'d>(
        &mut self,
        mut core: &'d Declarator,
        mut q: QualType,
    ) -> Result<(&'d Declarator, QualType, Option<CallConv>), ResolveError> {
        let mut deferred = None;
        loop {
            let (inner, qualifiers, attributes, is_block) = match core {
                Declarator::Pointer {
                    inner,
                    qualifiers,
                    attributes,
                } => (inner, qualifiers, attributes, false),
                Declarator::BlockPointer {
                    inner,
                    qualifiers,
                    attributes,
                } => (inner, qualifiers, attributes, true),
                _ => break,
            };
            if let Some(convention) = self.calling_convention(attributes)? {
                match self.ctypes.with_convention(q, convention) {
                    Some(converted) => q = converted,
                    None => deferred = Some(convention),
                }
            }
            let pointer = if is_block {
                self.ctypes.block_pointer(q)
            } else {
                self.ctypes.pointer(q)
            };
            q = self.qualify(pointer, qualifiers)?;
            core = inner;
        }
        Ok((core, q, deferred))
    }

    fn qualify(
        &mut self,
        q: QualType,
        qualifiers: &crate::ast::Qualifiers,
    ) -> Result<QualType, ResolveError> {
        let q = q.with((*qualifiers).into());
        let Some(space) = self.pointer_space(qualifiers)? else {
            return Ok(q);
        };
        if space == PointerSpace::Default && self.ctypes.is_pointer(q) {
            return Ok(q);
        }
        self.ctypes
            .pointer_in(q, space)
            .ok_or(ResolveError::Rejected(
                "__ptr32, __ptr64, __sptr and __uptr only apply to pointers",
            ))
    }

    fn pointer_space(
        &self,
        qualifiers: &crate::ast::Qualifiers,
    ) -> Result<Option<PointerSpace>, ResolveError> {
        let crate::ast::Qualifiers {
            is_ptr32,
            is_ptr64,
            is_sptr,
            is_uptr,
            ..
        } = *qualifiers;
        if !(is_ptr32 || is_ptr64 || is_sptr || is_uptr) {
            return Ok(None);
        }
        if is_ptr32 && is_ptr64 {
            return Err(ResolveError::Rejected(
                "'__ptr32' and '__ptr64' attributes are not compatible",
            ));
        }
        if is_sptr && is_uptr {
            return Err(ResolveError::Rejected(
                "'__sptr' and '__uptr' attributes are not compatible",
            ));
        }
        Ok(Some(match self.dialect.target().pointer_width {
            32 if is_ptr64 => PointerSpace::Ptr64,
            32 if is_uptr => PointerSpace::Ptr32Uptr,
            64 if is_ptr32 && is_uptr => PointerSpace::Ptr32Uptr,
            64 if is_ptr32 => PointerSpace::Ptr32Sptr,
            _ => PointerSpace::Default,
        }))
    }

    /// C11 6.7.2.3p8: `struct S;` alone declares an incomplete tag in the
    /// current scope, hiding any outer one, rather than referring outward.
    pub(super) fn declare_forward_tag(&mut self, specifiers: &DeclarationSpecifiers) -> bool {
        let TypeSpecifier::Tag(TagSpecifier::Reference {
            kind,
            name,
            fixed_type,
        }) = &specifiers.ty
        else {
            return false;
        };
        let Some(binding) = self.tag_binding(name) else {
            return false;
        };
        if fixed_type.is_some() || self.tag_bindings.contains_key(&binding) {
            return false;
        }
        let id = self.push(incomplete_tag(*kind), name);
        self.definitions[id.0 as usize].name = Some(name.value.clone());
        self.tag_bindings.insert(binding, id);
        true
    }

    pub(super) fn failed_definition(&self, c: QualType) -> bool {
        let mut c = c;
        while let Some((element, _)) = self.ctypes.element(c) {
            c = element;
        }
        let CTypeKind::Record { id, .. } = self.ctypes.canonical_kind(c) else {
            return false;
        };
        self.tag_failures
            .keys()
            .any(|tag| self.tag_ids.get(tag) == Some(id))
    }

    fn collect_member_names(&self, record: QualType, names: &mut HashSet<String>) {
        let CTypeKind::Record { id, .. } = self.ctypes.canonical_kind(record) else {
            return;
        };
        let (
            TypeDefinitionKind::Record {
                fields: Some(fields),
                ..
            },
            Some(types),
        ) = (
            &self.definitions[id.0 as usize].kind,
            self.record_fields.get(id),
        )
        else {
            return;
        };
        for (field, member) in fields.iter().zip(types) {
            match &field.name {
                Some(name) => {
                    names.insert(name.clone());
                }
                None => self.collect_member_names(*member, names),
            }
        }
    }

    fn is_anonymous_member(&self, id: TagId) -> bool {
        self.tags.iter().any(|tag| {
            let TagBody::Record(items) = &tag.body else {
                return false;
            };
            items.iter().any(|item| {
                matches!(
                    &item.value,
                    FieldItemKind::Field(declaration)
                        if declaration.declarators.is_empty()
                            && declaration.specifiers.ty
                                == TypeSpecifier::Tag(TagSpecifier::Definition(id))
                )
            })
        })
    }

    fn define_tag(&mut self, tag: &Span<TagDefinition>) -> Result<TypeId, ResolveError> {
        if let Some(error) = self.tag_failures.get(&tag.value.id) {
            return Err(error.clone());
        }
        if let Some(id) = self.tag_ids.get(&tag.value.id).copied() {
            return Ok(id);
        }
        let variable_members =
            self.flavor().is_gcc() && self.function_names.is_some() && !self.prototype_scope;
        if variable_members && let Some((_, member)) = variable_member(&self.tags, tag.value.id) {
            let member = member.declarator.clone();
            let _ = self.bind_extents(&member);
        }
        let provisional = self.provisional_extents;
        self.provisional_extents |= variable_members;
        let defined = self.define_new_tag(tag);
        self.provisional_extents = provisional;
        if let Err(error) = &defined {
            self.tag_failures.insert(tag.value.id, error.clone());
        }
        defined
    }

    fn define_new_tag(&mut self, span: &Span<TagDefinition>) -> Result<TypeId, ResolveError> {
        let tag = &span.value;
        let binding = *self
            .tag_definitions
            .get(&tag.id)
            .ok_or(ResolveError::Internal("unresolved tag definition"))?;
        let previous = self
            .tag_bindings
            .get(&binding)
            .map(|id| self.same_tag_kind(tag.kind, *id))
            .transpose()?;
        let redefines = previous.filter(|id| is_complete(&self.definitions[id.0 as usize].kind));
        let redefined_fields = redefines.and_then(|id| self.record_fields.get(&id).cloned());
        let id = match previous {
            Some(id) => {
                if redefines.is_none() {
                    self.definition_spans[id.0 as usize] = span.derive(());
                }
                id
            }
            None => self.push(incomplete_tag(tag.kind), span),
        };
        self.tag_ids.insert(tag.id, id);
        self.tag_bindings.insert(binding, id);
        self.definitions[id.0 as usize].name = tag.name.clone();
        let kind = match &tag.body {
            TagBody::Record(items) => {
                let union = tag.kind == TagKind::Union;
                self.check_attributes(&tag.attributes, Subject::Record { union })?;
                let mut fields = Vec::new();
                let mut field_types = Vec::new();
                let mut counters = Vec::new();
                let mut members = HashSet::new();
                let mut unresolved = Vec::new();
                let mut requests = Vec::new();
                let mut item_starts = Vec::with_capacity(items.len() + 1);
                for item in items {
                    item_starts.push(fields.len());
                    if let FieldItemKind::StaticAssert(assertion) = &item.value {
                        let failure = super::checker::static_assertion_error(self, assertion);
                        self.diagnostics.extend(failure);
                        continue;
                    }
                    let FieldItemKind::Field(declaration) = &item.value else {
                        continue;
                    };
                    if declaration.declarators.is_empty() {
                        // a tagged struct/union body with no declarator declares the tag, not a member
                        let anonymous = match &declaration.specifiers.ty {
                            TypeSpecifier::Tag(TagSpecifier::Definition(id)) => self
                                .tags
                                .iter()
                                .find(|tag| tag.value.id == *id)
                                .is_some_and(|tag| tag.name.is_none() && tag.kind != TagKind::Enum),
                            _ => false,
                        };
                        let resolved =
                            self.resolve(&declaration.specifiers, &Declarator::Abstract)?;
                        let microsoft_record = self.features().microsoft_anonymous_records
                            && self.ctypes.is_record(resolved);
                        if !anonymous && !microsoft_record {
                            continue;
                        }
                        if self.flavor().is_msvc() && !self.features().ms_extensions {
                            return Err(ResolveError::Rejected(
                                "nameless struct or union member is not allowed with /Za",
                            ));
                        }
                        self.check_attributes(&declaration.specifiers.attributes, Subject::Field)?;
                        self.check_function_type_attributes(
                            &declaration.specifiers.attributes,
                            resolved,
                            DeclaredAs::Other,
                        );
                        let field = item.derive(Field {
                            name: None,
                            ty: self.object_type(resolved, "void record field")?,
                            is_const: self.ctypes.quals(resolved).is_const,
                            access: self.access_of(resolved),
                            bit_width: None,
                        });
                        self.record_c_type(&field, resolved);
                        fields.push(field);
                        field_types.push(resolved);
                        counters.push(None);
                        self.collect_member_names(resolved, &mut members);
                        if let CTypeKind::Record { id: member, .. } =
                            self.resolver.ctypes.canonical_kind(resolved)
                            && let Some(pending) = self.resolver.pending_counters.remove(member)
                        {
                            unresolved.extend(
                                pending
                                    .into_iter()
                                    .filter(|(name, _)| !members.contains(name)),
                            );
                        }
                        requests.push(field_request(
                            self,
                            &declaration.specifiers.attributes,
                            &[],
                        )?);
                    }
                    for declarator in &declaration.declarators {
                        self.check_attributes(
                            declaration
                                .specifiers
                                .attributes_with(&declarator.declarator, &declarator.attributes),
                            Subject::Field,
                        )?;
                        let resolved = self.resolve_declarator(
                            &declaration.specifiers,
                            &declarator.declarator,
                            &declarator.attributes,
                        )?;
                        self.check_function_type_attributes(
                            declaration
                                .specifiers
                                .attributes_with(&declarator.declarator, &declarator.attributes),
                            resolved,
                            DeclaredAs::Other,
                        );
                        let resolved = if declarator.bit_width.is_some() {
                            self.bit_field_type(resolved, &declaration.specifiers.ty)?
                        } else {
                            resolved
                        };
                        let ty = self.object_type(resolved, "void record field")?;
                        let bit_width = declarator
                            .bit_width
                            .as_ref()
                            .map(|expr| {
                                let value = self.constant_integer(expr)?;
                                u32::try_from(value)
                                    .map_err(|_| ResolveError::Rejected("invalid bit-field width"))
                            })
                            .transpose()?;
                        let field = declarator.derive(Field {
                            name: declarator.declarator.name().map(str::to_owned),
                            ty,
                            is_const: self.ctypes.quals(resolved).is_const,
                            access: self.access_of(resolved),
                            bit_width,
                        });
                        self.record_c_type(&field, resolved);
                        fields.push(field);
                        field_types.push(resolved);
                        let attributes = declaration
                            .specifiers
                            .attributes_with(&declarator.declarator, &declarator.attributes);
                        counters.push(attributes.clone().find_map(
                            |attribute| match &attribute.value {
                                Attribute::CountedBy(counter) => Some(counter.clone()),
                                _ => None,
                            },
                        ));
                        unresolved.extend(attributes.filter_map(
                            |attribute| match &attribute.value {
                                Attribute::CountedBy(counter) | Attribute::BoundedBy(counter)
                                    if !members.contains(counter) =>
                                {
                                    Some((counter.clone(), attribute.expansion))
                                }
                                _ => None,
                            },
                        ));
                        if let Some(name) = declarator.declarator.name() {
                            members.insert(name.to_owned());
                        }
                        let field = declarator
                            .attributes
                            .iter()
                            .chain(declarator.declarator.grouped_attributes())
                            .collect::<Vec<_>>();
                        requests.push(field_request(
                            self,
                            &declaration.specifiers.attributes,
                            &field,
                        )?);
                    }
                }
                if self.flavor().is_gcc() || self.dialect.options().late_parsed_attributes {
                    unresolved.retain(|(name, _)| !members.contains(name));
                }
                if let Some((name, loc)) = unresolved.first() {
                    if tag.name.is_some() || !self.is_anonymous_member(tag.id) {
                        return Err(super::names::ResolveError::Unresolved {
                            namespace: "member",
                            name: name.clone(),
                            loc: *loc,
                        }
                        .into());
                    }
                    self.pending_counters.insert(id, unresolved);
                }
                item_starts.push(fields.len());
                let siblings = items
                    .iter()
                    .enumerate()
                    .map(|(index, item)| match &item.value {
                        FieldItemKind::Comment(group) => {
                            Sibling::Comment(item.derive(Comment::from(group)))
                        }
                        _ => {
                            let produced = &fields[item_starts[index]..item_starts[index + 1]];
                            match (produced.first(), produced.last()) {
                                (Some(first), Some(last)) => Sibling::Node {
                                    first: first.id,
                                    last: last.id,
                                },
                                _ => Sibling::Skipped,
                            }
                        }
                    })
                    .collect();
                self.own_member_comments(id, siblings);
                if field_types.iter().any(|&c| self.is_variable_record(c)) {
                    return Err(ResolveError::Unimplemented(
                        "member whose type has a variably modified member",
                    ));
                }
                if let Some(position) = fields
                    .iter()
                    .position(|field| field.ty.is_variably_modified())
                {
                    if !self.flavor().is_gcc() {
                        return Err(ResolveError::Rejected("fields must have a constant size"));
                    }
                    if self.function_names.is_none() || self.prototype_scope {
                        return Err(ResolveError::Unimplemented(
                            "variably modified member of a record outside a function body",
                        ));
                    }
                    let trailing = match tag.kind {
                        TagKind::Union => field_types.len() == 1,
                        _ => position + 1 == field_types.len(),
                    };
                    if !trailing || fields[position].bit_width.is_some() {
                        return Err(ResolveError::Unimplemented(
                            "variably modified member other than a trailing array",
                        ));
                    }
                    self.variable_records.insert(id);
                }
                let packed = self.dialect.options().layout.pack_records
                    || tag
                        .attributes
                        .iter()
                        .any(|attribute| matches!(&attribute.value, Attribute::Packed));
                let has = |wanted: &Attribute| {
                    tag.attributes
                        .iter()
                        .any(|attribute| &attribute.value == wanted)
                };
                let ms_struct = has(&Attribute::MsStruct)
                    || ((self.pragmas.is_ms_struct(tag.id)
                        || self.dialect.options().layout.ms_bitfields)
                        && !has(&Attribute::GccStruct));
                let max_field_alignment = self.pragmas.max_field_alignment(tag.id);
                let alignment = requested_alignment(self, &tag.attributes)?;
                let rules = RecordRules {
                    packed,
                    ms_struct,
                    max_field_alignment,
                };
                let storage_order = tag
                    .attributes
                    .iter()
                    .rev()
                    .find_map(|attribute| match attribute.value {
                        Attribute::ScalarStorageOrder(order) => Some(order),
                        _ => None,
                    })
                    .or_else(|| self.pragmas.storage_order(tag.id));
                let (mut layout, field_alignments) = if self.flavor().is_gcc() {
                    let (layout, field_alignments, members, shape) = self.layout_gcc_record(
                        tag.kind,
                        &fields,
                        &field_types,
                        &requests,
                        rules,
                        alignment,
                    )?;
                    self.gcc_records.insert(id, shape);
                    self.member_alignments.insert(id, members);
                    (layout, field_alignments)
                } else {
                    let (layout, field_alignments, members) = self.layout_record(
                        tag.kind,
                        &fields,
                        &field_types,
                        &requests,
                        rules,
                        alignment,
                    )?;
                    self.member_alignments.insert(id, members);
                    (layout, field_alignments)
                };
                layout.reverse_order = storage_order
                    .filter(|&order| order != self.dialect.target().endian)
                    .map(ReverseOrder::Members);
                self.record_fields.insert(id, field_types);
                self.field_counters.insert(id, counters);
                self.field_alignments.insert(id, field_alignments);
                TypeDefinitionKind::Record {
                    kind: match tag.kind {
                        TagKind::Struct => RecordKind::Struct,
                        TagKind::Union => RecordKind::Union,
                        TagKind::Enum => return Err(ResolveError::Internal("enum record body")),
                    },
                    fields: Some(fields),
                    layout: Some(layout),
                }
            }
            TagBody::Enum {
                fixed_type,
                enumerators,
            } => {
                let fixed_underlying = fixed_type
                    .as_ref()
                    .map(|fixed_type| self.resolve(&fixed_type.specifiers, &fixed_type.declarator))
                    .transpose()?
                    .map(|fixed| {
                        self.warn_underlying_qualifiers(fixed, span);
                        self.ctypes.unqualified(fixed)
                    });
                let fixed_member = match fixed_underlying {
                    Some(fixed) => {
                        let underlying = self.object_type(fixed, "void enum underlying type")?;
                        let layout = self.storage(underlying.clone())?;
                        self.ctypes.set_enum_underlying(id, fixed);
                        self.definitions[id.0 as usize].kind = TypeDefinitionKind::Enum {
                            underlying: Some(underlying),
                            enumerators: None,
                            layout: Some(layout),
                        };
                        Some(if self.dialect.features().enumerators_have_enum_type {
                            self.ctypes.qual(CTypeKind::Enum(id))
                        } else {
                            fixed
                        })
                    }
                    None => None,
                };
                let int_ty = self.ctypes.int();
                let int_only = fixed_member.is_none() && self.flavor().is_msvc();
                let mut values = Vec::new();
                let mut previous: Option<(BigInt, QualType)> = None;
                for item in enumerators {
                    let EnumItemKind::Enumerator(enumerator) = &item.value else {
                        continue;
                    };
                    let (value, own) = match (&enumerator.value, previous.take()) {
                        (Some(expr), _) => {
                            let operand = self.constant_value(expr)?;
                            let value =
                                super::fold::integer_constant(&operand.value, self.fold_target())
                                    .ok_or(ResolveError::Rejected(
                                    "nonconstant or undefined integer expression",
                                ))?;
                            let own = self.resolver.ctypes.integer_promotion(
                                operand.c,
                                None,
                                self.resolver.dialect.target(),
                            );
                            (value, own)
                        }
                        (None, Some((previous, own))) => (previous + 1, own),
                        (None, None) => (BigInt::ZERO, int_ty),
                    };
                    let value = if int_only {
                        crate::const_expr::WideInt::wrap(value, 32, true).value
                    } else {
                        value
                    };
                    let redeclared = redefines
                        .and_then(|_| self.declarations.get(&item.id))
                        .and_then(|binding| self.constants.get(binding))
                        .map(|prior| prior.c);
                    let open = match fixed_member {
                        Some(member) => {
                            if !self.integer_fits(&value, member) {
                                return Err(ResolveError::Rejected(
                                    "enumerator value outside the range of the fixed underlying type",
                                ));
                            }
                            member
                        }
                        None if self.integer_fits(&value, int_ty) => int_ty,
                        None if self.integer_fits(&value, own) => own,
                        None => self
                            .wider_integers(own)
                            .into_iter()
                            .find(|wider| self.integer_fits(&value, *wider))
                            .ok_or(ResolveError::Rejected(
                                "enumerator value overflows every integer type",
                            ))?,
                    };
                    let c = redeclared.unwrap_or(open);
                    let value_c = self.ir_type(c);
                    let number = super::fold::integer_number(&value_c, value.clone());
                    self.declare_constant(
                        item.id,
                        Operand {
                            value: Value {
                                ty: value_c,
                                node: item.derive(ValueKind::Constant(number)),
                            },
                            c,
                        },
                    );
                    previous = Some((value.clone(), c));
                    values.push((item, enumerator, value));
                }
                let is_fixed = fixed_underlying.is_some();
                let fits_int = values
                    .iter()
                    .all(|(_, _, value)| self.integer_fits(value, int_ty));
                let underlying_c = if let Some(fixed_underlying) = fixed_underlying {
                    fixed_underlying
                } else if int_only {
                    int_ty
                } else {
                    let signed = values
                        .iter()
                        .any(|(_, _, value)| value.sign() == Sign::Minus);
                    let packed = self.dialect.options().layout.short_enums
                        || tag
                            .attributes
                            .iter()
                            .any(|attribute| matches!(&attribute.value, Attribute::Packed));
                    let narrow = if packed {
                        vec![
                            if signed {
                                CTypeKind::SChar
                            } else {
                                CTypeKind::UChar
                            },
                            CTypeKind::Int {
                                rank: IntRank::Short,
                                signed,
                            },
                        ]
                    } else {
                        Vec::new()
                    };
                    let candidates: Vec<QualType> = narrow
                        .into_iter()
                        .chain(
                            [IntRank::Int, IntRank::Long, IntRank::LongLong]
                                .into_iter()
                                .map(|rank| CTypeKind::Int { rank, signed }),
                        )
                        .map(|kind| self.ctypes.qual(kind))
                        .collect();
                    candidates
                        .into_iter()
                        .find(|&candidate| {
                            values
                                .iter()
                                .all(|(_, _, value)| self.integer_fits(value, candidate))
                        })
                        .ok_or(ResolveError::Rejected(
                            "enumerator values fit no underlying integer type",
                        ))?
                };
                let mode = tag
                    .attributes
                    .iter()
                    .find_map(|attribute| match &attribute.value {
                        Attribute::Mode(mode) => Some(mode.as_str()),
                        _ => None,
                    });
                let underlying_c = match mode {
                    Some(mode) if self.dialect.flavor() == CompilerFlavor::Clang => {
                        let base = fixed_underlying.unwrap_or(int_ty);
                        self.machine_mode(base, mode)?
                    }
                    Some(mode) if !is_fixed => {
                        let narrowed = self.machine_mode(underlying_c, mode)?;
                        if !values
                            .iter()
                            .all(|(_, _, value)| self.integer_fits(value, narrowed))
                        {
                            return Err(ResolveError::Rejected(
                                "specified mode too small for enumerated values",
                            ));
                        }
                        narrowed
                    }
                    _ => underlying_c,
                };
                let underlying = self.object_type(underlying_c, "void enum underlying type")?;
                self.ctypes.set_enum_underlying(id, underlying_c);
                let enumerator_c = if !is_fixed && fits_int {
                    self.ctypes.int()
                } else if self.dialect.features().enumerators_have_enum_type {
                    self.ctypes.qual(CTypeKind::Enum(id))
                } else {
                    underlying_c
                };
                let enumerator_type = self.ir_type(enumerator_c);
                let mut entries = Vec::new();
                let mut enumerator_nodes = HashMap::new();
                let wrap_to = match self.ir_type(underlying_c) {
                    Type::Numeric(NumericType::Integer { width, signed, .. })
                        if is_fixed || !fits_int =>
                    {
                        Some((width, signed))
                    }
                    _ => None,
                };
                for (item, enumerator, value) in values {
                    let value = match wrap_to {
                        Some((width, signed)) => {
                            crate::const_expr::WideInt::wrap(value, width, signed).value
                        }
                        None => value,
                    };
                    let value = Value {
                        ty: enumerator_type.clone(),
                        node: item.derive(ValueKind::Constant(super::fold::integer_number(
                            &enumerator_type,
                            value,
                        ))),
                    };
                    self.declare_constant(
                        item.id,
                        Operand {
                            value: value.clone(),
                            c: enumerator_c,
                        },
                    );
                    let binding = match self.declarations.get(&item.id) {
                        Some(&binding) => {
                            self.enumerator_spellings.insert(
                                binding,
                                crate::ir::LiteralSpelling::enumerator(
                                    id,
                                    entries.len() as u32,
                                    &enumerator.name,
                                ),
                            );
                            binding
                        }
                        None => self.fresh_binding(),
                    };
                    let lowered = item.derive(Enumerator {
                        id: binding,
                        name: enumerator.name.clone(),
                        value,
                    });
                    enumerator_nodes.insert(item.id, lowered.id);
                    entries.push(lowered);
                }
                let siblings = enumerators
                    .iter()
                    .map(|item| match &item.value {
                        EnumItemKind::Comment(group) => {
                            Sibling::Comment(item.derive(Comment::from(group)))
                        }
                        EnumItemKind::Enumerator(_) => match enumerator_nodes.get(&item.id) {
                            Some(&node) => Sibling::Node {
                                first: node,
                                last: node,
                            },
                            None => Sibling::Skipped,
                        },
                    })
                    .collect();
                self.own_member_comments(id, siblings);
                TypeDefinitionKind::Enum {
                    underlying: Some(underlying.clone()),
                    enumerators: Some(entries),
                    layout: Some({
                        let mut layout = self.storage(underlying)?;
                        if let Some(alignment) = requested_alignment(self, &tag.attributes)? {
                            layout.alignment_bytes =
                                u32::try_from(u64::from(layout.alignment_bytes).max(alignment))
                                    .map_err(|_| {
                                        ResolveError::Rejected("enum alignment overflow")
                                    })?;
                        }
                        layout
                    }),
                }
            }
        };
        if redefines.is_some() {
            let same_member = if self.dialect.flavor().is_clang() {
                CTypes::same_or_enum_underlying
            } else {
                CTypes::same
            };
            if self.dialect.features().compatible_tag_redefinitions
                && same_tag_shape(&self.definitions[id.0 as usize].kind, &kind)
                && self.same_field_types(id, redefined_fields.as_deref(), &kind, same_member)
            {
                return Ok(id);
            }
            return Err(ResolveError::Rejected(
                "redefinition of struct, union, or enum tag",
            ));
        }
        self.definitions[id.0 as usize].kind = kind;
        if tag.kind == TagKind::Union && transparent(&tag.attributes) {
            self.mark_transparent(id);
        }
        if self.dialect.features().compatible_tag_redefinitions {
            self.join_compatible_tag(id);
        }
        Ok(id)
    }

    // clang and gcc ignore the attribute unless every member is laid out like a non-floating first
    fn mark_transparent(&mut self, id: TypeId) {
        let TypeDefinitionKind::Record {
            fields: Some(fields),
            ..
        } = &self.definitions[id.0 as usize].kind
        else {
            return;
        };
        let types: Vec<Type> = fields.iter().map(|field| field.ty.clone()).collect();
        let Some(first) = types.first() else {
            return;
        };
        let first = self.unaliased(first);
        let floating = first
            .numeric_domain()
            .is_some_and(|(component, _)| matches!(component, NumericType::Float(_)));
        if floating || matches!(first, Type::Vector { .. }) {
            return;
        }
        let layouts: Result<Vec<_>, _> = types
            .iter()
            .map(|ty| self.qualified_storage(ty.clone(), false))
            .collect();
        let Ok(layouts) = layouts else {
            return;
        };
        if layouts.iter().all(|layout| {
            layout.size_bytes == layouts[0].size_bytes
                && layout.alignment_bytes <= layouts[0].alignment_bytes
        }) {
            self.transparent_unions.insert(id);
            if let Some(members) = self.record_fields.get(&id).cloned() {
                self.ctypes.set_transparent_members(id, members);
            }
        }
    }

    // c23 tags that name each other compatible only as a group, so drop failures until the rest agree
    fn join_compatible_tag(&mut self, id: TypeId) {
        let Some(name) = self.definitions[id.0 as usize].name.clone() else {
            return;
        };
        let current = &self.definitions[id.0 as usize].kind;
        let mut candidates: Vec<TypeId> = self
            .definitions
            .iter()
            .filter(|definition| {
                definition.id != id
                    && definition.name.as_ref() == Some(&name)
                    && same_tag_shape(&definition.kind, current)
            })
            .map(|definition| definition.id)
            .collect();
        let saved = self.ctypes.tag_classes();
        let fields = self.record_fields.get(&id).cloned();
        while !candidates.is_empty() {
            self.ctypes.merge_tag_classes(id, &candidates);
            let before = candidates.len();
            candidates.retain(|&candidate| {
                self.same_field_types(
                    candidate,
                    fields.as_deref(),
                    &self.definitions[id.0 as usize].kind,
                    CTypes::compatible,
                )
            });
            if candidates.len() == before {
                return;
            }
            self.ctypes.restore_tag_classes(saved.clone());
        }
    }

    fn same_field_types(
        &self,
        id: TypeId,
        redefined: Option<&[QualType]>,
        kind: &TypeDefinitionKind,
        same_member: fn(&CTypes, QualType, QualType) -> bool,
    ) -> bool {
        if !matches!(kind, TypeDefinitionKind::Record { .. }) {
            return true;
        }
        let (Some(redefined), Some(current)) = (redefined, self.record_fields.get(&id)) else {
            return false;
        };
        let last = current.len().saturating_sub(1);
        redefined.len() == current.len()
            && redefined
                .iter()
                .zip(current)
                .enumerate()
                .all(|(index, (a, b))| {
                    same_member(&self.ctypes, *a, *b)
                        || self.same_anonymous_member(*a, *b, same_member)
                        || index == last
                            && self.dialect.flavor().is_gcc()
                            && self.flexible_or_zero_length(*a, *b, same_member)
                })
    }

    fn same_anonymous_member(
        &self,
        a: QualType,
        b: QualType,
        same_member: fn(&CTypes, QualType, QualType) -> bool,
    ) -> bool {
        let (a, b) = (self.ctypes.canonical(a), self.ctypes.canonical(b));
        let (Some(a_id), Some(b_id)) = (self.anonymous_record(a), self.anonymous_record(b)) else {
            return false;
        };
        let a_kind = &self.definitions[a_id.0 as usize].kind;
        a.quals == b.quals
            && same_tag_shape(a_kind, &self.definitions[b_id.0 as usize].kind)
            && self.same_field_types(
                b_id,
                self.record_fields.get(&a_id).map(Vec::as_slice),
                a_kind,
                same_member,
            )
    }

    fn anonymous_record(&self, ty: QualType) -> Option<TypeId> {
        let CTypeKind::Record { id, .. } = *self.ctypes.kind(ty.ty) else {
            return None;
        };
        self.definitions[id.0 as usize].name.is_none().then_some(id)
    }

    fn flexible_or_zero_length(
        &self,
        a: QualType,
        b: QualType,
        same_member: fn(&CTypes, QualType, QualType) -> bool,
    ) -> bool {
        let (Some((a, a_extent)), Some((b, b_extent))) =
            (self.ctypes.element(a), self.ctypes.element(b))
        else {
            return false;
        };
        matches!(
            (a_extent, b_extent),
            (Extent::Incomplete, Extent::Fixed(0)) | (Extent::Fixed(0), Extent::Incomplete)
        ) && same_member(&self.ctypes, a, b)
    }

    fn own_member_comments(&mut self, id: TypeId, siblings: Vec<Sibling>) {
        let inner: Vec<_> = self
            .comments
            .distribute(siblings)
            .into_iter()
            .map(|(_, comment)| comment)
            .collect();
        if !inner.is_empty() {
            self.inner_comments.insert(id, inner);
        }
    }

    pub(super) fn types_compatible(
        &mut self,
        left: &TypeName,
        right: &TypeName,
    ) -> Result<(bool, String), ResolveError> {
        let left = self.compared_type(left)?;
        let right = self.compared_type(right)?;
        let compared = format!(
            "{}, {}",
            self.render(left).canonical,
            self.render(right).canonical
        );
        Ok((self.ctypes.compatible(left, right), compared))
    }

    fn compared_type(&mut self, name: &TypeName) -> Result<QualType, ResolveError> {
        let resolved = self.resolve_type_name(name)?;
        let atomic = Qualifiers {
            is_atomic: self.ctypes.quals(resolved).is_atomic,
            ..Qualifiers::NONE
        };
        let unqualified = self.ctypes.unqualified(resolved);
        Ok(self.ctypes.canonical(unqualified).with(atomic))
    }
}

impl TypeResolver {
    pub(super) fn require_pointer_element(&self, ty: &Type) -> Result<(), ResolveError> {
        match ty {
            Type::VariableArray { element, .. } => self.require_pointer_element(element),
            Type::Array {
                element,
                length: Some(_),
            } if element.is_variably_modified() => self.require_pointer_element(element),
            Type::Void | Type::Function { .. } => Ok(()),
            #[expect(
                slate::sensitive_wildcard,
                reason = "pointee types that need no size are listed; storage decides every other type"
            )]
            ty => self.storage(ty.clone()).map(|_| ()),
        }
    }

    pub(super) fn storage(&self, ty: Type) -> Result<StorageLayout, ResolveError> {
        self.qualified_storage(ty, false)
    }

    pub(super) fn sizeof_storage(
        &self,
        ty: Type,
        atomic: bool,
    ) -> Result<StorageLayout, ResolveError> {
        if matches!(ty, Type::Void) {
            return Ok(StorageLayout {
                size_bytes: u64::from(!self.dialect.flavor().is_msvc()),
                alignment_bytes: 1,
            });
        }
        self.qualified_storage(ty, atomic)
    }

    pub(super) fn measured_storage(
        &self,
        mut ty: &Type,
        atomic: bool,
        sizeof: bool,
    ) -> Result<StorageLayout, ResolveError> {
        if !sizeof {
            loop {
                match ty {
                    Type::VariableArray { element, .. }
                    | Type::Array {
                        element,
                        length: None,
                    } => ty = element,
                    Type::Array { element, .. } if element.is_variably_modified() => {
                        ty = element;
                    }
                    _ => break,
                }
            }
        }
        self.sizeof_storage(ty.clone(), atomic)
    }

    pub(super) fn alignof_object_storage(
        &self,
        ty: &Type,
        atomic: bool,
    ) -> Result<StorageLayout, ResolveError> {
        match self.measured_storage(ty, atomic, false) {
            Err(ResolveError::Rejected("incomplete field type"))
                if matches!(self.dialect.flavor(), CompilerFlavor::Gcc) =>
            {
                Ok(StorageLayout {
                    size_bytes: 0,
                    alignment_bytes: 1,
                })
            }
            layout => layout,
        }
    }

    fn atomic_layout(&self, layout: StorageLayout) -> StorageLayout {
        match self.dialect.flavor() {
            CompilerFlavor::Gcc => self.dialect.target().gcc_atomic_storage(layout),
            CompilerFlavor::Clang => self.dialect.target().atomic_storage(layout),
            CompilerFlavor::Msvc => self.dialect.target().msvc_atomic_storage(layout),
        }
    }

    pub(super) fn atomic_object_alignment(&self, ty: &Type) -> Result<Option<u64>, ResolveError> {
        if matches!(ty, Type::Void) {
            return Ok(None);
        }
        let natural = self.qualified_storage(ty.clone(), false)?;
        let atomic = self.qualified_storage(ty.clone(), true)?;
        let alignment = u64::from(atomic.alignment_bytes);
        Ok((alignment > u64::from(natural.alignment_bytes)
            && atomic.size_bytes == natural.size_bytes.max(1).next_multiple_of(alignment))
        .then_some(alignment))
    }

    pub(super) fn effective_alignment(&self, requested: u64, natural: u64) -> u64 {
        if matches!(self.dialect.flavor(), CompilerFlavor::Clang) {
            requested
        } else {
            requested.max(natural)
        }
    }

    pub(super) fn object_alignment_override(
        &self,
        ty: &Type,
        declared: Option<QualType>,
        requested: Option<u64>,
    ) -> Result<Option<u64>, ResolveError> {
        let large_array = (declared.is_some()
            && !ty.is_variably_modified()
            && matches!(
                ty,
                Type::Array {
                    length: Some(_),
                    ..
                }
            ))
        .then(|| self.dialect.target().large_array_alignment())
        .flatten();
        let typedef_aligned = declared.is_some_and(|q| self.ctypes.typedef_alignment(q).is_some());
        let unaligned = declared.is_some_and(|q| self.is_unaligned(q));
        if requested.is_none() && large_array.is_none() && !typedef_aligned && !unaligned {
            return Ok(None);
        }
        let storage = match self.storage(ty.clone()) {
            Err(ResolveError::Rejected("incomplete field type")) => {
                let typedef = declared
                    .filter(|_| !matches!(self.dialect.flavor(), CompilerFlavor::Clang))
                    .and_then(|q| self.ctypes.typedef_alignment(q));
                return Ok(match (requested, typedef) {
                    (Some(requested), Some(typedef)) => {
                        Some(self.effective_alignment(requested, typedef))
                    }
                    (requested, typedef) => requested.or(typedef),
                });
            }
            storage => storage?,
        };
        let natural = u64::from(storage.alignment_bytes);
        let typed = match declared {
            Some(q) => u64::from(self.declared_storage(q, storage)?.alignment_bytes),
            None => natural,
        };
        let effective = match (requested, large_array) {
            (Some(requested), _) => self.effective_alignment(requested, typed),
            (None, Some(large)) if storage.size_bytes >= large => typed.max(large),
            (None, _) => typed,
        };
        Ok((effective != natural).then_some(effective))
    }

    pub(super) fn declared_alignment(&self, requested: u64, natural: u64) -> u64 {
        if matches!(self.dialect.flavor(), CompilerFlavor::Msvc) {
            requested.max(natural)
        } else {
            requested
        }
    }

    pub(super) fn typedef_storage(
        &self,
        q: QualType,
        layout: StorageLayout,
    ) -> Result<StorageLayout, ResolveError> {
        let Some(requested) = self.ctypes.typedef_alignment(q) else {
            return Ok(layout);
        };
        let alignment = self.declared_alignment(requested, u64::from(layout.alignment_bytes));
        Ok(StorageLayout {
            alignment_bytes: u32::try_from(alignment)
                .map_err(|_| ResolveError::Rejected("typedef alignment overflow"))?,
            ..layout
        })
    }

    // unlike an aligned typedef, __unaligned leaves record member layout alone
    pub(super) fn declared_storage(
        &self,
        q: QualType,
        layout: StorageLayout,
    ) -> Result<StorageLayout, ResolveError> {
        let layout = self.typedef_storage(q, layout)?;
        if self.is_unaligned(q) {
            return Ok(StorageLayout {
                alignment_bytes: 1,
                ..layout
            });
        }
        Ok(layout)
    }

    // cl.exe only honours __unaligned on pointer types
    fn is_unaligned(&self, q: QualType) -> bool {
        self.ctypes.quals(q).is_unaligned
            && (!self.dialect.flavor().is_msvc() || self.ctypes.is_pointer(q))
    }

    pub(super) fn qualified_storage(
        &self,
        ty: Type,
        atomic: bool,
    ) -> Result<StorageLayout, ResolveError> {
        let promote = |layout| {
            if atomic {
                self.atomic_layout(layout)
            } else {
                layout
            }
        };
        match ty {
            Type::Defined(id) => match &self.definitions[id.0 as usize].kind {
                TypeDefinitionKind::Alias(inner) => self.qualified_storage(inner.clone(), atomic),
                TypeDefinitionKind::Record {
                    layout: Some(layout),
                    ..
                } => Ok(promote(StorageLayout {
                    size_bytes: layout.size,
                    alignment_bytes: u32::try_from(layout.align)
                        .map_err(|_| ResolveError::Rejected("record alignment overflow"))?,
                })),
                TypeDefinitionKind::Enum {
                    layout: Some(layout),
                    ..
                } => Ok(promote(*layout)),
                TypeDefinitionKind::Enum {
                    underlying: Some(underlying),
                    ..
                } => self.qualified_storage(underlying.clone(), atomic),
                _ => Err(ResolveError::Rejected("incomplete field type")),
            },
            Type::Pointer { space, .. } => {
                Ok(promote(self.dialect.target().pointer_storage(space)))
            }
            Type::BlockPointer { .. } => Ok(promote(
                self.dialect.target().pointer_storage(PointerSpace::Default),
            )),
            Type::Array {
                element,
                length: Some(length),
            } => {
                let element = self.qualified_storage(*element, atomic)?;
                Ok(StorageLayout {
                    size_bytes: align_up(element.size_bytes, u64::from(element.alignment_bytes))?
                        .checked_mul(length)
                        .ok_or(ResolveError::Rejected("array size overflow"))?,
                    alignment_bytes: element.alignment_bytes,
                })
            }
            Type::Array { length: None, .. } | Type::Function { .. } => {
                Err(ResolveError::Rejected("incomplete field type"))
            }
            Type::Sizeless(_) => Err(ResolveError::Rejected(
                "sizeless type does not have a fixed size",
            )),
            #[expect(
                slate::sensitive_wildcard,
                reason = "types whose size depends on definitions or extents are listed; TargetInfo::storage_of is exhaustive over the rest"
            )]
            _ => Ok(promote(self.dialect.target().storage_of(ty)?)),
        }
    }

    fn ms_builtin_size(&self, ty: &Type) -> Result<Option<u64>, ResolveError> {
        match ty {
            Type::Array { length: None, .. } => Ok(None),
            Type::Array { element, .. } => self.ms_builtin_size(element),
            Type::Defined(id) => match &self.definitions[id.0 as usize].kind {
                TypeDefinitionKind::Alias(inner) => self.ms_builtin_size(inner),
                _ => Ok(None),
            },
            Type::Bool
            | Type::FixedPoint(_)
            | Type::Numeric(NumericType::Float(_))
            | Type::Numeric(NumericType::Integer {
                bit_precise: false, ..
            }) => {
                let size = self.dialect.target().storage_of(ty.clone())?.size_bytes;
                if size.is_power_of_two() {
                    Ok(Some(size))
                } else {
                    Err(ResolveError::Rejected(
                        "ms_struct layout of a fundamental type whose size is not a power of two",
                    ))
                }
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "the arithmetic fundamentals ms_struct aligns to their size are listed; pointers already align to their size, and complex, vectors and records keep natural alignment"
            )]
            _ => Ok(None),
        }
    }

    // i686 gcc aligns 8-byte integers and doubles to 8 as types but to 4 as fields
    fn gcc_field_align_cap(&self) -> Result<Option<u64>, ResolveError> {
        let target = self.dialect.target();
        let integer = Type::Numeric(NumericType::Integer {
            width: 64,
            signed: true,
            bit_precise: false,
        });
        Ok(
            (target.family == TargetFamily::X86 && target.storage_of(integer)?.alignment_bytes < 8)
                .then_some(4),
        )
    }

    fn gcc_shape(
        &self,
        c: QualType,
        ty: &Type,
        storage: StorageLayout,
    ) -> Result<gcc_layout::TypeShape, ResolveError> {
        let align = u64::from(storage.alignment_bytes) * 8;
        let shape = match ty {
            Type::Array { element, .. } | Type::VariableArray { element, .. } => {
                let inner = if element.is_variably_modified() {
                    storage
                } else {
                    self.qualified_storage((**element).clone(), false)?
                };
                let mut shape = self.gcc_shape(c, element, inner)?;
                let single = matches!(
                    ty,
                    Type::Array {
                        length: Some(1),
                        ..
                    }
                );
                if matches!(ty, Type::Array { length: None, .. }) {
                    shape.mode = Mode::Unsized;
                } else if !single && shape.mode != Mode::Block {
                    shape.mode = match storage.size_bytes {
                        1 | 2 | 4 | 8 => Mode::Integer,
                        _ => Mode::Block,
                    };
                }
                shape
            }
            Type::Defined(id) => match &self.definitions[id.0 as usize].kind {
                TypeDefinitionKind::Alias(inner) => self.gcc_shape(c, inner, storage)?,
                TypeDefinitionKind::Record { .. } => {
                    self.gcc_records
                        .get(id)
                        .copied()
                        .unwrap_or(gcc_layout::TypeShape {
                            align,
                            user_aligned: false,
                            mode: Mode::Block,
                        })
                }
                TypeDefinitionKind::Enum { .. } => gcc_layout::TypeShape {
                    align,
                    user_aligned: false,
                    mode: Mode::Integer,
                },
            },
            Type::Bool
            | Type::Pointer { .. }
            | Type::BlockPointer { .. }
            | Type::Numeric(
                NumericType::Integer {
                    bit_precise: false, ..
                }
                | NumericType::Float(FloatType::F64),
            )
            | Type::Complex(NumericType::Integer { .. } | NumericType::Float(FloatType::F64)) => {
                let wide = match ty {
                    Type::Complex(_) => storage.size_bytes >= 16,
                    _ => storage.size_bytes >= 8,
                };
                gcc_layout::TypeShape {
                    align: if wide { align.max(64) } else { align },
                    user_aligned: false,
                    mode: Mode::Integer,
                }
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "only integer, double and complex modes are capped on i686; every other type aligns the same as a type and as a field"
            )]
            _ => gcc_layout::TypeShape {
                align,
                user_aligned: false,
                mode: Mode::Other,
            },
        };
        Ok(match self.ctypes.typedef_alignment(c) {
            Some(alignment) => gcc_layout::TypeShape {
                align: alignment * 8,
                user_aligned: true,
                ..shape
            },
            None => shape,
        })
    }

    fn layout_gcc_record(
        &self,
        kind: TagKind,
        fields: &[crate::ast::Span<Field>],
        field_types: &[QualType],
        requests: &[(bool, Option<u64>)],
        rules: RecordRules,
        requested: Option<u64>,
    ) -> Result<(RecordLayout, Vec<u64>, u64, gcc_layout::TypeShape), ResolveError> {
        let mut members = Vec::with_capacity(fields.len());
        let mut required_align = requested;
        let mut unit_sizes = Vec::with_capacity(fields.len());
        let mut naturals = Vec::with_capacity(fields.len());
        for (position, ((field, &c), &(field_packed, field_aligned))) in
            fields.iter().zip(field_types).zip(requests).enumerate()
        {
            let member = self.member_storage(kind, fields.len(), position, field)?;
            let storage = self.typedef_storage(c, member)?;
            required_align = required_align
                .into_iter()
                .chain(field_aligned)
                .chain(self.required_alignment(&field.ty))
                .max();
            unit_sizes.push(storage.size_bytes);
            naturals.push(
                field
                    .bit_width
                    .is_none()
                    .then_some(u64::from(member.alignment_bytes)),
            );
            members.push(gcc_layout::Member {
                shape: self.gcc_shape(c, &field.ty, storage)?,
                field_align: u64::from(storage.alignment_bytes) * 8,
                size: checked_bit_width(field, storage)?,
                width: field.bit_width.map(u64::from),
                named: field.name.is_some(),
                packed: rules.packed || field_packed,
                aligned: field_aligned.map(|align| align * 8),
            });
        }
        let union = kind == TagKind::Union;
        let cap = self.gcc_field_align_cap()?;
        let laid_out = gcc_layout::layout(
            &members,
            &gcc_layout::Rules {
                union,
                ms_struct: rules.ms_struct,
                aligned: requested.map(|align| align * 8),
                pack: rules.max_field_alignment.map(|align| align * 8),
                initial_pack: self
                    .dialect
                    .options()
                    .layout
                    .default_max_field_alignment
                    .map(|align| align * 8),
                unnamed_bit_fields_align: self
                    .dialect
                    .target()
                    .abi
                    .zero_width_bitfield_aligns_record,
                widest_integer_align: cap.unwrap_or(16) * 8,
            },
        )?;
        let bits = |member: &gcc_layout::Member| member.width.is_some();
        let blocked = members.iter().any(|member| match member.shape.mode {
            Mode::Unsized => true,
            Mode::Block => !bits(member) && member.size != 0,
            Mode::Integer | Mode::Other => false,
        });
        let whole = members
            .iter()
            .rfind(|member| !union && !bits(member) && member.size == laid_out.size * 8);
        let mode = match whole {
            _ if blocked => Mode::Block,
            Some(member) => member.shape.mode,
            None if matches!(laid_out.size, 1 | 2 | 4 | 8) => Mode::Integer,
            None => Mode::Block,
        };
        let shape = gcc_layout::TypeShape {
            align: laid_out.align * 8,
            user_aligned: laid_out.user_aligned,
            mode,
        };
        let align = match cap {
            Some(cap) if !laid_out.user_aligned && mode == Mode::Integer => laid_out.align.min(cap),
            _ => laid_out.align,
        };
        let offsets: Vec<u64> = laid_out.positions.iter().map(|bits| bits / 8).collect();
        let bit_offsets: Vec<Option<u64>> = members
            .iter()
            .zip(&laid_out.positions)
            .map(|(member, &position)| bits(member).then_some(position))
            .collect();
        let (bit_units, field_units) = bit_field_units(
            kind,
            fields,
            &bit_offsets,
            &unit_sizes,
            laid_out.size,
            rules.ms_struct,
        );
        let underaligned = underaligned_fields(&naturals, &offsets, align);
        let member_align = members
            .iter()
            .zip(&laid_out.alignments)
            .map(|(member, &align)| match member.width {
                Some(_) => align.max(member.field_align / 8),
                None => align,
            })
            .max()
            .unwrap_or(1);
        Ok((
            RecordLayout {
                size: laid_out.size,
                align,
                required_align,
                offsets,
                bit_offsets,
                bit_units,
                field_units,
                underaligned,
                reverse_order: None,
            },
            laid_out.alignments,
            member_align,
            shape,
        ))
    }

    fn layout_record(
        &self,
        kind: TagKind,
        fields: &[crate::ast::Span<Field>],
        field_types: &[QualType],
        requests: &[(bool, Option<u64>)],
        rules: RecordRules,
        requested: Option<u64>,
    ) -> Result<(RecordLayout, Vec<u64>, u64), ResolveError> {
        if self.dialect.target().environment == TargetEnvironment::Msvc {
            let (layout, field_alignments) = self.layout_microsoft_record(
                kind,
                fields,
                field_types,
                requests,
                rules,
                requested,
            )?;
            let align = layout.align;
            return Ok((layout, field_alignments, align));
        }
        let RecordRules {
            packed,
            ms_struct,
            max_field_alignment,
        } = rules;
        let mut end_bits = 0u64;
        let mut member_align = 1;
        let mut required_align = requested;
        let mut offsets = Vec::new();
        let mut bit_offsets = Vec::new();
        let mut unit_sizes = Vec::new();
        let mut field_alignments = Vec::new();
        let mut naturals = Vec::new();
        let mut ms_unit = MsUnit::default();
        for (position, ((field, &c), &(field_packed, field_aligned))) in
            fields.iter().zip(field_types).zip(requests).enumerate()
        {
            let member = self.member_storage(kind, fields.len(), position, field)?;
            let storage = self.typedef_storage(c, member)?;
            required_align = required_align
                .into_iter()
                .chain(field_aligned)
                .chain(self.required_alignment(&field.ty))
                .max();
            unit_sizes.push(storage.size_bytes);
            let unit_bits = checked_bit_width(field, storage)?;
            let mut natural = u64::from(storage.alignment_bytes);
            if ms_struct && !field.access.atomic {
                natural = natural.max(self.ms_builtin_size(&field.ty)?.unwrap_or(1));
            }
            if ms_struct && let Some(width) = field.bit_width {
                let (position, align) = ms_unit.place(
                    kind,
                    &mut end_bits,
                    u64::from(width),
                    unit_bits,
                    packed || field_packed,
                    field_aligned,
                    max_field_alignment,
                )?;
                member_align = member_align.max(align);
                field_alignments.push(align);
                naturals.push(None);
                offsets.push(position / 8);
                bit_offsets.push(Some(position));
                continue;
            }
            ms_unit = MsUnit::default();
            let align = (if packed || field_packed { 1 } else { natural })
                .max(field_aligned.unwrap_or(1))
                .min(max_field_alignment.unwrap_or(u64::MAX));
            field_alignments.push(align);
            naturals.push(
                field
                    .bit_width
                    .is_none()
                    .then_some(u64::from(member.alignment_bytes)),
            );
            if field.bit_width == Some(0)
                && self.dialect.target().abi.zero_width_bitfield_aligns_record
            {
                member_align = member_align.max(natural);
            } else if field.bit_width != Some(0)
                && (field.name.is_some()
                    || field.bit_width.is_none()
                    || self.dialect.target().abi.zero_width_bitfield_aligns_record)
            {
                member_align = member_align.max(align);
                if let (true, Some(_), Some(max)) =
                    (packed || field_packed, field.bit_width, max_field_alignment)
                {
                    member_align = member_align.max(natural.min(max));
                }
            }
            if let Some(width) = field.bit_width {
                if width == 0 {
                    let position = if kind == TagKind::Union {
                        0
                    } else {
                        align_up(
                            end_bits,
                            natural
                                .checked_mul(8)
                                .ok_or(ResolveError::Rejected("field alignment overflow"))?,
                        )?
                    };
                    end_bits = end_bits.max(position);
                    offsets.push(position / 8);
                    bit_offsets.push(Some(position));
                    continue;
                }
                let explicit = field_aligned
                    .filter(|&align| max_field_alignment.is_none_or(|max| align <= max));
                let position = if kind == TagKind::Union {
                    0
                } else {
                    let bits = |align: u64| {
                        align
                            .checked_mul(8)
                            .ok_or(ResolveError::Rejected("field alignment overflow"))
                    };
                    let straddles = !(packed || field_packed)
                        && max_field_alignment.is_none()
                        && end_bits % bits(natural)? + u64::from(width) > unit_bits;
                    match explicit {
                        _ if straddles => align_up(end_bits, bits(align)?)?,
                        Some(explicit) => align_up(end_bits, bits(explicit)?)?,
                        None => end_bits,
                    }
                };
                let used = position
                    .checked_add(u64::from(width))
                    .ok_or(ResolveError::Rejected("record size overflow"))?;
                end_bits = end_bits.max(used);
                offsets.push(position / 8);
                bit_offsets.push(Some(position));
            } else {
                let position = if kind == TagKind::Union {
                    0
                } else {
                    align_up(end_bits.div_ceil(8), align)?
                };
                let end = position
                    .checked_add(storage.size_bytes)
                    .and_then(|bytes| bytes.checked_mul(8))
                    .ok_or(ResolveError::Rejected("record size overflow"))?;
                end_bits = end_bits.max(end);
                offsets.push(position);
                bit_offsets.push(None);
            }
        }
        let aggregate_align = member_align.max(requested.unwrap_or(1));
        let size = align_up(end_bits.div_ceil(8), aggregate_align)?;
        let underaligned = underaligned_fields(&naturals, &offsets, aggregate_align);
        let (bit_units, field_units) =
            bit_field_units(kind, fields, &bit_offsets, &unit_sizes, size, ms_struct);
        Ok((
            RecordLayout {
                size,
                align: aggregate_align,
                required_align,
                offsets,
                bit_offsets,
                bit_units,
                field_units,
                underaligned,
                reverse_order: None,
            },
            field_alignments,
            member_align,
        ))
    }

    fn member_storage(
        &self,
        kind: TagKind,
        count: usize,
        position: usize,
        field: &Field,
    ) -> Result<StorageLayout, ResolveError> {
        match &field.ty {
            Type::Array {
                element,
                length: None,
            } if kind == TagKind::Union || position + 1 == count => Ok(StorageLayout {
                size_bytes: 0,
                alignment_bytes: self
                    .qualified_storage((**element).clone(), field.access.atomic)?
                    .alignment_bytes,
            }),
            Type::VariableArray { .. } | Type::Array { .. }
                if (kind == TagKind::Union || position + 1 == count)
                    && field.ty.is_variably_modified() =>
            {
                let mut element = &field.ty;
                while let Type::VariableArray { element: inner, .. }
                | Type::Array { element: inner, .. } = element
                {
                    element = inner;
                }
                Ok(StorageLayout {
                    size_bytes: 0,
                    alignment_bytes: self
                        .qualified_storage(element.clone(), field.access.atomic)?
                        .alignment_bytes,
                })
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "only a trailing array can be a flexible member; every other field takes its full storage"
            )]
            ty => self.qualified_storage(ty.clone(), field.access.atomic),
        }
    }

    pub(super) fn is_variable_record(&self, c: QualType) -> bool {
        matches!(self.ctypes.canonical_kind(c), CTypeKind::Record { id, .. } if self.variable_records.contains(id))
    }

    pub(super) fn has_runtime_size(&self, ty: &Type) -> bool {
        match ty {
            Type::VariableArray { .. } | Type::Array { .. } => ty.is_variably_modified(),
            Type::Defined(id) => self.variable_records.contains(id),
            #[expect(
                slate::sensitive_wildcard,
                reason = "arrays and records are the only types that can hold a runtime extent by value"
            )]
            _ => false,
        }
    }

    pub(super) fn tag_site(&self, tag: TagId) -> Option<Site> {
        self.tags
            .iter()
            .find(|definition| definition.value.id == tag)
            .map(Site::new)
    }

    fn variable_record_tag(&self, tag: TagId) -> Option<TypeId> {
        self.tag_ids
            .get(&tag)
            .copied()
            .filter(|id| self.variable_records.contains(id))
    }

    pub(super) fn variable_member_declarator(&self, tag: TagId) -> Option<Declarator> {
        self.variable_record_tag(tag)?;
        variable_member(&self.tags, tag).map(|(_, declarator)| declarator.declarator.clone())
    }

    // clang's MicrosoftRecordLayoutBuilder, which clang uses for every MSVC-environment target, ms_struct or not
    fn layout_microsoft_record(
        &self,
        kind: TagKind,
        fields: &[crate::ast::Span<Field>],
        field_types: &[QualType],
        requests: &[(bool, Option<u64>)],
        rules: RecordRules,
        requested: Option<u64>,
    ) -> Result<(RecordLayout, Vec<u64>), ResolveError> {
        let union = kind == TagKind::Union;
        let max_field_alignment = if rules.packed {
            Some(1)
        } else {
            rules
                .max_field_alignment
                .filter(|pack| pack * 8 <= u64::from(self.dialect.target().pointer_width))
        };
        let mut size = 0u64;
        let mut alignment = 1u64;
        let mut required: Option<u64> = None;
        let mut after_bit_field = false;
        let mut unit_size = 0u64;
        let mut remaining_bits = 0u64;
        let mut offsets = Vec::new();
        let mut bit_offsets = Vec::new();
        let mut unit_sizes = Vec::new();
        let mut field_alignments = Vec::new();
        let mut naturals = Vec::new();
        for (position, ((field, &c), &(field_packed, field_aligned))) in
            fields.iter().zip(field_types).zip(requests).enumerate()
        {
            let storage = self.member_storage(kind, fields.len(), position, field)?;
            let unit_bits = checked_bit_width(field, storage)?;
            unit_sizes.push(storage.size_bytes);
            let typedef_alignment = match self.ctypes.typedef_alignment(c) {
                Some(_) => Some(u64::from(self.typedef_storage(c, storage)?.alignment_bytes)),
                None => None,
            };
            let mut field_required = field_aligned.into_iter().chain(typedef_alignment).max();
            let mut field_alignment = u64::from(storage.alignment_bytes);
            if field.bit_width.is_some() {
                field_alignment = field_alignment.max(field_required.unwrap_or(1));
            } else {
                field_required = field_required
                    .into_iter()
                    .chain(self.required_alignment(&field.ty))
                    .max();
                required = required.into_iter().chain(field_required).max();
            }
            if let Some(max) = max_field_alignment {
                field_alignment = field_alignment.min(max);
            }
            if field_packed {
                field_alignment = 1;
            }
            let field_alignment = field_alignment.max(field_required.unwrap_or(1));
            field_alignments.push(field_alignment);
            naturals.push(
                field
                    .bit_width
                    .is_none()
                    .then_some(u64::from(storage.alignment_bytes)),
            );
            let bit_offset = match field.bit_width {
                None => {
                    after_bit_field = false;
                    alignment = alignment.max(field_alignment);
                    let offset = if union {
                        0
                    } else {
                        align_up(size, field_alignment)?
                    };
                    size = size.max(
                        offset
                            .checked_add(storage.size_bytes)
                            .ok_or(ResolveError::Rejected("record size overflow"))?,
                    );
                    offsets.push(offset);
                    bit_offsets.push(None);
                    continue;
                }
                Some(0) if !after_bit_field => {
                    if union {
                        0
                    } else {
                        size * 8
                    }
                }
                Some(0) => {
                    after_bit_field = false;
                    if union {
                        size = size.max(storage.size_bytes);
                        0
                    } else {
                        size = align_up(size, field_alignment)?;
                        alignment = alignment.max(field_alignment);
                        size * 8
                    }
                }
                Some(width)
                    if !union
                        && after_bit_field
                        && unit_size == storage.size_bytes
                        && u64::from(width) <= remaining_bits =>
                {
                    let bit_offset = size * 8 - remaining_bits;
                    remaining_bits -= u64::from(width);
                    bit_offset
                }
                Some(width) => {
                    after_bit_field = true;
                    unit_size = storage.size_bytes;
                    if union {
                        size = size.max(storage.size_bytes);
                        0
                    } else {
                        let offset = align_up(size, field_alignment)?;
                        size = offset
                            .checked_add(storage.size_bytes)
                            .ok_or(ResolveError::Rejected("record size overflow"))?;
                        alignment = alignment.max(field_alignment);
                        remaining_bits = unit_bits - u64::from(width);
                        offset * 8
                    }
                }
            };
            offsets.push(bit_offset / 8);
            bit_offsets.push(Some(bit_offset));
        }
        size = align_up(size, alignment)?;
        let required = required.into_iter().chain(requested).max();
        let rounding = required.or((self.dialect.target().pointer_width == 64).then_some(1));
        if let Some(rounding) = rounding {
            alignment = alignment.max(rounding);
            size = align_up(size, alignment)?;
        }
        if size == 0 {
            size = if rounding.is_some_and(|rounding| rounding >= 4) {
                alignment
            } else {
                4
            };
        }
        let (bit_units, field_units) =
            bit_field_units(kind, fields, &bit_offsets, &unit_sizes, size, true);
        let underaligned = underaligned_fields(&naturals, &offsets, alignment);
        Ok((
            RecordLayout {
                size,
                align: alignment,
                required_align: required,
                offsets,
                bit_offsets,
                bit_units,
                field_units,
                underaligned,
                reverse_order: None,
            },
            field_alignments,
        ))
    }

    pub(super) fn member_alignment(&self, ty: &Type) -> Option<u64> {
        match self.unaliased(ty) {
            Type::Defined(id) => self.member_alignments.get(&id).copied(),
            #[expect(slate::sensitive_wildcard, reason = "only records have members")]
            _ => None,
        }
    }

    pub(super) fn required_alignment(&self, ty: &Type) -> Option<u64> {
        match ty {
            Type::Array { element, .. } => self.required_alignment(element),
            Type::Defined(id) => match &self.definitions[id.0 as usize].kind {
                TypeDefinitionKind::Alias(inner) => self.required_alignment(inner),
                TypeDefinitionKind::Record {
                    layout: Some(layout),
                    ..
                } => layout.required_align,
                _ => None,
            },
            #[expect(
                slate::sensitive_wildcard,
                reason = "a required alignment comes from a record's declspec(align); arrays and aliases only pass it through"
            )]
            _ => None,
        }
    }

    fn push<T>(&mut self, kind: TypeDefinitionKind, at: &Span<T>) -> TypeId {
        let id = TypeId(self.definitions.len() as u32);
        self.definitions.push(TypeDefinition {
            id,
            name: None,
            kind,
        });
        self.definition_spans.push(at.derive(()));
        id
    }

    pub(super) fn spanned_definitions(&self) -> impl Iterator<Item = Span<TypeDefinition>> {
        self.definitions
            .iter()
            .zip(&self.definition_spans)
            .map(|(definition, span)| span.derive(definition.clone()))
    }
}

#[derive(Debug, Clone, Copy)]
struct RecordRules {
    packed: bool,
    ms_struct: bool,
    max_field_alignment: Option<u64>,
}

#[derive(Debug, Default)]
struct MsUnit {
    bits: u64,
    unfilled: u64,
}

impl MsUnit {
    fn place(
        &mut self,
        kind: TagKind,
        end_bits: &mut u64,
        width: u64,
        unit_bits: u64,
        packed: bool,
        aligned: Option<u64>,
        max_field_alignment: Option<u64>,
    ) -> Result<(u64, u64), ResolveError> {
        let mut align = if packed && width != 0 && max_field_alignment.is_none() {
            1
        } else {
            unit_bits / 8
        };
        if self.bits != unit_bits || self.unfilled < width {
            if self.bits == 0 && width == 0 {
                align = 1;
            }
            *self = Self::default();
        }
        align = align.max(aligned.unwrap_or(1));
        if width != 0 {
            align = align.min(max_field_alignment.unwrap_or(u64::MAX));
        }
        if kind == TagKind::Union {
            *end_bits = (*end_bits).max(if width == 0 { 8 } else { unit_bits });
            return Ok((0, 1));
        }
        let mut position = *end_bits - self.unfilled;
        if width == 0 || width > self.unfilled {
            position = align_up(
                position,
                align
                    .checked_mul(8)
                    .ok_or(ResolveError::Rejected("field alignment overflow"))?,
            )?;
            self.unfilled = 0;
        }
        if width == 0 {
            *end_bits = position;
            *self = Self::default();
        } else {
            if self.unfilled == 0 {
                *end_bits = position
                    .checked_add(unit_bits)
                    .ok_or(ResolveError::Rejected("record size overflow"))?;
                self.unfilled = unit_bits;
            }
            self.unfilled -= width;
            self.bits = unit_bits;
        }
        Ok((position, align))
    }
}

fn is_complete(kind: &TypeDefinitionKind) -> bool {
    match kind {
        TypeDefinitionKind::Record { fields, .. } => fields.is_some(),
        TypeDefinitionKind::Enum { enumerators, .. } => enumerators.is_some(),
        TypeDefinitionKind::Alias(_) => true,
    }
}

fn same_tag_shape(a: &TypeDefinitionKind, b: &TypeDefinitionKind) -> bool {
    match (a, b) {
        (
            TypeDefinitionKind::Record {
                kind: a_kind,
                fields: Some(a),
                ..
            },
            TypeDefinitionKind::Record {
                kind: b_kind,
                fields: Some(b),
                ..
            },
        ) => {
            matches!(
                (a_kind, b_kind),
                (RecordKind::Struct, RecordKind::Struct) | (RecordKind::Union, RecordKind::Union)
            ) && a.len() == b.len()
                && a.iter().zip(b).all(|(a, b)| {
                    a.value.name == b.value.name
                        && a.value.access == b.value.access
                        && a.value.bit_width == b.value.bit_width
                })
        }
        (
            TypeDefinitionKind::Enum {
                underlying: a_underlying,
                enumerators: Some(a),
                ..
            },
            TypeDefinitionKind::Enum {
                underlying: b_underlying,
                enumerators: Some(b),
                ..
            },
        ) => {
            a_underlying == b_underlying
                && a.len() == b.len()
                && a.iter().all(|a| {
                    b.iter().any(|b| {
                        a.value.name == b.value.name
                            && matches!(
                                (&a.value.value.node.value, &b.value.value.node.value),
                                (ValueKind::Constant(a), ValueKind::Constant(b)) if a == b
                            )
                    })
                })
        }
        _ => false,
    }
}

fn transparent<'a>(attributes: impl IntoIterator<Item = &'a Span<Attribute>>) -> bool {
    attributes
        .into_iter()
        .any(|attribute| matches!(attribute.value, Attribute::TransparentUnion))
}

fn incomplete_tag(kind: TagKind) -> TypeDefinitionKind {
    match kind {
        TagKind::Struct | TagKind::Union => TypeDefinitionKind::Record {
            kind: if kind == TagKind::Struct {
                RecordKind::Struct
            } else {
                RecordKind::Union
            },
            fields: None,
            layout: None,
        },
        TagKind::Enum => TypeDefinitionKind::Enum {
            underlying: None,
            enumerators: None,
            layout: None,
        },
    }
}

fn checked_bit_width(field: &Field, storage: StorageLayout) -> Result<u64, ResolveError> {
    let unit_bits = storage
        .size_bytes
        .checked_mul(8)
        .ok_or(ResolveError::Rejected("bit-field unit overflow"))?;
    if let Some(width) = field.bit_width {
        if u64::from(width) > unit_bits {
            return Err(ResolveError::Rejected("bit-field wider than its type"));
        }
        if width == 0 && field.name.is_some() {
            return Err(ResolveError::Rejected("named zero-width bit-field"));
        }
    }
    Ok(unit_bits)
}

fn offset_alignment(align: u64, offset: u64) -> u64 {
    match offset {
        0 => align,
        offset => align.min(1 << offset.trailing_zeros()),
    }
}

fn underaligned_fields(naturals: &[Option<u64>], offsets: &[u64], align: u64) -> Vec<bool> {
    naturals
        .iter()
        .zip(offsets)
        .map(|(natural, offset)| {
            natural.is_some_and(|natural| natural > align || !offset.is_multiple_of(natural))
        })
        .collect()
}

fn bit_field_units(
    kind: TagKind,
    fields: &[crate::ast::Span<Field>],
    bit_offsets: &[Option<u64>],
    unit_sizes: &[u64],
    record_size: u64,
    discrete: bool,
) -> (Vec<BitFieldUnit>, Vec<Option<usize>>) {
    let mut bit_units: Vec<BitFieldUnit> = Vec::new();
    let mut field_units = Vec::new();
    let mut prior_end = None;
    for ((field, bit_offset), unit_size) in fields.iter().zip(bit_offsets).zip(unit_sizes) {
        let (Some(width), Some(position)) =
            (field.bit_width.filter(|width| *width != 0), bit_offset)
        else {
            field_units.push(None);
            prior_end = None;
            continue;
        };
        if discrete {
            if kind == TagKind::Union || prior_end.is_none_or(|tail| *position >= tail) {
                bit_units.push(BitFieldUnit {
                    offset: position / 8,
                    size: (*unit_size).min(record_size - position / 8),
                });
                prior_end = Some(position + unit_size * 8);
            }
            field_units.push(Some(bit_units.len() - 1));
            continue;
        }
        let end = position + u64::from(width);
        let unit = if kind == TagKind::Struct && prior_end == Some(*position) {
            let index = bit_units.len() - 1;
            bit_units[index].size = end.div_ceil(8) - bit_units[index].offset;
            index
        } else {
            let index = bit_units.len();
            bit_units.push(BitFieldUnit {
                offset: position / 8,
                size: end.div_ceil(8) - position / 8,
            });
            index
        };
        field_units.push(Some(unit));
        prior_end = Some(end);
    }
    (bit_units, field_units)
}

pub(super) fn align_up(value: u64, alignment: u64) -> Result<u64, ResolveError> {
    if alignment == 0 || !alignment.is_power_of_two() {
        return Err(ResolveError::Rejected("invalid alignment"));
    }
    value
        .checked_add(alignment - 1)
        .map(|sum| sum & !(alignment - 1))
        .ok_or(ResolveError::Rejected("record size overflow"))
}

pub(super) fn requested_alignment<'a>(
    resolver: &mut Elaborator<'_>,
    attributes: impl IntoIterator<Item = &'a Span<Attribute>>,
) -> Result<Option<u64>, ResolveError> {
    let mut requested: Option<u64> = None;
    for attribute in attributes {
        let value = match &attribute.value {
            Attribute::Aligned(expr) | Attribute::AlignAs(AlignAsOperand::Expr(expr)) => {
                u64::try_from(resolver.constant_integer(expr)?)
                    .map_err(|_| ResolveError::Rejected("invalid alignment"))?
            }
            Attribute::AlignAs(AlignAsOperand::Type { ty }) => {
                let resolved = resolver.resolve_type_name(ty)?;
                u64::from(
                    resolver
                        .storage(resolver.object_type(resolved, "void alignment type")?)?
                        .alignment_bytes,
                )
            }
            _ => continue,
        };
        if value != 0 {
            align_up(0, value)?;
            requested = Some(requested.unwrap_or(1).max(value));
        }
    }
    Ok(requested)
}

fn field_request(
    resolver: &mut Elaborator<'_>,
    declaration: &[Span<Attribute>],
    field: &[&Span<Attribute>],
) -> Result<(bool, Option<u64>), ResolveError> {
    let packed = declaration
        .iter()
        .chain(field.iter().copied())
        .any(|attribute| matches!(&attribute.value, Attribute::Packed));
    let first = requested_alignment(resolver, declaration)?;
    let second = requested_alignment(resolver, field.iter().copied())?;
    Ok((packed, first.into_iter().chain(second).max()))
}

/// Layout identity in MSVC's sense: the same storage shape, ignoring integer
/// signedness. C4142 ("benign redefinition") fires exactly here, C2371 otherwise.
pub(super) fn same_layout(a: &Type, b: &Type) -> bool {
    match (a, b) {
        (
            Type::Numeric(NumericType::Integer {
                width: a_width,
                bit_precise: a_bit_precise,
                ..
            }),
            Type::Numeric(NumericType::Integer {
                width: b_width,
                bit_precise: b_bit_precise,
                ..
            }),
        ) => a_width == b_width && a_bit_precise == b_bit_precise,
        (
            Type::Pointer {
                pointee: a,
                is_const: a_const,
                access: a_access,
                space: a_space,
            },
            Type::Pointer {
                pointee: b,
                is_const: b_const,
                access: b_access,
                space: b_space,
            },
        ) => a_const == b_const && a_access == b_access && a_space == b_space && same_layout(a, b),
        (
            Type::Array {
                element: a,
                length: a_length,
            },
            Type::Array {
                element: b,
                length: b_length,
            },
        ) => a_length == b_length && same_layout(a, b),
        #[expect(
            slate::sensitive_wildcard,
            reason = "signedness is ignored at the top and through pointers and arrays, the declarators cl.exe looks through; any other pair must be identical"
        )]
        _ => a == b,
    }
}

fn direct_name(declarator: &Declarator) -> Option<&str> {
    match declarator {
        Declarator::Name(name) => Some(name),
        Declarator::Grouped(inner) | Declarator::Attributed { inner, .. } => direct_name(inner),
        _ => None,
    }
}

fn has_function_declarator(declarator: &Declarator) -> bool {
    match declarator {
        Declarator::Name(_) | Declarator::Abstract => false,
        Declarator::Function { .. } => true,
        Declarator::Grouped(inner)
        | Declarator::Attributed { inner, .. }
        | Declarator::Pointer { inner, .. }
        | Declarator::BlockPointer { inner, .. }
        | Declarator::Array { inner, .. } => has_function_declarator(inner),
    }
}

fn tag_kind(kind: TagKind, id: TypeId) -> CTypeKind {
    match kind {
        TagKind::Enum => CTypeKind::Enum(id),
        TagKind::Struct | TagKind::Union => CTypeKind::Record {
            id,
            union: kind == TagKind::Union,
        },
    }
}

pub(super) fn is_folded(value: &Value) -> bool {
    match value.ty.integer_bits() {
        Some(_) => super::fold::integer(value).is_some(),
        None => matches!(value.node.value, ValueKind::Constant(_)),
    }
}

fn has_machine_mode(specifier: &TypeSpecifier) -> bool {
    match specifier {
        TypeSpecifier::Mode(_) => true,
        TypeSpecifier::Vector(vector) => has_machine_mode(&vector.element),
        _ => false,
    }
}

fn variable_member(
    tags: &[Span<TagDefinition>],
    tag: TagId,
) -> Option<(&DeclarationSpecifiers, &crate::ast::FieldDeclarator)> {
    last_field_declarator(tags.iter().find(|definition| definition.value.id == tag)?)
}

pub(super) fn last_field_declarator(
    definition: &TagDefinition,
) -> Option<(&DeclarationSpecifiers, &crate::ast::FieldDeclarator)> {
    let TagBody::Record(items) = &definition.body else {
        return None;
    };
    items.iter().rev().find_map(|item| match &item.value {
        FieldItemKind::Field(declaration) => declaration
            .declarators
            .last()
            .map(|last| (&declaration.specifiers, last)),
        _ => None,
    })
}

fn ordering(ordering: std::cmp::Ordering) -> BigInt {
    match ordering {
        std::cmp::Ordering::Less => BigInt::from(-1),
        std::cmp::Ordering::Equal => BigInt::from(0),
        std::cmp::Ordering::Greater => BigInt::from(1),
    }
}
