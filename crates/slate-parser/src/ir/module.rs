use super::{
    AbiSignature, Atomicity, BindingId, CTypeTable, Comments, CompareOp, FenceScope, Global,
    InlineAsm, Number, Parameters, Place, Type, TypeDefinition, Value, Variable,
};
use crate::ast::{
    CommentAttach, CommentGroup, MacroDefinition, MacroExpansion, MacroExpansionId,
    MacroInvocations, NodeId, SmeAttribute, Span,
};
pub use crate::ast::{OmpScheduleKind, OmpScheduleModifier};
use crate::const_expr::{
    CharLiteral, Encoding, FloatLiteral, FloatRadix, FloatSuffix, IntegerLiteral, IntegerSuffix,
    Radix,
};
use crate::target_info::TargetInfo;
use foldhash::{HashMap, HashMapExt};

pub type Metadata = HashMap<NodeId, Vec<(String, String)>>;

#[derive(Debug, Clone)]
pub struct Module {
    pub target: TargetInfo,
    pub types: Vec<Span<TypeDefinition>>,
    pub asm: Vec<Span<InlineAsm>>,
    pub linker_options: Vec<String>,
    pub globals: Vec<Span<Global>>,
    pub functions: Vec<Span<Function>>,
    pub metadata: Metadata,
    pub comments: Comments,
    pub c_types: CTypeTable,
    pub macros: MacroInvocations,
    pub macro_rejections: HashMap<MacroExpansionId, &'static str>,
    pub macro_hidden_arguments: HashMap<MacroExpansionId, Vec<BindingId>>,
    pub macro_written_casts: HashMap<NodeId, WrittenCast>,
    pub literal_spellings: LiteralSpellings,
    pub macro_values: MacroValues,
    pub macro_hoisted_runs: HashMap<NodeId, HoistedRun>,
    pub zero_init_padding_bits: crate::compiler_options::ZeroInitPaddingBits,
    pub alloca: AllocaLayout,
    pub hosted: bool,
    pub nostdinc: bool,
    pub null_pointer_is_valid: bool,
    pub machine: MachineCodegen,
    pub next_binding: u32,
}

pub type MacroValues = HashMap<NodeId, Vec<MacroWrap>>;

