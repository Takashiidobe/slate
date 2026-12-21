use super::atomic::AtomicBuiltin;
use super::builtins::{BitBuiltin, ClangBuiltin, ConstantBuiltin, CustomBuiltin};
use super::ctype::QualType;
use super::expression::{SourceLocationBuiltin, VaBuiltin};
use super::numeric::ResolveError;
use super::operand::Operand;
use super::typer::{Lanes, Slot, Step};
use crate::ast::{
    Loc, MacroExpansionId, MacroNesting, MacroOrigin, MsAsmInstruction, NodeId, OmpScheduleKind,
    OmpScheduleModifier, Provenance, Span,
};
use crate::const_expr::{BinaryOp, StringLiteral};
use crate::ir::MacroWrap;
use crate::ir::{
    AggregateTarget, AsmClobber, AsmConstraint, AsmPiece, BindingId, CompareOp, Linkage,
    LiteralSpelling, StorageDuration, SymbolAttributes, VaConvention, ValueKind,
};
use foldhash::HashMap;
use std::sync::Arc;

#[derive(Debug, Clone)]
pub(super) struct Site {
    pub spelling: Loc,
    pub expansion: Loc,
    pub provenance: Provenance,
    pub macro_origin: Option<Arc<MacroOrigin>>,
    pub macro_nesting: Option<Arc<MacroNesting>>,
}

impl Site {
    pub(super) fn new<T>(span: &Span<T>) -> Self {
        Self {
            spelling: span.spelling,
            expansion: span.expansion,
            provenance: span.provenance,
            macro_origin: span.macro_origin.clone(),
            macro_nesting: span.macro_nesting.clone(),
        }
    }

