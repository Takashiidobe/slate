use crate::const_expr::{
    AssignOp, BinaryOp, CharLiteral, FloatLiteral, IntegerLiteral, PostfixOp, StringLiteral,
    UnaryOp,
};
use custom_debug::Debug as CustomDebug;
use std::cell::Cell;
use std::sync::Arc;
use std::sync::atomic::{AtomicU32, Ordering};

pub(crate) fn is_false(value: &bool) -> bool {
    !*value
}

fn encoding_prefix(encoding: crate::const_expr::Encoding, string: bool) -> &'static str {
    use crate::const_expr::Encoding;
    match (encoding, string) {
        (Encoding::Plain, _) => "",
        (Encoding::Utf8, _) => "u8",
        (Encoding::Utf16, _) => "u",
        (Encoding::Utf32, _) => "U",
        (Encoding::Wide, _) => "L",
    }
}

pub type Expr = Box<Span<ExprKind>>;
pub type Stmt = Span<StmtKind>;
pub type FieldItem = Span<FieldItemKind>;
pub type EnumItem = Span<EnumItemKind>;
pub type Decl = Span<DeclKind>;

#[derive(Debug, Clone, PartialEq)]
pub struct Pragma {
    pub kind: PragmaKind,
}

#[derive(CustomDebug, Clone, PartialEq)]
pub enum PragmaKind {
    Pack {
        action: PragmaStackAction,
        #[debug(skip_if = Option::is_none)]
        label: Option<String>,
        alignment: Option<Expr>,
    },
    Weak {
        name: String,
        alias: Option<String>,
    },
    Visibility {
        action: PragmaStackAction,
        visibility: Option<String>,
    },
    Stdc {
        option: StdcPragmaOption,
        value: StdcPragmaValue,
    },
    FloatControl(FloatControl),
    MsStruct {
        action: MsStructAction,
    },
    Opaque(String),
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum PragmaStackAction {
    Push,
    Pop,
    Show,
    Set,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum MsStructAction {
    On,
    Off,
    Reset,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum StdcPragmaOption {
    FenvAccess,
    FpContract,
    CxLimitedRange,
    FloatConstDecimal64,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum StdcPragmaValue {
    On,
    Off,
    Default,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum FloatControlOption {
    Precise,
    Except,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum FloatControl {
    Set {
        option: FloatControlOption,
        enabled: bool,
        push: bool,
    },
    Push,
    Pop,
    Malformed,
}

#[derive(CustomDebug, Clone, PartialEq)]
pub enum ExprKind {
    Identifier(String),
    IntegerLiteral(IntegerLiteral),
    FloatLiteral(FloatLiteral),
    CharLiteral(CharLiteral),
    StringLiteral(StringLiteral),
    Paren(Expr),
    Unary {
        op: UnaryOp,
        operand: Expr,
    },
    Postfix {
        op: PostfixOp,
        operand: Expr,
    },
    Binary {
        op: BinaryOp,
        left: Expr,
        right: Expr,
    },
    Assign {
        op: AssignOp,
        target: Expr,
        value: Expr,
    },
    Conditional {
        condition: Expr,
        #[debug(skip_if = Option::is_none)]
        then_value: Option<Expr>,
        else_value: Expr,
    },
    Comma {
        left: Expr,
        right: Expr,
    },
    Call {
        callee: Expr,
        arguments: Vec<Expr>,
    },
    Member {
        base: Expr,
        field: Span<String>,
        #[debug(skip_if = is_false)]
        arrow: bool,
    },
    Index {
        base: Expr,
        index: Expr,
    },
    Cast {
        ty: Box<TypeName>,
        value: Expr,
    },
    CompoundLiteral {
        ty: Box<TypeName>,
        initializer: Vec<InitializerItem>,
    },
    SizeOfExpr(Expr),
    SizeOfType {
        ty: Box<TypeName>,
    },
    AlignOf {
        ty: Box<TypeName>,
        preferred: bool,
    },
    AlignOfExpr(Expr, bool),
    CountOfType {
        ty: Box<TypeName>,
    },
    CountOfExpr(Expr),
    MaxOf {
        ty: Box<TypeName>,
    },
    MinOf {
        ty: Box<TypeName>,
    },
    OffsetOf {
        ty: Box<TypeName>,
        member: Expr,
    },
    Generic {
        controlling: GenericControl,
        associations: Vec<GenericAssociation>,
    },
    VaArg {
        list: Expr,
        ty: Box<TypeName>,
    },
    TypesCompatible {
        left_ty: Box<TypeName>,
        right_ty: Box<TypeName>,
    },
    BitCast {
        ty: Box<TypeName>,
        value: Expr,
    },
    ConvertVector {
        ty: Box<TypeName>,
        value: Expr,
    },
    LabelAddress(Span<String>),
    StatementExpression(Vec<Stmt>),
    Block(Box<BlockLiteral>),
    BoolLiteral(bool),
    NullPtrLiteral,
    StaticAssert(Box<StaticAssert>),
}

#[derive(Debug, Clone, PartialEq)]
pub enum GenericControl {
    Expr(Expr),
    Type { ty: Box<TypeName> },
}

#[derive(Debug, Clone, PartialEq)]
pub enum GenericAssociation {
    Type { ty: Box<TypeName>, value: Expr },
    Default(Expr),
}

impl std::fmt::Display for ExprKind {
    fn fmt(&self, formatter: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        match self {
            Self::Identifier(value) => formatter.write_str(value),
            Self::IntegerLiteral(value) => formatter.write_str(&value.spelling),
            Self::FloatLiteral(value) => formatter.write_str(&value.spelling),
            Self::CharLiteral(value) => write!(
                formatter,
                "{}'{}'",
                encoding_prefix(value.encoding, false),
                value.spelling
            ),
            Self::StringLiteral(value) => {
                write!(formatter, "{}\"", encoding_prefix(value.encoding, true))?;
                for piece in &value.pieces {
                    formatter.write_str(&piece.value)?;
                }
                formatter.write_str("\"")
            }
            Self::Paren(value) => write!(formatter, "({value})"),
            Self::Unary { op, operand } => write!(formatter, "{}{operand}", <&str>::from(*op)),
            Self::Postfix { op, operand } => write!(formatter, "{operand}{}", <&str>::from(*op)),
            Self::Binary { op, left, right } => {
                write!(formatter, "{left} {} {right}", <&str>::from(*op))
            }
            Self::Assign { op, target, value } => {
                write!(formatter, "{target} {} {value}", <&str>::from(*op))
            }
            Self::Conditional {
                condition,
                then_value: Some(then_value),
                else_value,
            } => write!(formatter, "{condition} ? {then_value} : {else_value}"),
            Self::Conditional {
                condition,
                then_value: None,
                else_value,
            } => write!(formatter, "{condition} ?: {else_value}"),
            Self::Comma { left, right } => write!(formatter, "{left}, {right}"),
            Self::Call { callee, arguments } => {
                write!(formatter, "{callee}(")?;
                for (index, argument) in arguments.iter().enumerate() {
                    if index > 0 {
                        write!(formatter, ", ")?;
                    }
                    write!(formatter, "{argument}")?;
                }
                write!(formatter, ")")
            }
            Self::Member { base, field, arrow } => {
                let access = if *arrow { "->" } else { "." };
                write!(formatter, "{base}{access}{field}")
            }
            Self::Index { base, index } => write!(formatter, "{base}[{index}]"),
            Self::Cast { value, .. } => write!(formatter, "(cast){value}"),
            Self::CompoundLiteral { .. } => write!(formatter, "(compound literal)"),
            Self::SizeOfExpr(value) => write!(formatter, "sizeof {value}"),
            Self::SizeOfType { .. } => write!(formatter, "sizeof(...)"),
            Self::AlignOf { .. } => write!(formatter, "_Alignof(...)"),
            Self::AlignOfExpr(value, _) => write!(formatter, "_Alignof {value}"),
            Self::CountOfType { .. } => write!(formatter, "_Countof(...)"),
            Self::CountOfExpr(value) => write!(formatter, "_Countof {value}"),
            Self::MaxOf { .. } => write!(formatter, "_Maxof(...)"),
            Self::MinOf { .. } => write!(formatter, "_Minof(...)"),
            Self::OffsetOf { member, .. } => write!(formatter, "__builtin_offsetof(..., {member})"),
            Self::Generic { .. } => formatter.write_str("_Generic(...)"),
            Self::VaArg { list, .. } => write!(formatter, "__builtin_va_arg({list}, ...)"),
            Self::TypesCompatible { .. } => {
                formatter.write_str("__builtin_types_compatible_p(...)")
            }
            Self::BitCast { value, .. } => write!(formatter, "__builtin_bit_cast(..., {value})"),
            Self::ConvertVector { value, .. } => {
                write!(formatter, "__builtin_convertvector({value}, ...)")
            }
            Self::LabelAddress(label) => write!(formatter, "&&{label}"),
            Self::StatementExpression(_) => formatter.write_str("({ ... })"),
            Self::Block(_) => formatter.write_str("^{ ... }"),
            Self::BoolLiteral(true) => formatter.write_str("true"),
            Self::BoolLiteral(false) => formatter.write_str("false"),
            Self::NullPtrLiteral => formatter.write_str("nullptr"),
            Self::StaticAssert(assertion) => {
                write!(formatter, "_Static_assert({})", assertion.condition)
            }
        }
    }
}

#[derive(Debug, Clone, PartialEq)]
pub enum Designator {
    Array(Expr),
    ArrayRange { start: Expr, end: Expr },
    Field(Span<String>),
}

#[derive(Debug, Clone, PartialEq)]
pub struct InitializerItem {
    pub designators: Vec<Designator>,
    pub value: Initializer,
}

#[derive(Debug, Clone, PartialEq)]
pub enum Initializer {
    Expr(Expr),
    List(Vec<InitializerItem>),
}

#[derive(Debug, Clone, PartialEq)]
pub enum StmtKind {
    Comment(CommentGroup),
    Null,
    Return(Expr),
    ReturnVoid,
    Expr(Expr),
    Decl(Declaration),
    StaticAssert(StaticAssert),
    Attribute(Vec<Span<Attribute>>),
    Attributed {
        attributes: Vec<Span<Attribute>>,
        body: Box<Stmt>,
    },
    Block(Vec<Stmt>),
    If {
        condition: Expr,
        then_branch: Box<Stmt>,
        else_branch: Option<Box<Stmt>>,
    },
    IfDeclaration {
        declaration: Box<Span<Declaration>>,
        condition: Option<Expr>,
        then_branch: Box<Stmt>,
        else_branch: Option<Box<Stmt>>,
    },
    SwitchDeclaration {
        declaration: Box<Span<Declaration>>,
        discriminant: Option<Expr>,
        body: Box<Stmt>,
    },
    While {
        condition: Expr,
        body: Box<Stmt>,
    },
    DoWhile {
        body: Box<Stmt>,
        condition: Expr,
    },
    For {
        init: Option<Box<Stmt>>,
        condition: Option<Expr>,
        increment: Option<Expr>,
        body: Box<Stmt>,
    },
    Switch {
        discriminant: Expr,
        body: Box<Stmt>,
    },
    Labeled {
        label: Span<String>,
        body: Box<Stmt>,
    },
    SwitchLabel {
        label: SwitchLabel,
        body: Box<Stmt>,
    },
    LocalLabelDecl(Vec<Span<String>>),
    Asm(GnuAsm),
    MsAsm(MsAsm),
    Goto(Span<String>),
    ComputedGoto(Expr),
    NestedFunction(Box<FunctionDefinition>),
    Pragma(Pragma),
    Break,
    Continue,
    NamedBreak(Span<String>),
    NamedContinue(Span<String>),
    SehTry {
        body: Box<Stmt>,
        handler: SehHandler,
    },
    SehLeave,
    Defer(Box<Stmt>),
    Omp {
        directive: Span<OmpDirective>,
        body: Box<Stmt>,
    },
}

#[derive(Debug, Clone, PartialEq)]
pub struct OmpDirective {
    pub kind: OmpDirectiveKind,
    pub clauses: Vec<Span<OmpClause>>,
    pub associated_loops: usize,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum OmpDirectiveKind {
    Parallel,
    For,
    ParallelFor,
}

#[derive(Debug, Clone, PartialEq)]
pub enum OmpClause {
    DataSharing {
        sharing: OmpDataSharing,
        variables: Vec<Expr>,
    },
    Default(OmpDefault),
    NumThreads(Expr),
    If(Expr),
    Schedule(OmpSchedule),
    Collapse(Expr),
    Nowait,
}

#[derive(Debug, Clone, PartialEq)]
pub struct OmpSchedule {
    pub kind: OmpScheduleKind,
    pub modifier: Option<OmpScheduleModifier>,
    pub chunk: Option<Expr>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum OmpScheduleKind {
    Static,
    Dynamic,
    Guided,
    Auto,
    Runtime,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum OmpScheduleModifier {
    Monotonic,
    Nonmonotonic,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum OmpDataSharing {
    Private,
    Firstprivate,
    Shared,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum OmpDefault {
    Shared,
    None,
    Private,
    Firstprivate,
}

impl OmpDirectiveKind {
    pub fn spelling(self) -> &'static str {
        match self {
            Self::Parallel => "parallel",
            Self::For => "for",
            Self::ParallelFor => "parallel for",
        }
    }

    pub fn is_parallel(self) -> bool {
        matches!(self, Self::Parallel | Self::ParallelFor)
    }

    pub fn is_loop(self) -> bool {
        matches!(self, Self::For | Self::ParallelFor)
    }
}

impl OmpScheduleKind {
    pub fn spelling(self) -> &'static str {
        match self {
            Self::Static => "static",
            Self::Dynamic => "dynamic",
            Self::Guided => "guided",
            Self::Auto => "auto",
            Self::Runtime => "runtime",
        }
    }
}

impl OmpScheduleModifier {
    pub fn spelling(self) -> &'static str {
        match self {
            Self::Monotonic => "monotonic",
            Self::Nonmonotonic => "nonmonotonic",
        }
    }
}

pub fn omp_loop_nest(body: &Stmt, depth: usize) -> Vec<&Stmt> {
    let mut nest = Vec::new();
    let mut current = body;
    while nest.len() < depth {
        match &current.value {
            StmtKind::For { body, .. } => {
                nest.push(current);
                current = body;
            }
            StmtKind::Block(statements) => {
                let mut statements = statements
                    .iter()
                    .filter(|statement| !matches!(statement.value, StmtKind::Comment(_)));
                match (statements.next(), statements.next()) {
                    (Some(only), None) if !nest.is_empty() => current = only,
                    _ => break,
                }
            }
            _ => break,
        }
    }
    nest
}

impl OmpDataSharing {
    pub fn spelling(self) -> &'static str {
        match self {
            Self::Private => "private",
            Self::Firstprivate => "firstprivate",
            Self::Shared => "shared",
        }
    }
}

#[derive(Debug, Clone, PartialEq)]
pub enum SehHandler {
    Except { filter: Expr, body: Box<Stmt> },
    Finally(Box<Stmt>),
}

#[derive(Debug, Clone, PartialEq)]
pub enum SwitchLabel {
    Case(Expr),
    CaseRange { start: Expr, end: Expr },
    Default,
}

#[derive(Default, Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub struct FileId(pub u32);

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub struct Loc {
    pub file: FileId,
    pub offset: usize,
    pub length: usize,
}

impl Loc {
    pub fn new(file: FileId, offset: usize, length: usize) -> Self {
        Self {
            file,
            offset,
            length,
        }
    }

    pub fn end(self) -> usize {
        self.offset.saturating_add(self.length)
    }

    pub fn contains(self, other: Self) -> bool {
        self.file == other.file && self.offset <= other.offset && other.end() <= self.end()
    }

    pub fn through(self, end: Self) -> Self {
        if self.file != end.file {
            return self;
        }
        let end_offset = end.offset.saturating_add(end.length);
        Self::new(
            self.file,
            self.offset.min(end.offset),
            end_offset.saturating_sub(self.offset.min(end.offset)),
        )
    }
}

#[derive(Default, Debug, Clone, Copy, PartialEq, Eq, Hash, PartialOrd, Ord)]
pub struct NodeId(pub u32);

static NEXT_NODE_ID: AtomicU32 = AtomicU32::new(0);

impl NodeId {
    pub fn next() -> Self {
        Self(NEXT_NODE_ID.fetch_add(1, Ordering::Relaxed))
    }
}

thread_local! {
    static SHOW_NODE_IDS: Cell<bool> = const { Cell::new(false) };
}

pub fn set_show_node_ids(show: bool) {
    SHOW_NODE_IDS.with(|cell| cell.set(show));
}

#[derive(Clone, PartialEq, Eq)]
pub struct Span<T> {
    pub id: NodeId,
    pub value: T,
    pub spelling: Loc,
    pub expansion: Loc,
    pub provenance: Provenance,
    pub macro_origin: Option<Arc<MacroOrigin>>,
    pub macro_nesting: Option<Arc<MacroNesting>>,
    pub leading_space: bool,
    pub digraph: bool,
}

impl<T: std::hash::Hash> std::hash::Hash for Span<T> {
    fn hash<H: std::hash::Hasher>(&self, state: &mut H) {
        self.value.hash(state);
        self.spelling.hash(state);
        self.expansion.hash(state);
        self.provenance.hash(state);
        self.macro_origin.hash(state);
        self.macro_nesting.hash(state);
        self.leading_space.hash(state);
        self.digraph.hash(state);
    }
}

impl<T: std::fmt::Debug> std::fmt::Debug for Span<T> {
    fn fmt(&self, formatter: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        if SHOW_NODE_IDS.with(Cell::get) {
            write!(formatter, "#{} ", self.id.0)?;
        }
        if self.provenance.system_header_is_none() {
            self.value.fmt(formatter)
        } else {
            formatter
                .debug_struct("Spanned")
                .field("value", &self.value)
                .field("provenance", &self.provenance)
                .finish()
        }
    }
}

impl<T> Span<T> {
    pub fn new(value: T, spelling: Loc, expansion: Loc) -> Self {
        Self {
            id: NodeId::next(),
            value,
            spelling,
            expansion,
            provenance: Provenance::default(),
            macro_origin: None,
            macro_nesting: None,
            leading_space: false,
            digraph: false,
        }
    }

    pub fn rehomed(&self, file: FileId) -> Self
    where
        T: Clone,
    {
        let mut span = self.clone();
        span.id = NodeId::next();
        span.spelling.file = file;
        span.expansion.file = file;
        span
    }

    pub fn with_leading_space(mut self, leading_space: bool) -> Self {
        self.leading_space = leading_space;
        self
    }

    pub fn with_macro_origin(mut self, macro_origin: Option<Arc<MacroOrigin>>) -> Self {
        self.macro_origin = macro_origin;
        self
    }

    pub fn with_macro_nesting(mut self, macro_nesting: Option<Arc<MacroNesting>>) -> Self {
        self.macro_nesting = macro_nesting;
        self
    }

    pub fn with_provenance(mut self, provenance: Provenance) -> Self {
        self.provenance = provenance;
        self
    }
}

impl<T> std::ops::Deref for Span<T> {
    type Target = T;

    fn deref(&self) -> &Self::Target {
        &self.value
    }
}

impl<T: std::fmt::Display> std::fmt::Display for Span<T> {
    fn fmt(&self, formatter: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        self.value.fmt(formatter)
    }
}

impl<T> Span<T> {
    pub fn erased(&self) -> Span<()> {
        Span {
            id: self.id,
            value: (),
            spelling: self.spelling,
            expansion: self.expansion,
            provenance: self.provenance,
            macro_origin: self.macro_origin.clone(),
            macro_nesting: self.macro_nesting.clone(),
            leading_space: self.leading_space,
            digraph: self.digraph,
        }
    }

    pub fn with_value<U>(self, value: U) -> Span<U> {
        Span {
            id: self.id,
            value,
            spelling: self.spelling,
            expansion: self.expansion,
            provenance: self.provenance,
            macro_origin: self.macro_origin,
            macro_nesting: self.macro_nesting,
            leading_space: self.leading_space,
            digraph: self.digraph,
        }
    }

    pub fn derive<U>(&self, value: U) -> Span<U> {
        Span {
            id: NodeId::next(),
            value,
            spelling: self.spelling,
            expansion: self.expansion,
            provenance: self.provenance,
            macro_origin: self.macro_origin.clone(),
            macro_nesting: self.macro_nesting.clone(),
            leading_space: self.leading_space,
            digraph: self.digraph,
        }
    }

    pub fn map<U>(self, f: impl FnOnce(T) -> U) -> Span<U> {
        Span {
            id: self.id,
            value: f(self.value),
            spelling: self.spelling,
            expansion: self.expansion,
            provenance: self.provenance,
            macro_origin: self.macro_origin,
            macro_nesting: self.macro_nesting,
            leading_space: self.leading_space,
            digraph: self.digraph,
        }
    }

    pub fn cover<U>(value: T, spans: &[Span<U>]) -> Self {
        let Some(first) = spans.first() else {
            let loc = Loc::new(FileId(0), 0, 0);
            return Self::new(value, loc, loc);
        };
        let same_origin = spans
            .iter()
            .all(|span| span.macro_origin == first.macro_origin);
        Self::cover_runs(value, spans, same_origin)
    }

    fn cover_runs<U>(value: T, spans: &[Span<U>], same_origin: bool) -> Self {
        let (Some(first), Some(last)) = (spans.first(), spans.last()) else {
            let loc = Loc::new(FileId(0), 0, 0);
            return Self::new(value, loc, loc);
        };
        Self::new(
            value,
            first.spelling.through(last.spelling),
            if same_origin {
                first.expansion.through(last.expansion)
            } else {
                mixed_expansion(spans)
            },
        )
        .with_macro_origin(same_origin.then(|| first.macro_origin.clone()).flatten())
        .with_macro_nesting(shared_nesting(spans))
        .with_provenance(first.provenance)
    }
}

fn shared_nesting<U>(spans: &[Span<U>]) -> Option<Arc<MacroNesting>> {
    let (first, rest) = spans.split_first()?;
    rest.iter()
        .try_fold(first.macro_nesting.clone()?, |shared, span| {
            shared.shared_with(span.macro_nesting.as_ref()?)
        })
}

fn mixed_expansion<U>(spans: &[Span<U>]) -> Loc {
    let first = spans[0].expansion;
    let (start, end) = spans
        .iter()
        .map(|span| span.expansion)
        .filter(|expansion| expansion.file == first.file)
        .fold((first.offset, first.end()), |(start, end), expansion| {
            (start.min(expansion.offset), end.max(expansion.end()))
        });
    Loc::new(first.file, start, end - start)
}

#[derive(Default)]
pub(crate) struct SpanRangeIndex {
    origin_runs: Vec<usize>,
}

impl SpanRangeIndex {
    pub(crate) fn new<T>(spans: &[Span<T>]) -> Self {
        let mut origin_runs = Vec::with_capacity(spans.len());
        let mut run = 0;
        for (index, span) in spans.iter().enumerate() {
            if index > 0 && span.macro_origin != spans[index - 1].macro_origin {
                run += 1;
            }
            origin_runs.push(run);
        }
        Self { origin_runs }
    }

    pub(crate) fn cover<T, U>(
        &self,
        value: T,
        spans: &[Span<U>],
        start: usize,
        end: usize,
    ) -> Span<T> {
        if end > spans.len() || end > self.origin_runs.len() || start > end {
            return Span::cover(value, spans);
        }
        if start == end {
            return Span::cover(value, &[] as &[Span<U>]);
        }
        Span::cover_runs(
            value,
            &spans[start..end],
            self.origin_runs[start] == self.origin_runs[end - 1],
        )
    }
}

#[derive(Default, Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub enum HeaderKind {
    #[default]
    System,
    User,
}

#[derive(Default, Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub struct Provenance {
    pub file: FileId,
    pub kind: HeaderKind,
    pub line: usize,
    pub system_header: Option<FileId>,
}

impl Provenance {
    fn system_header_is_none(&self) -> bool {
        self.system_header.is_none()
    }
}

#[derive(Debug, Clone, PartialEq, Eq, Hash)]
pub struct MacroOrigin {
    pub name: Arc<str>,
    pub definition: Provenance,
    pub inner: Option<Arc<MacroOriginLink>>,
}

#[derive(Debug, Clone, PartialEq, Eq, Hash)]
pub struct MacroOriginLink {
    pub name: Arc<str>,
    pub definition: Provenance,
    pub parent: Option<Arc<MacroOriginLink>>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub struct MacroDefinitionId(pub u32);

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub struct MacroExpansionId(pub u32);

#[derive(Debug, Clone, PartialEq, Eq, Hash)]
pub struct MacroDefinition {
    pub name: Arc<str>,
    pub parameters: Option<Vec<String>>,
    pub variadic: bool,
    pub replacement: String,
    pub provenance: Provenance,
    pub from_source: bool,
    pub comments: Vec<Loc>,
}

#[derive(Debug, Clone, PartialEq, Eq, Hash)]
pub struct SpelledCall {
    pub site: Loc,
    pub arguments: Vec<Loc>,
}

#[derive(Debug, Clone, PartialEq, Eq, Hash)]
pub struct MacroExpansion {
    pub definition: MacroDefinitionId,
    pub parent: Option<MacroExpansionId>,
    pub spelled: Option<SpelledCall>,
    pub empty: bool,
    pub asserted: Option<String>,
    pub cover: Option<MacroCover>,
    pub argument_uses: Vec<MacroArgumentUse>,
}

#[derive(Debug, Clone, PartialEq, Eq, Hash)]
pub enum MacroCover {
    Expr(NodeId),
    Callee(NodeId),
    CallArguments(NodeId),
    CallArgumentRun {
        call: NodeId,
        arguments: std::ops::Range<usize>,
    },
    Statements(Vec<NodeId>),
    Decl(NodeId),
    Type,
    Name(String),
    Split,
}

impl MacroCover {
    pub fn is_call_list(&self) -> bool {
        matches!(self, Self::CallArguments(_) | Self::CallArgumentRun { .. })
    }

    pub fn label(&self) -> &'static str {
        match self {
            Self::Expr(_) => "expr",
            Self::Callee(_) => "callee",
            Self::CallArguments(_) => "call_arguments",
            Self::CallArgumentRun { .. } => "call_argument_run",
            Self::Statements(_) => "statements",
            Self::Decl(_) => "decl",
            Self::Type => "type",
            Self::Name(_) => "name",
            Self::Split => "split",
        }
    }
}

#[derive(Debug, Clone, PartialEq, Eq, Hash)]
pub struct MacroArgumentUse {
    pub argument: usize,
    pub cover: MacroCover,
}

#[derive(Debug, PartialEq, Eq, Hash)]
pub struct MacroNesting {
    pub expansion: MacroExpansionId,
    pub argument: Option<usize>,
    pub enclosing: Option<Arc<MacroNesting>>,
}

impl MacroNesting {
    pub fn iter(&self) -> impl Iterator<Item = &MacroNesting> {
        std::iter::successors(Some(self), |link| link.enclosing.as_deref())
    }

    pub fn site_of(&self, expansion: MacroExpansionId) -> Option<&MacroNesting> {
        self.iter().find(|link| link.expansion == expansion)
    }

    fn shared_with(self: Arc<Self>, other: &Arc<Self>) -> Option<Arc<Self>> {
        if Arc::ptr_eq(&self, other) {
            return Some(self);
        }
        let mut links: Vec<_> = self
            .iter()
            .filter_map(|link| {
                let theirs = other.site_of(link.expansion)?;
                Some((
                    link.expansion,
                    link.argument.filter(|_| link.argument == theirs.argument),
                ))
            })
            .collect();
        links.reverse();
        links
            .into_iter()
            .fold(None, |enclosing, (expansion, argument)| {
                Some(Arc::new(MacroNesting {
                    expansion,
                    argument,
                    enclosing,
                }))
            })
    }
}

#[derive(Debug, Clone, Default, PartialEq, Eq, Hash)]
pub struct MacroInvocations {
    pub definitions: Vec<MacroDefinition>,
    pub expansions: Vec<MacroExpansion>,
}

impl MacroInvocations {
    pub fn expansion(&self, id: MacroExpansionId) -> &MacroExpansion {
        &self.expansions[id.0 as usize]
    }

    pub fn definition(&self, id: MacroExpansionId) -> &MacroDefinition {
        &self.definitions[self.expansion(id).definition.0 as usize]
    }

    pub fn innermost_spelled<'n>(&self, nesting: &'n MacroNesting) -> Option<&'n MacroNesting> {
        nesting
            .iter()
            .filter(|link| self.expansion(link.expansion).spelled.is_some())
            .last()
    }

    pub fn library_macro_expansions(
        &self,
    ) -> impl Iterator<Item = (&MacroExpansion, &MacroDefinition)> {
        self.expansions.iter().filter_map(|expansion| {
            let definition = &self.definitions[expansion.definition.0 as usize];
            definition.provenance.system_header?;
            let parameters = definition.parameters.as_ref()?;
            (!definition.variadic
                && parameters.len() == 1
                && expansion.spelled.is_some()
                && CHARACTER_FUNCTIONS.contains(&&*definition.name))
            .then_some((expansion, definition))
        })
    }

    pub fn library_calls(&self) -> impl Iterator<Item = LibraryMacroCall<'_>> {
        self.library_macro_expansions()
            .filter_map(|(expansion, definition)| {
                let Some(MacroCover::Expr(root)) = expansion.cover else {
                    return None;
                };
                let parameters = definition.parameters.as_ref()?;
                let arguments = (0..parameters.len())
                    .map(|index| {
                        expansion
                            .argument_uses
                            .iter()
                            .find_map(|used| match used.cover {
                                MacroCover::Expr(node) if used.argument == index => Some(node),
                                _ => None,
                            })
                    })
                    .collect::<Option<Vec<_>>>()?;
                Some(LibraryMacroCall {
                    root,
                    name: &definition.name,
                    arguments,
                })
            })
    }
}

const CHARACTER_FUNCTIONS: &[&str] = &[
    "isalnum",
    "isalpha",
    "isblank",
    "iscntrl",
    "isdigit",
    "isgraph",
    "islower",
    "isprint",
    "ispunct",
    "isspace",
    "isupper",
    "isxdigit",
    "tolower",
    "toupper",
    "iswalnum",
    "iswalpha",
    "iswblank",
    "iswcntrl",
    "iswdigit",
    "iswgraph",
    "iswlower",
    "iswprint",
    "iswpunct",
    "iswspace",
    "iswupper",
    "iswxdigit",
    "towlower",
    "towupper",
];

#[derive(Debug, Clone)]
pub struct LibraryMacroCall<'m> {
    pub root: NodeId,
    pub name: &'m str,
    pub arguments: Vec<NodeId>,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum AsmLabel {
    Symbol(String),
    Register(Register),
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum Register {
    X86(RegisterInfo<X86RegisterWidth>),
    Aarch64(RegisterInfo<AArch64RegisterWidth>),
    Arm(RegisterInfo<ArmRegisterWidth>),
    Other(String),
}

#[derive(CustomDebug, Clone, PartialEq)]
pub struct GnuAsm {
    #[debug(skip_if = Vec::is_empty)]
    pub qualifiers: Vec<Span<AsmQualifier>>,
    pub template: Span<String>,
    #[debug(skip_if = Option::is_none)]
    pub operands: Option<AsmOperands>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum AsmQualifier {
    Volatile,
    Inline,
    Goto,
}

#[derive(CustomDebug, Clone, PartialEq)]
pub struct AsmOperands {
    pub pieces: Vec<AsmTemplatePiece>,
    #[debug(skip_if = Vec::is_empty)]
    pub outputs: Vec<AsmOperand>,
    #[debug(skip_if = Vec::is_empty)]
    pub inputs: Vec<AsmOperand>,
    #[debug(skip_if = Vec::is_empty)]
    pub clobbers: Vec<Span<AsmClobber>>,
    #[debug(skip_if = Vec::is_empty)]
    pub labels: Vec<Span<String>>,
}

#[derive(CustomDebug, Clone, PartialEq, Eq)]
pub enum AsmTemplatePiece {
    Text(String),
    Operand {
        index: usize,
        #[debug(skip_if = Option::is_none)]
        modifier: Option<char>,
    },
    Label(usize),
    Percent,
    UniqueId,
    DialectAlternatives(Vec<Vec<AsmTemplatePiece>>),
}

#[derive(CustomDebug, Clone, PartialEq)]
pub struct AsmOperand {
    #[debug(skip_if = Option::is_none)]
    pub name: Option<Span<String>>,
    pub constraint: Span<AsmConstraint>,
    pub expr: Expr,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct AsmConstraint {
    pub alternatives: Vec<AsmConstraintAlternative>,
}

impl AsmConstraint {
    pub fn write_modifier(&self) -> Option<AsmConstraintModifier> {
        self.alternatives
            .first()?
            .modifiers
            .iter()
            .copied()
            .find(|modifier| {
                matches!(
                    modifier,
                    AsmConstraintModifier::Overwrite | AsmConstraintModifier::ReadWrite
                )
            })
    }

    pub fn early_clobber(&self) -> bool {
        self.alternatives.iter().any(|alternative| {
            alternative
                .modifiers
                .contains(&AsmConstraintModifier::EarlyClobber)
        })
    }

    pub fn tied_output(&self) -> Option<usize> {
        let mut tied = None;
        for alternative in &self.alternatives {
            let AsmConstraintLocation::Matching(index) = alternative.location else {
                return None;
            };
            if tied.is_some_and(|tied| tied != index) {
                return None;
            }
            tied = Some(index);
        }
        tied
    }
}

#[derive(CustomDebug, Clone, PartialEq, Eq)]
pub struct AsmConstraintAlternative {
    #[debug(skip_if = Vec::is_empty)]
    pub modifiers: Vec<AsmConstraintModifier>,
    pub location: AsmConstraintLocation,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum AsmConstraintModifier {
    Overwrite,
    ReadWrite,
    EarlyClobber,
    Commutative,
    Pic,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum AsmConstraintLocation {
    HardRegister(Register),
    Matching(usize),
    Letters(String),
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum AsmClobber {
    Memory,
    Cc,
    Unwind,
    Redzone,
    Register(Register),
}

#[derive(Debug, Clone, PartialEq)]
pub struct MsAsm {
    pub instructions: Vec<Span<MsAsmInstruction>>,
}

#[derive(CustomDebug, Clone, PartialEq)]
pub struct MsAsmInstruction {
    #[debug(skip_if = Option::is_none)]
    pub label: Option<Span<String>>,
    #[debug(skip_if = Vec::is_empty)]
    pub prefixes: Vec<Span<String>>,
    #[debug(skip_if = Option::is_none)]
    pub mnemonic: Option<Span<String>>,
    #[debug(skip_if = Vec::is_empty)]
    pub operands: Vec<Span<MsAsmExpr>>,
}

#[derive(Debug, Clone, PartialEq)]
pub enum MsAsmExpr {
    Register(Register),
    SegmentRegister(MsAsmSegment),
    St(u8),
    Number(u64),
    Name(String),
    Member {
        base: Box<Span<MsAsmExpr>>,
        field: Span<String>,
    },
    Index {
        base: Box<Span<MsAsmExpr>>,
        index: Box<Span<MsAsmExpr>>,
    },
    Bracket(Box<Span<MsAsmExpr>>),
    Binary {
        op: MsAsmBinaryOp,
        lhs: Box<Span<MsAsmExpr>>,
        rhs: Box<Span<MsAsmExpr>>,
    },
    Negate(Box<Span<MsAsmExpr>>),
    Ptr {
        size: MsAsmSize,
        operand: Box<Span<MsAsmExpr>>,
    },
    Segment {
        segment: MsAsmSegment,
        operand: Box<Span<MsAsmExpr>>,
    },
    Operator {
        operator: MsAsmOperator,
        operand: Box<Span<MsAsmExpr>>,
    },
    TypeKeyword(crate::lexer::Keyword),
    Decorated {
        operand: Box<Span<MsAsmExpr>>,
        decorators: Vec<String>,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum MsAsmSegment {
    Es,
    Cs,
    Ss,
    Ds,
    Fs,
    Gs,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum MsAsmBinaryOp {
    Add,
    Sub,
    Mul,
    Div,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum MsAsmSize {
    Byte,
    Word,
    Dword,
    Fword,
    Qword,
    Tbyte,
    Mmword,
    Xmmword,
    Ymmword,
    Zmmword,
    Oword,
    Real4,
    Real8,
    Real10,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum MsAsmOperator {
    Offset,
    Type,
    Length,
    Size,
    Short,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct RegisterInfo<RW> {
    pub spelling: String,
    pub number: usize,
    pub canonical: &'static str,
    pub width: Option<RW>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum X86RegisterWidth {
    Low8,
    High8,
    Bits16,
    Bits32,
    Bits64,
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum AArch64RegisterWidth {
    Bits8,
    Bits16,
    Bits32,
    Bits64,
    Bits128,
    ScalableVector,
    ScalablePredicate,
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum ArmRegisterWidth {
    Bits32,
    Bits64,
    Bits128,
}

#[derive(Debug, Clone, PartialEq)]
pub enum AlignAsOperand {
    Type { ty: Box<TypeName> },
    Expr(Expr),
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct SmeAttribute {
    pub kind: SmeKind,
    pub states: Vec<String>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum SmeKind {
    Streaming,
    StreamingCompatible,
    LocallyStreaming,
    New,
    In,
    Out,
    InOut,
    Preserves,
}

#[derive(Debug, Clone, PartialEq)]
#[slate::sensitive]
pub enum CallingConvention {
    Cdecl,
    Stdcall,
    Fastcall,
    Vectorcall,
    Regcall,
    Thiscall,
    MsAbi,
    SysVAbi,
    PreserveMost,
    PreserveAll,
    PreserveNone,
    RegParm(Expr),
    Pcs(PcsConvention),
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum PcsConvention {
    Aapcs,
    AapcsVfp,
}

#[derive(Debug, Clone, PartialEq)]
pub enum Attribute {
    Packed,
    AddressSpace(Expr),
    PassObjectSize {
        size_type: Expr,
        dynamic: bool,
    },
    LifetimeBound,
    Overloadable,
    GnuInline,
    NoThrow,
    SelectAny,
    ThreadLocal,
    NoAlias,
    RestrictReturn,
    CodeSeg(String),
    OptimizeNone,
    Aligned(Expr),
    AlignAs(AlignAsOperand),
    VectorSize(Expr),
    Mode(String),
    Visibility(String),
    Section(String),
    Weak,
    Used,
    Retain,
    NoInline,
    AlwaysInline,
    NoReturn,
    Constructor(Option<i64>),
    Destructor(Option<i64>),
    NonNull(Vec<i64>),
    Annotate(String),
    Target(String),
    Alias(String),
    WeakRef(Option<String>),
    Malloc {
        deallocator: Option<Expr>,
        argument: Option<Expr>,
    },
    AssumeAligned(Vec<Expr>),
    AllocSize(Vec<Expr>),
    AllocAlign(Expr),
    Cleanup(Expr),
    CountedBy(String),
    BoundedBy(String),
    ReturnsNonNull,
    WarnUnusedResult,
    Sentinel(Option<i64>),
    Cold,
    Flatten,
    Hot,
    Leaf,
    NoIpa,
    NoClone,
    Optimize(Vec<String>),
    Naked,
    Interrupt,
    NoSplitStack,
    ReturnsTwice,
    CpuDispatch(Vec<String>),
    CpuSpecific(Vec<String>),
    TargetClones(Vec<String>),
    Ifunc(String),
    DllImport,
    DllExport,
    WeakImport,
    TlsModel(String),
    MsStruct,
    CallingConvention(CallingConvention),
    NoMips16,
    Sme(SmeAttribute),
    Availability(Vec<String>),
    ExtVectorType(Expr),
    NeonVectorType(Expr),
    ArmSveVectorBits(Expr),
    ScalarStorageOrder(String),
    TransparentUnion,
    Format(Vec<String>),
    FormatArg(Vec<String>),
    GccStruct,
    Common,
    NoCommon,
    Pure,
    Const,
    MayAlias,
    Deprecated(Option<String>),
    NoDiscard(Option<String>),
    MaybeUnused,
    Fallthrough,
    Uninitialized,
    Unknown {
        name: String,
        arguments: Vec<String>,
    },
    IgnoredDeclspec {
        name: String,
        arguments: Vec<String>,
    },
    IgnoredMode {
        arguments: Vec<String>,
    },
    Invalid {
        name: String,
        arguments: Vec<String>,
    },
}

#[derive(CustomDebug, Clone, PartialEq)]
pub struct BlockLiteral {
    pub signature: TypeName,
    #[debug(skip_if = is_false)]
    pub deduced_return: bool,
    #[debug(skip_if = Vec::is_empty)]
    pub body: Vec<Stmt>,
}

#[derive(CustomDebug, Clone, PartialEq)]
pub struct FunctionDefinition {
    pub specifiers: DeclarationSpecifiers,
    pub declarator: Declarator,
    #[debug(skip_if = Vec::is_empty)]
    pub attributes: Vec<Span<Attribute>>,
    #[debug(skip_if = Vec::is_empty)]
    pub body: Vec<Stmt>,
}

#[derive(CustomDebug, Clone, PartialEq)]
pub enum TypeSpecifier {
    Void,
    Bool,
    Integer(IntegerType),
    Floating(FloatingType),
    Complex(Box<Self>),
    Atomic(Box<TypeName>),
    Vector(VectorType),
    Mode(ModeType),
    FixedPoint(FixedPointType),
    TypeOf(TypeOfOperand),
    TypeOfUnqual(TypeOfOperand),
    Imaginary(Box<Self>),
    TargetBuiltin(String),
    Inferred,
    Named(Span<String>),
    Tag(TagSpecifier),
}

#[derive(Debug, Clone, PartialEq)]
pub struct TypeName {
    pub specifiers: DeclarationSpecifiers,
    pub declarator: Declarator,
}

#[derive(Debug, Clone, PartialEq)]
pub enum IntegerType {
    Char {
        signed: Option<bool>,
    },
    Ranked {
        rank: IntegerRank,
        signed: Option<bool>,
    },
    BitInt {
        width: Expr,
        signed: bool,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum IntegerRank {
    Short,
    Int,
    Long,
    LongLong,
    Int128,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum FloatingType {
    BFloat16,
    Float,
    Float16,
    Fp16,
    Float32,
    Float64,
    Float32x,
    Float64x,
    Double,
    LongDouble,
    Float128,
    Float128Ext,
    Float80,
    Decimal32,
    Decimal64,
    Decimal64x,
    Decimal128,
}

#[derive(Debug, Clone, PartialEq)]
pub struct VectorType {
    pub element: Box<TypeSpecifier>,
    pub size: VectorSize,
}

#[derive(Debug, Clone, PartialEq)]
pub struct ModeType {
    pub base: Box<TypeSpecifier>,
    pub mode: String,
}

#[derive(Debug, Clone, PartialEq)]
pub enum VectorSize {
    Bytes(Expr),
    Lanes(Expr),
    SveBits(Expr),
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum FixedPointKind {
    Fract,
    Accum,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum FixedPointRank {
    Default,
    Short,
    Long,
    LongLong,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct FixedPointType {
    pub kind: FixedPointKind,
    pub rank: FixedPointRank,
    pub signed: bool,
    pub saturated: bool,
}

#[derive(Debug, Clone, PartialEq)]
pub enum TypeOfOperand {
    Expression(Expr),
    Type(Box<TypeName>),
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub enum TagKind {
    Struct,
    Union,
    Enum,
}

#[derive(CustomDebug, Clone, Copy, Default, PartialEq, Eq)]
pub struct Qualifiers {
    #[debug(skip_if = is_false)]
    pub is_const: bool,
    #[debug(skip_if = is_false)]
    pub is_volatile: bool,
    #[debug(skip_if = is_false)]
    pub is_restrict: bool,
    #[debug(skip_if = is_false)]
    pub is_atomic: bool,
    #[debug(skip_if = is_false)]
    pub is_unaligned: bool,
    #[debug(skip_if = is_false)]
    pub is_ptr32: bool,
    #[debug(skip_if = is_false)]
    pub is_ptr64: bool,
    #[debug(skip_if = is_false)]
    pub is_sptr: bool,
    #[debug(skip_if = is_false)]
    pub is_uptr: bool,
    #[debug(skip_if = is_false)]
    pub is_seg_fs: bool,
    #[debug(skip_if = is_false)]
    pub is_seg_gs: bool,
}

impl Qualifiers {
    fn is_default(value: &Self) -> bool {
        *value == Self::default()
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum StorageClass {
    None,
    Typedef,
    Extern,
    Static,
    Auto,
    Register,
}

impl StorageClass {
    pub fn as_str(self) -> &'static str {
        self.into()
    }

    fn is_none(value: &Self) -> bool {
        *value == Self::None
    }
}

impl From<StorageClass> for &'static str {
    fn from(storage: StorageClass) -> Self {
        match storage {
            StorageClass::None => "none",
            StorageClass::Typedef => "typedef",
            StorageClass::Extern => "extern",
            StorageClass::Static => "static",
            StorageClass::Auto => "auto",
            StorageClass::Register => "register",
        }
    }
}

impl std::str::FromStr for StorageClass {
    type Err = ();

    fn from_str(value: &str) -> Result<Self, Self::Err> {
        match value {
            "typedef" => Ok(Self::Typedef),
            "extern" => Ok(Self::Extern),
            "static" => Ok(Self::Static),
            "auto" => Ok(Self::Auto),
            "register" => Ok(Self::Register),
            _ => Err(()),
        }
    }
}

#[derive(Debug, Clone, PartialEq)]
pub enum ArraySize {
    Unspecified,
    Expression(Expr),
    Star,
}

#[derive(CustomDebug, Clone, PartialEq)]
pub enum Declarator {
    Abstract,
    Name(String),
    Grouped(Box<Declarator>),
    Attributed {
        inner: Box<Declarator>,
        attributes: Vec<Span<Attribute>>,
    },
    Pointer {
        qualifiers: Qualifiers,
        #[debug(skip_if = Vec::is_empty)]
        attributes: Vec<Span<Attribute>>,
        inner: Box<Declarator>,
    },
    BlockPointer {
        qualifiers: Qualifiers,
        #[debug(skip_if = Vec::is_empty)]
        attributes: Vec<Span<Attribute>>,
        inner: Box<Declarator>,
    },
    Array {
        inner: Box<Declarator>,
        size: ArraySize,
        #[debug(skip_if = Qualifiers::is_default)]
        qualifiers: Qualifiers,
        #[debug(skip_if = is_false)]
        is_static: bool,
    },
    Function {
        inner: Box<Declarator>,
        parameters: ParameterList,
    },
}

#[derive(Clone, Copy, Default)]
pub struct ArrayDeclarator {
    pub qualifiers: Qualifiers,
    pub is_static: bool,
}

#[derive(Clone, Copy)]
struct Derivation {
    depth: usize,
    grouped: bool,
    suffix: bool,
}

impl Attribute {
    pub fn is_type_attribute(&self) -> bool {
        matches!(
            self,
            Self::VectorSize(_)
                | Self::ExtVectorType(_)
                | Self::NeonVectorType(_)
                | Self::ArmSveVectorBits(_)
                | Self::Mode(_)
        )
    }

    pub fn is_symbol_attribute(&self) -> bool {
        matches!(
            self,
            Self::Visibility(_)
                | Self::TlsModel(_)
                | Self::Weak
                | Self::Alias(_)
                | Self::WeakRef(_)
                | Self::Ifunc(_)
                | Self::Section(_)
                | Self::Used
                | Self::Retain
                | Self::DllImport
                | Self::DllExport
                | Self::SelectAny
        )
    }

    pub fn is_function_declaration_attribute(&self) -> bool {
        matches!(
            self,
            Self::NoInline
                | Self::AlwaysInline
                | Self::Target(_)
                | Self::Cold
                | Self::Hot
                | Self::Flatten
                | Self::Leaf
                | Self::NoIpa
                | Self::NoClone
                | Self::Optimize(_)
                | Self::OptimizeNone
                | Self::Naked
                | Self::NoSplitStack
                | Self::ReturnsTwice
                | Self::Constructor(_)
                | Self::Destructor(_)
                | Self::Malloc { .. }
                | Self::AssumeAligned(_)
                | Self::ReturnsNonNull
                | Self::WarnUnusedResult
                | Self::Sentinel(_)
                | Self::TargetClones(_)
                | Self::CpuDispatch(_)
                | Self::CpuSpecific(_)
                | Self::GnuInline
                | Self::NoThrow
                | Self::RestrictReturn
                | Self::Pure
                | Self::Const
                | Self::Deprecated(_)
                | Self::NoDiscard(_)
                | Self::MaybeUnused
                | Self::Annotate(_)
                | Self::WeakImport
        )
    }
}

impl TypeSpecifier {
    pub fn with_type_attributes<'a>(
        mut self,
        attributes: impl IntoIterator<Item = &'a Span<Attribute>>,
    ) -> Self {
        for attribute in attributes {
            let size = match &attribute.value {
                Attribute::VectorSize(size) => VectorSize::Bytes(size.clone()),
                Attribute::ExtVectorType(size) | Attribute::NeonVectorType(size) => {
                    VectorSize::Lanes(size.clone())
                }
                Attribute::ArmSveVectorBits(bits) => VectorSize::SveBits(bits.clone()),
                Attribute::Mode(mode) => {
                    self = Self::Mode(ModeType {
                        base: Box::new(self),
                        mode: mode.clone(),
                    });
                    continue;
                }
                _ => continue,
            };
            self = Self::Vector(VectorType {
                element: Box::new(self),
                size,
            });
        }
        self
    }
}

impl DeclarationSpecifiers {
    pub fn attributes_with<'a>(
        &'a self,
        declarator: &'a Declarator,
        trailing: &'a [Span<Attribute>],
    ) -> impl Iterator<Item = &'a Span<Attribute>> + Clone {
        self.attributes
            .iter()
            .chain(trailing)
            .chain(
                declarator
                    .grouped_attributes()
                    .into_iter()
                    .filter(|attribute| {
                        !matches!(attribute.value, Attribute::CallingConvention(_))
                    }),
            )
            .chain(
                declarator
                    .pointer_attributes()
                    .into_iter()
                    .filter(|attribute| {
                        attribute.value.is_symbol_attribute()
                            || attribute.value.is_function_declaration_attribute()
                    }),
            )
    }
}

impl Declarator {
    pub fn name(&self) -> Option<&str> {
        match self {
            Self::Name(name) => Some(name),
            Self::Abstract => None,
            Self::Grouped(inner)
            | Self::Attributed { inner, .. }
            | Self::Pointer { inner, .. }
            | Self::BlockPointer { inner, .. }
            | Self::Array { inner, .. }
            | Self::Function { inner, .. } => inner.name(),
        }
    }

    pub fn is_derived(&self) -> bool {
        self.outermost_derivation().is_some()
    }

    pub fn function_parameters(&self) -> Option<&ParameterList> {
        let mut layer = self;
        for _ in 0..self.outermost_derivation()?.depth {
            layer = layer.inner()?;
        }
        match layer {
            Self::Function { parameters, .. } => Some(parameters),
            _ => None,
        }
    }

    pub fn array_parameter(&self) -> Option<ArrayDeclarator> {
        let mut layer = self;
        for _ in 0..self.outermost_derivation()?.depth {
            layer = layer.inner()?;
        }
        match layer {
            Self::Array {
                qualifiers,
                is_static,
                ..
            } => Some(ArrayDeclarator {
                qualifiers: *qualifiers,
                is_static: *is_static,
            }),
            _ => None,
        }
    }

    pub fn function_parameters_mut(&mut self) -> Option<&mut ParameterList> {
        match self.outermost_layer_mut()? {
            Self::Function { parameters, .. } => Some(parameters),
            _ => None,
        }
    }

    pub fn pointer_qualifiers_mut(&mut self) -> Option<&mut Qualifiers> {
        match self.outermost_layer_mut()? {
            Self::Pointer { qualifiers, .. } | Self::BlockPointer { qualifiers, .. } => {
                Some(qualifiers)
            }
            _ => None,
        }
    }

    fn outermost_layer_mut(&mut self) -> Option<&mut Declarator> {
        let depth = self.outermost_derivation()?.depth;
        let mut layer = self;
        for _ in 0..depth {
            layer = match layer {
                Self::Grouped(inner)
                | Self::Attributed { inner, .. }
                | Self::Pointer { inner, .. }
                | Self::BlockPointer { inner, .. }
                | Self::Array { inner, .. }
                | Self::Function { inner, .. } => &mut **inner,
                Self::Name(_) | Self::Abstract => return None,
            };
        }
        Some(layer)
    }

    pub fn grouped_attributes(&self) -> Vec<&Span<Attribute>> {
        let mut attributes = Vec::new();
        let mut layer = Some(self);
        while let Some(declarator) = layer {
            if let Self::Attributed {
                attributes: own, ..
            } = declarator
            {
                attributes.extend(own);
            }
            layer = declarator.inner();
        }
        attributes
    }

    pub fn pointer_attributes(&self) -> Vec<&Span<Attribute>> {
        let mut attributes = Vec::new();
        let mut layer = Some(self);
        while let Some(declarator) = layer {
            if let Self::Pointer {
                attributes: own, ..
            } = declarator
            {
                attributes.extend(own);
            }
            layer = declarator.inner();
        }
        attributes
    }

    pub fn layer_attributes(&self) -> Vec<&Span<Attribute>> {
        let mut attributes = Vec::new();
        let mut layer = Some(self);
        while let Some(declarator) = layer {
            if let Self::Attributed {
                attributes: own, ..
            }
            | Self::Pointer {
                attributes: own, ..
            } = declarator
            {
                attributes.extend(own);
            }
            layer = declarator.inner();
        }
        attributes
    }

    fn inner(&self) -> Option<&Declarator> {
        match self {
            Self::Name(_) | Self::Abstract => None,
            Self::Grouped(inner)
            | Self::Attributed { inner, .. }
            | Self::Pointer { inner, .. }
            | Self::BlockPointer { inner, .. }
            | Self::Array { inner, .. }
            | Self::Function { inner, .. } => Some(inner),
        }
    }

    fn outermost_derivation(&self) -> Option<Derivation> {
        let deeper = |inner: &Declarator, grouped: bool| {
            inner.outermost_derivation().map(|derivation| Derivation {
                depth: derivation.depth + 1,
                grouped: grouped || derivation.grouped,
                suffix: derivation.suffix,
            })
        };
        let this = |suffix| Derivation {
            depth: 0,
            grouped: false,
            suffix,
        };
        match self {
            Self::Name(_) | Self::Abstract => None,
            Self::Attributed { inner, .. } => deeper(inner, false),
            Self::Grouped(inner) => deeper(inner, true),
            Self::Pointer { inner, .. } | Self::BlockPointer { inner, .. } => {
                match deeper(inner, false) {
                    Some(derivation) if derivation.grouped => Some(derivation),
                    _ => Some(this(false)),
                }
            }
            Self::Array { inner, .. } | Self::Function { inner, .. } => {
                match deeper(inner, false) {
                    Some(derivation) if derivation.grouped || derivation.suffix => Some(derivation),
                    _ => Some(this(true)),
                }
            }
        }
    }
}

#[derive(CustomDebug, Clone, PartialEq)]
pub enum ParameterList {
    Prototype {
        #[debug(skip_if = Vec::is_empty)]
        forward: Vec<ParameterDeclaration>,
        parameters: Vec<ParameterDeclaration>,
        #[debug(skip_if = is_false)]
        variadic: bool,
    },
    IdentifierList {
        parameters: Vec<ParameterDeclaration>,
    },
    Void,
    Empty,
}

impl ParameterList {
    pub fn parameters(&self) -> &[ParameterDeclaration] {
        match self {
            Self::Prototype { parameters, .. } | Self::IdentifierList { parameters } => parameters,
            Self::Void | Self::Empty => &[],
        }
    }

    pub fn forward_parameters(&self) -> &[ParameterDeclaration] {
        match self {
            Self::Prototype { forward, .. } => forward,
            _ => &[],
        }
    }

    pub fn is_variadic(&self) -> bool {
        matches!(self, Self::Prototype { variadic: true, .. })
    }
}

pub type ParameterDeclaration = Span<ParameterDeclarationKind>;

#[derive(CustomDebug, Clone, PartialEq)]
pub struct ParameterDeclarationKind {
    pub specifiers: DeclarationSpecifiers,
    pub declarator: Declarator,
    #[debug(skip_if = Vec::is_empty)]
    pub attributes: Vec<Span<Attribute>>,
    #[debug(skip_if = Vec::is_empty)]
    pub comments: Vec<Span<CommentGroup>>,
}

#[derive(CustomDebug, Clone, PartialEq)]
pub struct DeclarationSpecifiers {
    pub ty: TypeSpecifier,
    #[debug(skip_if = Qualifiers::is_default)]
    pub qualifiers: Qualifiers,
    #[debug(skip_if = StorageClass::is_none)]
    pub storage: StorageClass,
    #[debug(skip_if = is_false)]
    pub is_thread_local: bool,
    #[debug(skip_if = is_false)]
    pub is_block: bool,
    #[debug(skip_if = is_false)]
    pub is_inline: bool,
    #[debug(skip_if = is_false)]
    pub is_noreturn: bool,
    #[debug(skip_if = is_false)]
    pub is_constexpr: bool,
    #[debug(skip_if = Vec::is_empty)]
    pub attributes: Vec<Span<Attribute>>,
    #[debug(skip)]
    pub type_macro: Option<Arc<str>>,
}

impl DeclarationSpecifiers {
    pub(crate) fn has_storage_class(&self) -> bool {
        self.storage != StorageClass::None
            || self.is_constexpr
            || self.is_thread_local
            || self.is_block
    }
}

#[derive(CustomDebug, Clone, PartialEq)]
pub struct Declaration {
    pub specifiers: DeclarationSpecifiers,
    #[debug(skip_if = Vec::is_empty)]
    pub declarators: Vec<InitDeclarator>,
}

impl Declaration {
    pub fn names(&self) -> impl Iterator<Item = &str> {
        self.declarators
            .iter()
            .filter_map(|declarator| declarator.declarator.name())
    }
}

pub type InitDeclarator = Span<InitDeclaratorKind>;

#[derive(CustomDebug, Clone, PartialEq)]
pub struct InitDeclaratorKind {
    pub declarator: Declarator,
    #[debug(skip_if = Option::is_none)]
    pub asm_label: Option<Span<AsmLabel>>,
    #[debug(skip_if = Vec::is_empty)]
    pub attributes: Vec<Span<Attribute>>,
    #[debug(skip_if = Option::is_none)]
    pub initializer: Option<Initializer>,
}

#[derive(CustomDebug, Clone, PartialEq)]
pub struct StaticAssert {
    pub condition: Expr,
    #[debug(skip_if = Option::is_none)]
    pub message: Option<String>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash, PartialOrd, Ord)]
pub struct TagId(pub usize);

#[derive(CustomDebug, Clone, PartialEq)]
pub enum TagSpecifier {
    Reference {
        kind: TagKind,
        name: Span<String>,
        #[debug(skip_if = Option::is_none)]
        fixed_type: Option<Box<TypeName>>,
    },
    Definition(TagId),
}

#[derive(CustomDebug, Clone, PartialEq)]
pub struct TagDefinition {
    pub id: TagId,
    pub kind: TagKind,
    pub name: Option<String>,
    #[debug(skip_if = Vec::is_empty)]
    pub attributes: Vec<Span<Attribute>>,
    pub body: TagBody,
}

#[derive(CustomDebug, Clone, PartialEq)]
pub enum TagBody {
    Record(Vec<FieldItem>),
    Enum {
        #[debug(skip_if = Option::is_none)]
        fixed_type: Option<TypeName>,
        enumerators: Vec<EnumItem>,
    },
}

#[derive(Debug, Clone, PartialEq)]
pub enum FieldItemKind {
    Comment(CommentGroup),
    Field(FieldDecl),
    StaticAssert(StaticAssert),
    Pragma(Pragma),
    ExtraSemi,
}

#[derive(Debug, Clone, PartialEq)]
pub enum EnumItemKind {
    Comment(CommentGroup),
    Enumerator(Enumerator),
}

#[derive(CustomDebug, Clone, PartialEq)]
pub struct CommentGroup {
    pub comment: Comment,
    pub attach: CommentAttach,
    #[debug(skip_if = is_false)]
    pub doc: bool,
}

impl CommentGroup {
    pub fn into_trailing(self) -> Self {
        Self {
            attach: CommentAttach::Trailing,
            ..self
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum CommentAttach {
    Leading,
    Trailing,
    Detached,
}

#[derive(Debug, Clone, PartialEq)]
pub struct Comment {
    pub text: Vec<String>,
    pub loc: Loc,
}

#[derive(CustomDebug, Clone, PartialEq)]
pub struct FieldDecl {
    pub specifiers: DeclarationSpecifiers,
    #[debug(skip_if = Vec::is_empty)]
    pub declarators: Vec<FieldDeclarator>,
}

pub type FieldDeclarator = Span<FieldDeclaratorKind>;

#[derive(CustomDebug, Clone, PartialEq)]
pub struct FieldDeclaratorKind {
    pub declarator: Declarator,
    #[debug(skip_if = Option::is_none)]
    pub bit_width: Option<Expr>,
    #[debug(skip_if = Vec::is_empty)]
    pub attributes: Vec<Span<Attribute>>,
}

#[derive(CustomDebug, Clone, PartialEq)]
pub struct Enumerator {
    pub name: String,
    #[debug(skip_if = Vec::is_empty)]
    pub attributes: Vec<Span<Attribute>>,
    pub value: Option<Expr>,
}

#[derive(CustomDebug, Clone, PartialEq)]
pub enum DeclKind {
    Comment(CommentGroup),
    Function(FunctionDefinition),
    Declaration(Declaration),
    StaticAssert(StaticAssert),
    Asm(GnuAsm),
    Pragma(Pragma),
    Attribute(Vec<Span<Attribute>>),
}

impl DeclKind {
    pub fn names(&self) -> Vec<&str> {
        match self {
            Self::Comment(_)
            | Self::StaticAssert(_)
            | Self::Asm(_)
            | Self::Pragma(_)
            | Self::Attribute(_) => Vec::new(),
            Self::Function(function) => function.declarator.name().into_iter().collect(),
            Self::Declaration(declaration) => declaration.names().collect(),
        }
    }
}

impl Span<DeclKind> {
    pub fn provenance_file(&self) -> FileId {
        self.provenance.file
    }
}

#[derive(Debug, Clone, PartialEq)]
pub struct TranslationUnit {
    pub dialect: crate::dialect::Dialect,
    pub decls: Vec<Decl>,
    pub tags: Vec<Span<TagDefinition>>,
    pub macros: MacroInvocations,
    pub macro_type_arguments: Vec<MacroTypeArgument>,
    pub discarded_asserts: foldhash::HashMap<NodeId, DiscardedAssert>,
}

#[derive(Debug, Clone, PartialEq)]
pub struct DiscardedAssert {
    pub expansion: MacroExpansionId,
    pub condition: Option<Expr>,
}

#[derive(Debug, Clone, PartialEq)]
pub struct MacroTypeArgument {
    pub expansion: MacroExpansionId,
    pub argument: usize,
    pub ty: TypeName,
}

impl TranslationUnit {
    pub fn tag(&self, id: TagId) -> Option<&Span<TagDefinition>> {
        self.tags
            .binary_search_by_key(&id, |tag| tag.value.id)
            .ok()
            .map(|index| &self.tags[index])
    }
}