pub type LiteralSpellings = HashMap<NodeId, LiteralSpelling>;

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct LiteralSpelling {
    pub kind: LiteralKind,
    pub text: String,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum LiteralKind {
    Integer {
        radix: Radix,
        suffix: IntegerSuffix,
    },
    Character(Encoding),
    Float {
        radix: FloatRadix,
        suffix: FloatSuffix,
    },
    Enumerator {
        ty: super::TypeId,
        index: u32,
    },
}

impl LiteralSpelling {
    pub fn enumerator(ty: super::TypeId, index: u32, name: &str) -> Self {
        Self {
            kind: LiteralKind::Enumerator { ty, index },
            text: name.to_owned(),
        }
    }

    pub fn integer(literal: &IntegerLiteral) -> Option<Self> {
        let plain =
            literal.radix == Radix::Decimal && literal.value.to_string() == literal.spelling;
        (!plain).then(|| Self {
            kind: LiteralKind::Integer {
                radix: literal.radix,
                suffix: literal.suffix,
            },
            text: literal.spelling.clone(),
        })
    }

    pub fn integer_digit_count(&self) -> usize {
        let digits = crate::lexer::Lexer::integer_digits(&self.text).replace('\'', "");
        crate::lexer::Lexer::integer_radix(&digits).1.len()
    }

    pub fn character(literal: &CharLiteral) -> Self {
        let prefix = match literal.encoding {
            Encoding::Plain => "",
            Encoding::Utf8 => "u8",
            Encoding::Utf16 => "u",
            Encoding::Utf32 => "U",
            Encoding::Wide => "L",
        };
        Self {
            kind: LiteralKind::Character(literal.encoding),
            text: format!("{prefix}'{}'", literal.spelling),
        }
    }

    pub fn float(literal: &FloatLiteral) -> Self {
        Self {
            kind: LiteralKind::Float {
                radix: literal.radix,
                suffix: literal.suffix,
            },
            text: literal.spelling.clone(),
        }
    }
}

#[derive(Debug, Clone)]
pub struct HoistedRun {
    pub statements: Vec<NodeId>,
    pub value: NodeId,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub enum MacroWrap {
    Value(MacroExpansionId),
    Argument {
        expansion: MacroExpansionId,
        argument: usize,
    },
}

impl MacroWrap {
    pub fn expansion(self) -> MacroExpansionId {
        match self {
            Self::Value(expansion) | Self::Argument { expansion, .. } => expansion,
        }
    }
}

#[derive(Debug, Clone, Copy)]
pub struct MacroProvenance<'a> {
    pub wraps: &'a [MacroWrap],
    pub written_cast: Option<&'a WrittenCast>,
    macros: &'a MacroInvocations,
    hidden_arguments: &'a HashMap<MacroExpansionId, Vec<BindingId>>,
}

impl<'a> MacroProvenance<'a> {
    pub fn is_empty(&self) -> bool {
        self.wraps.is_empty() && self.written_cast.is_none()
    }

    pub fn expansions(
        &self,
    ) -> impl Iterator<Item = (MacroWrap, &'a MacroExpansion, &'a MacroDefinition)> + 'a {
        let macros = self.macros;
        self.wraps.iter().map(move |wrap| {
            (
                *wrap,
                macros.expansion(wrap.expansion()),
                macros.definition(wrap.expansion()),
            )
        })
    }

    pub fn hidden_argument(&self, wrap: MacroWrap) -> Option<BindingId> {
        let MacroWrap::Argument {
            expansion,
            argument,
        } = wrap
        else {
            return None;
        };
        let parameters = self
            .macros
            .definition(expansion)
            .parameters
            .as_ref()
            .map_or(0, Vec::len);
        self.hidden_arguments
            .get(&expansion)?
            .get(argument.checked_sub(parameters)?)
            .copied()
    }
}

impl Module {
    pub fn macro_provenance(&self, id: NodeId) -> MacroProvenance<'_> {
        MacroProvenance {
            wraps: self.macro_values.get(&id).map_or(&[], Vec::as_slice),
            written_cast: self.macro_written_casts.get(&id),
            macros: &self.macros,
            hidden_arguments: &self.macro_hidden_arguments,
        }
    }
}

#[derive(Debug, Clone)]
pub struct WrittenCast {
    pub expansion: MacroExpansionId,
    pub ty: Type,
    pub operand: NodeId,
}

#[derive(Debug, Clone, Copy, Default, PartialEq, Eq, Hash)]
pub struct MachineCodegen {
    pub code_model: Option<crate::compiler_options::CodeModel>,
    pub pic: Option<crate::compiler_options::Pic>,
    pub red_zone: Option<bool>,
    pub omit_frame_pointer: Option<bool>,
    pub cf_protection: Option<u8>,
    pub indirect_branch_cs_prefix: bool,
    pub retpoline: bool,
    pub function_return_thunk_extern: bool,
    pub stack_protector: Option<crate::compiler_options::StackProtector>,
    pub stack_protector_guard: bool,
    pub sanitize: Option<crate::sanitizers::Instrumentation>,
    pub reg_struct_return: bool,
    pub regparm: u8,
}