    pub(super) fn derive<T>(&self, value: T) -> Span<T> {
        Span::new(value, self.spelling, self.expansion)
            .with_provenance(self.provenance)
            .with_macro_origin(self.macro_origin.clone())
            .with_macro_nesting(self.macro_nesting.clone())
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub(super) struct ExprId(u32);

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub(super) struct StmtId(u32);

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub(super) struct DeclId(u32);

#[derive(Default)]
pub(super) struct Hir {
    exprs: Vec<Expr>,
    stmts: Vec<Stmt>,
    decls: Vec<Decl>,
}

impl Hir {
    pub(super) fn add_expr(&mut self, expr: Expr) -> Result<ExprId, ResolveError> {
        let id = next_index(self.exprs.len())?;
        self.exprs.push(expr);
        Ok(ExprId(id))
    }

    pub(super) fn add_stmt(&mut self, stmt: Stmt) -> Result<StmtId, ResolveError> {
        let id = next_index(self.stmts.len())?;
        self.stmts.push(stmt);
        Ok(StmtId(id))
    }

    pub(super) fn add_decl(&mut self, decl: Decl) -> Result<DeclId, ResolveError> {
        let id = next_index(self.decls.len())?;
        self.decls.push(decl);
        Ok(DeclId(id))
    }
}

impl Hir {
    fn conversions(&self, mut id: ExprId) -> Vec<Step> {
        let mut steps = Vec::new();
        while let ExprKind::Convert { step, operand } = &self[id].kind {
            steps.push(*step);
            id = *operand;
        }
        steps.reverse();
        steps
    }

    pub(super) fn slot_steps(&self, owner: ExprId, slot: Slot) -> Option<Vec<Step>> {
        Some(match (&self[owner].kind, slot) {
            (ExprKind::Unary { operand, .. } | ExprKind::Cast { operand, .. }, Slot::Operand) => {
                self.conversions(*operand)
            }
            (ExprKind::Binary { left, .. }, Slot::Left) => self.conversions(*left),
            (
                ExprKind::Binary { right, .. } | ExprKind::Assign { value: right, .. },
                Slot::Right,
            ) => self.conversions(*right),
            (ExprKind::Update(update), Slot::Left) => update.old.clone(),
            (ExprKind::Update(update), Slot::Right) => update.right.clone(),
            (ExprKind::Update(update), Slot::Result) => vec![update.back],
            (
                ExprKind::Conditional {
                    then_value: Some(then_value),
                    ..
                },
                Slot::Then,
            ) => self.conversions(*then_value),
            (
                ExprKind::Conditional {
                    then_value: None,
                    shared,
                    ..
                },
                Slot::Then,
            ) => shared.clone(),
            (ExprKind::Conditional { else_value, .. }, Slot::Else) => self.conversions(*else_value),
            (
                ExprKind::Offset {
                    pointer,
                    index,
                    index_first,
                    ..
                },
                Slot::Left | Slot::Right,
            ) => {
                let is_index = *index_first == (slot == Slot::Left);
                self.conversions(if is_index { *index } else { *pointer })
            }
            (ExprKind::Call { .. } | ExprKind::Builtin { .. }, Slot::Argument(index)) => {
                let mut argument = self.argument(owner, index)?;
                if let ExprKind::UnionCast { operand, .. } = self[argument].kind {
                    argument = operand;
                }
                self.conversions(argument)
            }
            _ => return None,
        })
    }

    fn argument(&self, call: ExprId, index: usize) -> Option<ExprId> {
        match &self[call].kind {
            ExprKind::Call { arguments, .. } => arguments.get(index).copied(),
            ExprKind::Builtin(builtin) => builtin.arguments.get(index).copied(),
            _ => None,
        }
    }

    pub(super) fn transparent_member(&self, call: ExprId, index: usize) -> Option<usize> {
        match self[self.argument(call, index)?].kind {
            ExprKind::UnionCast { member, .. } => Some(member),
            _ => None,
        }
    }
}

fn next_index(len: usize) -> Result<u32, ResolveError> {
    u32::try_from(len)
        .map_err(|_| ResolveError::Unimplemented("item with more than 2^32 HIR nodes"))
}

impl std::ops::Index<ExprId> for Hir {
    type Output = Expr;

    fn index(&self, id: ExprId) -> &Expr {
        &self.exprs[id.0 as usize]
    }
}

impl std::ops::IndexMut<ExprId> for Hir {
    fn index_mut(&mut self, id: ExprId) -> &mut Expr {
        &mut self.exprs[id.0 as usize]
    }
}

impl std::ops::Index<StmtId> for Hir {
    type Output = Stmt;

    fn index(&self, id: StmtId) -> &Stmt {
        &self.stmts[id.0 as usize]
    }
}

impl std::ops::Index<DeclId> for Hir {
    type Output = Decl;

    fn index(&self, id: DeclId) -> &Decl {
        &self.decls[id.0 as usize]
    }
}

#[derive(Debug, Clone, Default)]
pub(super) struct Macros {
    pub wraps: Vec<MacroWrap>,
}

impl Macros {
    pub(super) fn values(&self) -> impl DoubleEndedIterator<Item = MacroExpansionId> + '_ {
        self.wraps.iter().filter_map(|wrap| match *wrap {
            MacroWrap::Value(expansion) => Some(expansion),
            MacroWrap::Argument { .. } => None,
        })
    }

    pub(super) fn has_values(&self) -> bool {
        self.values().next().is_some()
    }

    pub(super) fn has_holes(&self) -> bool {
        self.wraps
            .iter()
            .any(|wrap| matches!(wrap, MacroWrap::Argument { .. }))
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(super) enum Category {
    RValue,
    LValue,
}

pub(super) struct Expr {
    pub ty: QualType,
    pub category: Category,
    pub site: Site,
    pub macros: Option<Box<Macros>>,
    pub kind: ExprKind,
}

impl Expr {
    pub(super) fn has_macro_values(&self) -> bool {
        self.macros.as_deref().is_some_and(Macros::has_values)
    }

    pub(super) fn has_macro_holes(&self) -> bool {
        self.macros.as_deref().is_some_and(Macros::has_holes)
    }

    pub(super) fn macro_wraps(&self) -> &[MacroWrap] {
        self.macros
            .as_deref()
            .map_or(&[], |macros| macros.wraps.as_slice())
    }
}

pub(super) struct Constant {
    pub value: Operand,
    pub spelling: Option<LiteralSpelling>,
    pub x87_extended: Option<u128>,
}

pub(super) struct Layout {
    pub value: ValueKind,
    pub annotation: Option<(&'static str, String)>,
}

pub(super) struct BuiltinExpr {
    pub builtin: Builtin,
    pub arguments: Vec<ExprId>,
}

pub(super) struct PendingCompoundLiteral {
    pub evaluations: Vec<TypeEvaluation>,
    pub plan: super::initializer::RecordedPlan,
}

pub(super) struct OffsetOf {
    pub offset: u64,
    pub detail: String,
    pub runtime_indices: Vec<(ExprId, u64)>,
}

pub(super) struct StatementExpression {
    pub body: Result<StatementBody, ResolveError>,
    pub result: Option<ExprId>,
}

pub(super) struct BlockLiteral {
    pub signature: QualType,
    pub outer: Vec<BindingId>,
    pub body: Result<Arc<BlockBody>, ResolveError>,
}

pub(super) struct LibraryAssert {
    pub assert: Assert,
    pub expansion: ExprId,
}

pub(super) struct DiscardedAssert {
    pub assert: Option<Assert>,
    pub expansion: ExprId,
}

pub(super) struct LibraryCall {
    pub function: BindingId,
    pub signature: QualType,
    pub returned: QualType,
    pub arguments: Vec<ExprId>,
    pub expansion: ExprId,
}

#[derive(Clone)]
pub(super) struct StatementBody {
    pub leading: Vec<StmtId>,
    pub labels: Option<StmtId>,
    pub trailing: Vec<StmtId>,
}

#[derive(Clone)]
pub(super) struct CompoundLiteral {
    pub evaluations: Vec<TypeEvaluation>,
    pub register: bool,
    pub storage: StorageDuration,
    pub alignment: Option<u64>,
    pub plan: super::initializer::RecordedPlan,
}

pub(super) enum ExprKind {
    Var(BindingId),
    Function(BindingId),
    Constant(Box<Constant>),
    Null,
    StringLiteral(Vec<u32>),
    PredefinedName(Vec<u32>),
    Convert {
        step: Step,
        operand: ExprId,
    },
    Load(ExprId),
    Decay(ExprId),
    Unary {
        op: UnaryArith,
        operand: ExprId,
    },
    Not(ExprId),
    Binary {
        op: BinaryOp,
        left: ExprId,
        right: ExprId,
    },
    Assign {
        target: ExprId,
        value: ExprId,
        stored_bits: Option<u32>,
    },
    Update(Box<Update>),
    Conditional {
        condition: ExprId,
        then_value: Option<ExprId>,
        shared: Vec<Step>,
        else_value: ExprId,
    },
    Comma {
        left: ExprId,
        right: ExprId,
    },
    Call {
        callee: Callee,
        arguments: Vec<ExprId>,
        signature: QualType,
    },
    Builtin(Box<BuiltinExpr>),
    Deref(ExprId),
    AddressOf(ExprId),
    LvalueCast {
        source: ExprId,
        read: Vec<Step>,
    },
    Field {
        base: ExprId,
        path: Vec<usize>,
        bit_width: Option<u32>,
    },
    Offset {
        pointer: ExprId,
        index: ExprId,
        index_first: bool,
        negate: bool,
        subscript: bool,
    },
    VectorElement {
        vector: ExprId,
        lane: ExprId,
    },
    Swizzle {
        vector: ExprId,
        lanes: Vec<Option<u32>>,
    },
    Cast {
        operand: ExprId,
        evaluations: Vec<TypeEvaluation>,
    },
    UnionCast {
        member: usize,
        operand: ExprId,
        evaluations: Vec<TypeEvaluation>,
    },
    PendingCompoundLiteral(Box<PendingCompoundLiteral>),
    CompoundLiteral(Box<CompoundLiteral>),
    Layout(Box<Layout>),
    VlaSize {
        of: QualType,
        measure: Measure,
        operand: Option<ExprId>,
        evaluations: Vec<TypeEvaluation>,
    },
    OffsetOf(Box<OffsetOf>),
    VaArg {
        list: ExprId,
        convention: VaConvention,
        evaluations: Vec<TypeEvaluation>,
    },
    BitCast(ExprId),
    ConvertVector {
        operand: ExprId,
    },
    LabelAddress(BindingId),
    StatementExpression(Box<StatementExpression>),
    BlockLiteral(Box<BlockLiteral>),
    LibraryAssert(Box<LibraryAssert>),
    DiscardedAssert(Box<DiscardedAssert>),
    LibraryCall(Box<LibraryCall>),
}

#[derive(Clone)]
pub(super) struct Assert {
    pub condition: Option<ExprId>,
    pub message: Option<String>,
    pub spelling: String,
    pub debug_only: bool,
}

pub(super) struct Update {
    pub op: BinaryOp,
    pub target: ExprId,
    pub value: Option<ExprId>,
    pub old: Vec<Step>,
    pub right: Vec<Step>,
    pub computation: QualType,
    pub back: Step,
    pub postfix: bool,
    pub stored_bits: Option<u32>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(super) enum UnaryArith {
    Plus,
    Minus,
    BitNot,
    Real,
    Imag,
}

#[derive(Clone, Copy)]
pub(super) enum Callee {
    Direct(BindingId),
    Indirect(ExprId),
}

#[derive(Clone)]
pub(super) enum Builtin {
    Clang {
        builtin: &'static ClangBuiltin,
        signature: Option<QualType>,
        declaration: Option<BindingId>,
        fold: Option<BuiltinFold>,
        literal: Option<StringLiteral>,
    },
    Custom {
        custom: CustomBuiltin,
        name: &'static str,
    },
    Fact {
        fact: FactCall,
        name: &'static str,
    },
    Atomic {
        builtin: AtomicBuiltin,
        metadata: Vec<(String, String)>,
    },
    Va {
        builtin: VaBuiltin,
        microsoft: bool,
    },
    SourceLocation {
        builtin: SourceLocationBuiltin,
        callee: Site,
    },
    ConstantP {
        comma: bool,
        constant: bool,
    },
}

impl Builtin {
    pub fn initializer_fold_name(&self, arity: usize) -> Option<&'static str> {
        match self {
            Self::Clang {
                builtin,
                fold: Some(BuiltinFold::Bit(_) | BuiltinFold::Constant(_)),
                ..
            } => Some(builtin.name),
            Self::Fact {
                fact: FactCall::Shuffle { .. },
                name,
            } if arity > 2 => Some(name),
            _ => None,
        }
    }
}

#[derive(Clone, Copy)]
pub(super) enum BuiltinFold {
    Bit(BitBuiltin),
    Constant(ConstantBuiltin),
    NonLiteralString,
}

#[derive(Clone)]
pub(super) enum FactCall {
    CfString(Option<StringLiteral>),
    ObjectSize {
        dynamic: bool,
        kind: u8,
        counted: Option<CountedArgument>,
    },
    CountedByRef(Option<CountedArgument>),
    Shuffle {
        ty: QualType,
        lanes: Option<Lanes>,
    },
}

#[derive(Clone)]
pub(super) struct CountedArgument {
    pub member: ExprId,
    pub base: ExprId,
    pub index: Option<ExprId>,
    pub counter: Vec<usize>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(super) enum Measure {
    Size,
    Count,
}

#[derive(Clone)]
pub(super) struct Extent {
    pub binding: BindingId,
    pub size: ExprId,
}

// what a type name evaluates, in order: a variably modified typeof operand is kept only if it has effects
#[derive(Clone)]
pub(super) enum TypeEvaluation {
    Extent(Extent),
    Operand(ExprId),
}

pub(super) struct InitializerPlan {
    pub writes: Vec<Write>,
}

pub(super) struct Write {
    pub path: Vec<(AggregateTarget, QualType)>,
    pub value: Planned,
}

pub(super) enum Planned {
    Element(ExprId),
    CodeUnits { literal: ExprId, c: QualType },
    Braced(QualType),
    Open(QualType),
    Complex { c: QualType, parts: [ExprId; 2] },
}

#[derive(Clone, Default)]
pub(super) struct CheckedStatements {
    pub local_types: std::ops::Range<usize>,
    pub ids: Vec<StmtId>,
    pub error: Option<Box<ResolveError>>,
}

pub(super) struct FunctionBody {
    pub header: Arc<FunctionHeader>,
    pub statements: CheckedStatements,
    pub nested: Vec<NestedScope>,
}

pub(super) struct NestedScope {
    pub id: BindingId,
    pub range: std::ops::Range<u32>,
    pub references: Vec<BindingId>,
}

pub(super) struct Stmt {
    pub site: Site,
    pub kind: StmtKind,
}

#[derive(Clone)]
pub(super) enum StmtKind {
    Declaration(Arc<DeclGroup>),
    NestedFunction {
        header: Arc<FunctionHeader>,
        body: CheckedStatements,
    },
    Comment(crate::ir::Comment),
    Pragma(Box<crate::ast::PragmaKind>, super::pragmas::PragmaPlacement),
    Fallthrough,
    Null,
    Expr(ExprId),
    Return(Option<ExprId>),
    Compound(Vec<StmtId>),
    MacroRegion {
        expansion: MacroExpansionId,
        statements: Vec<StmtId>,
    },
    If {
        condition: ExprId,
        then_branch: Vec<StmtId>,
        else_branch: Option<Vec<StmtId>>,
    },
    While {
        id: BindingId,
        condition: ExprId,
        body: Vec<StmtId>,
    },
    DoWhile {
        id: BindingId,
        body: Vec<StmtId>,
        condition: ExprId,
    },
    For {
        id: BindingId,
        init: Vec<StmtId>,
        condition: Option<ExprId>,
        increment: Option<ExprId>,
        body: Vec<StmtId>,
    },
    Switch {
        id: BindingId,
        discriminant: ExprId,
        body: Vec<StmtId>,
    },
    Case {
        switch: BindingId,
        start: ExprId,
        end: Option<ExprId>,
        body: Vec<StmtId>,
    },
    Default {
        switch: BindingId,
        body: Vec<StmtId>,
    },
    Break(BindingId),
    Continue(BindingId),
    Label {
        label: BindingId,
        name: String,
        body: Vec<StmtId>,
    },
    Goto(BindingId),
    ComputedGoto(ExprId),
    Asm(Box<AsmStatement>),
    MsAsm(Box<MsAsmStatement>),
    SehTry {
        leave: BindingId,
        body: Vec<StmtId>,
        handler: SehHandler,
    },
    SehLeave(BindingId),
    Defer(Vec<StmtId>),
    Omp(Box<OmpStatement>),
}

#[derive(Clone)]
pub(super) enum SehHandler {
    Except { filter: ExprId, body: Vec<StmtId> },
    Finally(Vec<StmtId>),
}

#[derive(Clone)]
pub(super) struct OmpStatement {
    pub shape: OmpShape,
    pub private: Vec<OmpPrivateVariable>,
    pub body: Vec<StmtId>,
}

#[derive(Clone)]
pub(super) enum OmpShape {
    Parallel(OmpParallelClauses),
    For(OmpLoopNest),
    ParallelFor(OmpParallelClauses, OmpLoopNest),
}

#[derive(Clone)]
pub(super) struct OmpParallelClauses {
    pub num_threads: Option<ExprId>,
    pub condition: Option<ExprId>,
    pub outer: Vec<BindingId>,
}

#[derive(Clone)]
pub(super) struct OmpPrivateVariable {
    pub original: BindingId,
    pub copy: BindingId,
    pub name: String,
    pub ty: QualType,
    pub firstprivate: bool,
}

#[derive(Clone)]
pub(super) struct OmpLoopNest {
    pub id: BindingId,
    pub schedule: Option<OmpScheduleClause>,
    pub nowait: bool,
    pub loops: Vec<OmpCanonicalLoop>,
}

#[derive(Clone)]
pub(super) enum OmpLoopStart {
    Declared(Vec<StmtId>),
    Assigned(ExprId),
}

#[derive(Clone)]
pub(super) struct OmpScheduleClause {
    pub kind: OmpScheduleKind,
    pub modifier: Option<OmpScheduleModifier>,
    pub chunk: Option<ExprId>,
}

#[derive(Clone)]
pub(super) struct OmpCanonicalLoop {
    pub site: Site,
    pub variable: BindingId,
    pub name: String,
    pub ty: QualType,
    pub start: OmpLoopStart,
    pub compare: CompareOp,
    pub upper: ExprId,
    pub step: Option<ExprId>,
    pub step_type: QualType,
    pub decrement: bool,
}

#[derive(Clone)]
pub(super) struct AsmStatement {
    pub template: String,
    pub volatile: bool,
    pub inline: bool,
    pub goto: bool,
    pub basic: bool,
    pub pieces: Vec<AsmPiece>,
    pub outputs: Vec<AsmOutput>,
    pub inputs: Vec<AsmInput>,
    pub clobbers: Vec<AsmClobber>,
    pub labels: Vec<BindingId>,
}

#[derive(Clone)]
pub(super) struct AsmOutput {
    pub name: Option<String>,
    pub constraint: AsmConstraint,
    pub read_write: bool,
    pub early_clobber: bool,
    pub place: ExprId,
}

#[derive(Clone)]
pub(super) struct AsmInput {
    pub name: Option<String>,
    pub constraint: AsmConstraint,
    pub tied_output: Option<usize>,
    pub operand: AsmInputOperand,
}

#[derive(Clone)]
pub(super) enum AsmInputOperand {
    Value(ExprId),
    Memory {
        place: ExprId,
        value: Result<ExprId, ResolveError>,
        read: QualType,
    },
}

#[derive(Clone)]
pub(super) struct MsAsmStatement {
    pub instructions: Vec<Span<MsAsmInstruction>>,
    pub names: HashMap<NodeId, Result<MsAsmName, ResolveError>>,
    pub fallback_members: HashMap<String, Result<(crate::ir::Type, u64), ResolveError>>,
    pub labels: HashMap<NodeId, BindingId>,
}

#[derive(Clone)]
pub(super) enum MsAsmName {
    CLabel(BindingId),
    Object(ExprId),
    Function(BindingId),
    Constant(i64),
    Type(QualType),
}

pub(super) type CheckedGroup = Result<Arc<DeclGroup>, ResolveError>;

pub(super) struct Item {
    pub node: NodeId,
    pub site: Site,
    pub kind: ItemKind,
    pub comment: Option<crate::ir::Comment>,
    pub defines: Option<String>,
    pub forward_tag: Option<String>,
    pub diagnostics: Vec<super::SemaError>,
}

pub(super) enum ItemKind {
    Empty,
    Pragma(Box<crate::ast::PragmaKind>),
    Asm(Result<AsmStatement, ResolveError>),
    Declaration(CheckedGroup),
    Function(Result<FunctionBody, ResolveError>),
}

pub(super) struct DeclGroup {
    pub site: Site,
    pub storage: crate::ast::StorageClass,
    pub tag: Option<crate::ir::TypeId>,
    pub tag_definition: Option<Site>,
    pub evaluations: Vec<TypeEvaluation>,
    pub declarators: Vec<DeclId>,
}

pub(super) struct Decl {
    pub site: Site,
    pub name: Option<String>,
    pub evaluations: Vec<TypeEvaluation>,
    pub kind: Result<DeclKind, ResolveError>,
}

pub(super) struct ObjectDecl {
    pub binding: BindingId,
    pub ty: QualType,
    pub merged: QualType,
    pub properties: ObjectProperties,
    pub initializer: ObjectInitializer,
}

pub(super) enum ObjectInitializer {
    None,
    ZeroFill,
    Plan(std::rc::Rc<InitializerPlan>),
}

pub(super) struct ObjectProperties {
    pub is_register: bool,
    pub is_extern: bool,
    pub constexpr: bool,
    pub byref: bool,
    pub storage: StorageDuration,
    pub linkage: Option<Linkage>,
    pub definition: bool,
    pub symbol: SymbolAttributes,
    pub request: super::entity::ObjectRequest,
    pub metadata: Option<(String, String)>,
    pub bare_weakref: bool,
    pub cleanup: Option<BindingId>,
    pub register: Option<crate::ir::AsmRegister>,
    pub auto_init: Option<crate::ir::AutoInit>,
}

pub(super) enum DeclKind {
    Function(Arc<FunctionDeclaration>),
    Object(Arc<ObjectDecl>),
    Typedef {
        alias: crate::ir::TypeId,
        ty: QualType,
    },
}

pub(super) struct BlockBody {
    pub parameters: Parameters,
    pub statements: Vec<StmtId>,
}

pub(super) struct FunctionHeader {
    pub declaration: NodeId,
    pub redeclared: QualType,
    pub binding: BindingId,
    pub name: String,
    pub ty: QualType,
    pub storage: crate::ast::StorageClass,
    pub facts: FunctionFacts,
    pub linkage: Linkage,
    pub symbol: SymbolAttributes,
    pub parameters: Parameters,
}

pub(super) struct FunctionDeclaration {
    pub node: NodeId,
    pub redeclared: QualType,
    pub binding: BindingId,
    pub ty: QualType,
    pub parameters: Option<Arc<Parameters>>,
    pub declared: Option<DeclaredFunction>,
}

pub(super) struct DeclaredFunction {
    pub linkage: Linkage,
    pub symbol: SymbolAttributes,
    pub bare_weakref: bool,
    pub facts: FunctionFacts,
}

pub(super) struct FunctionFacts {
    pub inline: bool,
    pub noreturn: bool,
    pub declared_extern: bool,
    pub alignment: Option<u64>,
    pub deallocators: Vec<(Deallocated, u32)>,
    pub attributes: Vec<FunctionAttribute>,
    pub new_rendered_attributes: Vec<String>,
    pub gcc_target: Option<String>,
}

pub(super) enum Deallocated {
    Function(BindingId),
    Builtin {
        site: Site,
        builtin: &'static super::builtins::ClangBuiltin,
        signature: QualType,
    },
}

pub(super) enum FunctionAttribute {
    GnuInline,
    Inlining(crate::ir::Inlining),
    NoReturn,
    Cold,
    Naked,
    Interrupt,
    Constructor(Option<i64>),
    Destructor(Option<i64>),
    Target(String),
    Sme(crate::ast::SmeAttribute),
    Memory(crate::ir::MemoryEffects),
}

pub(super) enum Parameters {
    Unprototyped,
    Prototype {
        forward: Vec<ForwardParameter>,
        fixed: Vec<ParameterDecl>,
        variadic: bool,
    },
}

pub(super) struct ForwardParameter {
    pub binding: BindingId,
    pub ty: QualType,
    pub array: crate::ast::ArrayDeclarator,
}

pub(super) struct ParameterDecl {
    pub site: Site,
    pub comments: Vec<Span<crate::ast::CommentGroup>>,
    pub evaluations: Vec<TypeEvaluation>,
    pub binding: Option<BindingId>,
    pub name: Option<String>,
    pub ty: QualType,
    pub array: crate::ast::ArrayDeclarator,
    pub register: bool,
    pub alignment: Option<u64>,
    pub promoted: Option<PromotedParameter>,
    pub metadata: Option<(String, String)>,
}

pub(super) struct PromotedParameter {
    pub ty: QualType,
    pub steps: Vec<Step>,
}