impl MachineCodegen {
    pub fn from_options(
        codegen: &crate::compiler_options::CodegenOptions,
        target: &crate::target_info::TargetInfo,
    ) -> Self {
        Self {
            reg_struct_return: target.profile.convention == super::AbiConvention::X86Cdecl
                && target.abi.struct_return == Some(crate::target_info::StructReturn::Registers),
            regparm: target.abi.default_regparm,
            code_model: codegen.code_model,
            pic: codegen.pic,
            red_zone: codegen.red_zone,
            omit_frame_pointer: codegen.omit_frame_pointer,
            cf_protection: codegen.cf_protection,
            indirect_branch_cs_prefix: codegen.indirect_branch_cs_prefix,
            retpoline: codegen.retpoline,
            function_return_thunk_extern: codegen.function_return_thunk_extern,
            stack_protector: codegen.stack_protector,
            stack_protector_guard: codegen.stack_protector_guard,
            sanitize: codegen.sanitizers.instrumentation(),
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct AllocaLayout {
    pub padding: u64,
    pub alignment: u64,
}

impl AllocaLayout {
    pub fn for_dialect(dialect: &crate::dialect::Dialect) -> Self {
        use crate::compiler_args::CompilerFlavor;
        use crate::target_info::TargetFamily;
        let target = dialect.target();
        let gcc = dialect.flavor() == CompilerFlavor::Gcc;
        let alignment = match target.family {
            TargetFamily::Arm32 => 8,
            TargetFamily::X86 | TargetFamily::X86_64 if gcc => target.isa.vector_register_bytes(),
            _ => 16,
        };
        let padding = match target.family {
            TargetFamily::X86_64 if gcc => 8,
            TargetFamily::X86 if gcc => 12,
            _ => 0,
        };
        Self { padding, alignment }
    }
}

#[derive(Debug, Clone)]
pub struct Comment {
    pub text: Vec<String>,
    pub attach: CommentAttach,
    pub doc: bool,
}

impl From<&CommentGroup> for Comment {
    fn from(group: &CommentGroup) -> Self {
        Self {
            text: group.comment.text.clone(),
            attach: group.attach,
            doc: group.doc,
        }
    }
}

const _: fn() = || {
    fn assert_send_sync<T: Send + Sync>() {}
    assert_send_sync::<Module>();
};

#[derive(Debug, Clone, Copy)]
pub enum Linkage {
    Internal,
    External,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Visibility {
    Default,
    Hidden,
    Protected,
    Internal,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum TlsModel {
    GlobalDynamic,
    LocalDynamic,
    InitialExec,
    LocalExec,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum DllStorage {
    Import,
    Export,
}

#[derive(Debug, Clone, Default, PartialEq, Eq)]
pub struct SymbolAttributes {
    pub asm_name: Option<String>,
    pub visibility: Option<Visibility>,
    pub weak: bool,
    pub alias: Option<String>,
    pub weakref: Option<String>,
    pub ifunc: Option<String>,
    pub section: Option<String>,
    pub used: bool,
    pub retain: bool,
    pub tls_model: Option<TlsModel>,
    pub dll_storage: Option<DllStorage>,
    pub selectany: bool,
    pub fallback: Option<String>,
    pub include: bool,
}

impl SymbolAttributes {
    pub fn merge(&mut self, later: Self) {
        self.asm_name = self.asm_name.take().or(later.asm_name);
        self.visibility = self.visibility.or(later.visibility);
        self.weak |= later.weak;
        self.alias = self.alias.take().or(later.alias);
        self.weakref = self.weakref.take().or(later.weakref);
        self.ifunc = self.ifunc.take().or(later.ifunc);
        self.section = self.section.take().or(later.section);
        self.used |= later.used;
        self.retain |= later.retain;
        self.tls_model = self.tls_model.or(later.tls_model);
        self.dll_storage = match (self.dll_storage, later.dll_storage) {
            (Some(DllStorage::Export), _) | (_, Some(DllStorage::Export)) => {
                Some(DllStorage::Export)
            }
            (earlier, later) => earlier.or(later),
        };
        self.selectany |= later.selectany;
        self.fallback = self.fallback.take().or(later.fallback);
        self.include |= later.include;
    }
}

#[derive(Debug, Clone)]
pub struct Function {
    pub id: BindingId,
    pub name: String,
    pub parameters: Parameters,
    pub return_type: Option<Type>,
    pub abi: Option<AbiSignature>,
    pub linkage: Linkage,
    pub symbol: SymbolAttributes,
    pub semantics: FunctionSemantics,
    pub body: Option<Vec<Span<Statement>>>,
    pub fallthrough: Option<Fallthrough>,
}

#[derive(Debug, Clone, Default)]
pub struct FunctionSemantics {
    pub inlining: Option<Inlining>,
    pub inline_only: bool,
    pub discardable: bool,
    pub weak_odr: bool,
    pub noreturn: bool,
    pub cold: bool,
    pub naked: bool,
    pub interrupt: bool,
    pub constructor: Option<u32>,
    pub destructor: Option<u32>,
    pub overloadable: bool,
    pub memory: Option<MemoryEffects>,
    pub deallocators: Vec<Deallocator>,
    pub target: Vec<TargetFeature>,
    pub sme: Vec<SmeAttribute>,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum TargetFeature {
    Enable(String),
    Disable(String),
    Arch(String),
    Tune(String),
    BranchProtection(String),
}

/// `malloc(function, argument)`: `argument` is the 0-based parameter taking the pointer.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Deallocator {
    pub function: BindingId,
    pub argument: u32,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord)]
pub enum MemoryEffects {
    None,
    Read,
}

#[derive(Debug, Clone, Copy)]
pub enum Inlining {
    Hint,
    Always,
    Never,
}

#[derive(Debug, Clone)]
pub enum Fallthrough {
    Return(Box<Value>),
    Undefined,
    ReturnZero,
    ReturnVoid,
    UndefinedIfUsed,
}

#[derive(Debug, Clone)]
pub struct Evaluation {
    pub statements: Vec<Span<Statement>>,
    pub value: Value,
}

impl From<Value> for Evaluation {
    fn from(value: Value) -> Self {
        Self {
            statements: Vec::new(),
            value,
        }
    }
}

#[derive(Debug, Clone)]
pub enum Statement {
    Comment(Comment),
    Temporary {
        id: BindingId,
        ty: Type,
        initializer: Option<Value>,
        unsequenced: bool,
    },
    Let(Variable),
    Write {
        place: Place,
        value: Value,
        ordering: Option<Atomicity>,
        unsequenced: bool,
    },
    Fence {
        ordering: Atomicity,
        scope: FenceScope,
    },
    Assert {
        condition: Option<Value>,
        message: Option<String>,
        debug_only: bool,
    },
    Expression(Value),
    Return(Option<Value>),
    Block(Vec<Span<Statement>>),
    LabeledBlock {
        id: BindingId,
        body: Vec<Span<Statement>>,
    },
    Null,
    If {
        init: Vec<Span<Statement>>,
        condition: Value,
        then_body: Vec<Span<Statement>>,
        else_body: Option<Vec<Span<Statement>>>,
        folded: Option<bool>,
    },
    While {
        id: BindingId,
        condition: Evaluation,
        body: Vec<Span<Statement>>,
    },
    DoWhile {
        id: BindingId,
        body: Vec<Span<Statement>>,
        condition: Evaluation,
    },
    For {
        id: BindingId,
        init: Vec<Span<Statement>>,
        condition: Option<Evaluation>,
        increment: Option<Evaluation>,
        body: Vec<Span<Statement>>,
    },
    Switch {
        id: BindingId,
        init: Vec<Span<Statement>>,
        discriminant: Value,
        body: Vec<Span<Statement>>,
        folded: Option<Number>,
    },
    Case {
        switch: BindingId,
        start: Value,
        end: Option<Value>,
        body: Vec<Span<Statement>>,
    },
    Default {
        switch: BindingId,
        body: Vec<Span<Statement>>,
    },
    Break(BindingId),
    Continue(BindingId),
    Goto(BindingId),
    ComputedGoto(Value),
    Asm(Box<InlineAsm>),
    Label {
        id: BindingId,
        name: String,
        body: Vec<Span<Statement>>,
    },
    SehTry {
        id: BindingId,
        body: Vec<Span<Statement>>,
        handler: SehHandler,
    },
    SehLeave(BindingId),
    Defer(Vec<Span<Statement>>),
    OmpParallel(Box<OmpParallel>),
    OmpFor(Box<OmpFor>),
    MacroExpansion {
        expansion: MacroExpansionId,
        body: Vec<Span<Statement>>,
    },
    NestedFunction(Box<NestedFunction>),
}

#[derive(Debug, Clone)]
pub struct NestedFunction {
    pub function: Function,
    pub captures: Vec<NestedCapture>,
}

#[derive(Debug, Clone)]
pub struct NestedCapture {
    pub id: BindingId,
    pub ty: Type,
}

#[derive(Debug, Clone)]
pub struct OmpParallel {
    pub num_threads: Option<Value>,
    pub condition: Option<Value>,
    pub shared: Vec<OmpShared>,
    pub private: Vec<OmpPrivate>,
    pub body: Vec<Span<Statement>>,
}

#[derive(Debug, Clone)]
pub struct OmpShared {
    pub binding: BindingId,
    pub ty: Type,
}

#[derive(Debug, Clone)]
pub struct OmpPrivate {
    pub original: BindingId,
    pub copy: Variable,
    pub firstprivate: bool,
}

#[derive(Debug, Clone)]
pub struct OmpFor {
    pub id: BindingId,
    pub schedule: Option<OmpSchedule>,
    pub nowait: bool,
    pub private: Vec<OmpPrivate>,
    pub loops: Vec<OmpLoop>,
    pub body: Vec<Span<Statement>>,
}

#[derive(Debug, Clone)]
pub struct OmpSchedule {
    pub kind: OmpScheduleKind,
    pub modifier: Option<OmpScheduleModifier>,
    pub chunk: Option<Value>,
}

#[derive(Debug, Clone)]
pub struct OmpLoop {
    pub variable: Variable,
    pub lower: Value,
    pub compare: CompareOp,
    pub upper: Value,
    pub step: Value,
    pub decrement: bool,
}

#[derive(Debug, Clone)]
pub enum SehHandler {
    Except {
        filter: Evaluation,
        body: Vec<Span<Statement>>,
    },
    Finally(Vec<Span<Statement>>),
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum SehIntrinsic {
    ExceptionCode,
    ExceptionInfo,
    AbnormalTermination,
}

impl std::fmt::Display for SehIntrinsic {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        f.write_str(match self {
            Self::ExceptionCode => "seh_exception_code",
            Self::ExceptionInfo => "seh_exception_info",
            Self::AbnormalTermination => "seh_abnormal_termination",
        })
    }
}

impl Module {
    pub fn new(target: TargetInfo) -> Self {
        Self {
            target,
            types: Vec::new(),
            asm: Vec::new(),
            linker_options: Vec::new(),
            globals: Vec::new(),
            functions: Vec::new(),
            metadata: Metadata::new(),
            comments: Comments::default(),
            c_types: CTypeTable::default(),
            macros: MacroInvocations::default(),
            macro_rejections: HashMap::new(),
            macro_hidden_arguments: HashMap::new(),
            macro_written_casts: HashMap::new(),
            literal_spellings: LiteralSpellings::new(),
            macro_values: MacroValues::new(),
            macro_hoisted_runs: HashMap::new(),
            zero_init_padding_bits: crate::compiler_options::ZeroInitPaddingBits::Standard,
            alloca: AllocaLayout {
                padding: 0,
                alignment: 16,
            },
            hosted: true,
            nostdinc: false,
            null_pointer_is_valid: false,
            machine: MachineCodegen::default(),
            next_binding: 0,
        }
    }

    pub fn fresh_binding(&mut self) -> BindingId {
        let id = BindingId(self.next_binding);
        self.next_binding += 1;
        id
    }

    pub fn annotate<T>(
        &mut self,
        node: &Span<T>,
        entries: impl IntoIterator<Item = (String, String)>,
    ) {
        self.metadata.entry(node.id).or_default().extend(entries);
    }
}
