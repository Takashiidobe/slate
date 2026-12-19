use super::atomic::AtomicBuiltin;
use super::builtins::{ClangBuiltin, CustomBuiltin};
use super::ctype::QualType;
use super::expression::{SourceLocationBuiltin, VaBuiltin};
use super::numeric::ResolveError;
use super::operand::Operand;
use super::pragmas::FloatingRegion;
use super::typer::{Lanes, Slot, Step};
use crate::ast::{MacroExpansionId, Span};
use crate::const_expr::{BinaryOp, StringLiteral};
use crate::ir::MacroWrap;
use crate::ir::{
    AggregateTarget, BindingId, Linkage, LiteralSpelling, StorageDuration, SymbolAttributes,
    VaConvention, ValueKind,
};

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

    pub(super) fn expansion_of(&self, id: ExprId) -> ExprId {
        match self[id].kind {
            ExprKind::LibraryAssert { expansion, .. }
            | ExprKind::DiscardedAssert { expansion, .. }
            | ExprKind::LibraryCall { expansion, .. } => expansion,
            _ => id,
        }
    }

    pub(super) fn slot_steps(&self, owner: ExprId, slot: Slot) -> Option<Vec<Step>> {
        let owner = self.expansion_of(owner);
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
            (ExprKind::Deref(inner), Slot::Left | Slot::Right)
                if matches!(self[*inner].kind, ExprKind::Offset { .. }) =>
            {
                return self.slot_steps(*inner, slot);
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
        match &self[self.expansion_of(call)].kind {
            ExprKind::Call { arguments, .. } | ExprKind::Builtin { arguments, .. } => {
                arguments.get(index).copied()
            }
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
    pub site: Span<()>,
    pub macros: Macros,
    pub kind: ExprKind,
}

pub(super) enum ExprKind {
    Ast,
    Var(BindingId),
    Function(BindingId),
    Constant {
        value: Operand,
        spelling: Option<LiteralSpelling>,
        x87_extended: Option<u128>,
    },
    Null,
    StringLiteral(Vec<u32>),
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
    Update(Update),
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
    Builtin {
        builtin: BuiltinCallee,
        arguments: Vec<ExprId>,
        signature: Option<QualType>,
        facts: BuiltinFacts,
    },
    Deref(ExprId),
    AddressOf(ExprId),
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
    CompoundLiteral {
        storage: StorageDuration,
        initializer: Initializer,
        extents: Vec<Extent>,
    },
    Layout {
        value: ValueKind,
        annotation: Option<(&'static str, String)>,
    },
    VlaSize {
        of: QualType,
        measure: Measure,
        operand: Option<ExprId>,
        evaluations: Vec<TypeEvaluation>,
    },
    OffsetOf {
        offset: u64,
        detail: String,
        runtime_indices: Vec<(ExprId, u64)>,
    },
    VaArg {
        list: ExprId,
        convention: VaConvention,
        evaluations: Vec<TypeEvaluation>,
    },
    BitCast(ExprId),
    ConvertVector(ExprId),
    LabelAddress(BindingId),
    StatementExpression {
        statements: Vec<StmtId>,
        result: Option<ExprId>,
    },
    BlockLiteral {
        signature: QualType,
        captures: Vec<BindingId>,
        body: StmtId,
    },
    LibraryAssert {
        assert: Assert,
        expansion: ExprId,
    },
    DiscardedAssert {
        assert: Option<Assert>,
        expansion: ExprId,
    },
    LibraryCall {
        function: BindingId,
        arguments: Vec<ExprId>,
        expansion: ExprId,
    },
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

#[derive(Clone, Copy)]
pub(super) enum BuiltinCallee {
    Clang(&'static ClangBuiltin),
    Custom {
        custom: CustomBuiltin,
        name: &'static str,
    },
    Atomic(AtomicBuiltin),
    Va {
        builtin: VaBuiltin,
        microsoft: bool,
    },
    SourceLocation(SourceLocationBuiltin),
    ConstantP,
}

#[derive(Clone)]
pub(super) enum BuiltinFacts {
    None,
    Clang {
        declaration: Option<BindingId>,
        literal: Option<StringLiteral>,
    },
    CfString(Option<StringLiteral>),
    ObjectSize {
        kind: u8,
        counted: Option<CountedArgument>,
    },
    CountedByRef(Option<CountedArgument>),
    Shuffle {
        ty: QualType,
        lanes: Option<Lanes>,
    },
    ConstantP {
        comma: bool,
        constant: bool,
    },
    Atomic(Vec<(String, String)>),
    SourceLocation(Span<()>),
}

#[derive(Clone)]
pub(super) struct CountedArgument {
    pub member: ExprId,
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

pub(super) enum Initializer {
    Expr(ExprId),
    Plan(InitializerPlan),
}

pub(super) struct InitializerPlan {
    pub ty: QualType,
    pub writes: Vec<Write>,
}

pub(super) struct Write {
    pub path: Vec<(AggregateTarget, QualType)>,
    pub value: Planned,
}

pub(super) enum Planned {
    Element(ExprId),
    CodeUnits(ExprId),
    Braced(QualType),
    Open(QualType),
    Complex { parts: [ExprId; 2] },
}

pub(super) struct Stmt {
    pub site: Span<()>,
    pub macros: Macros,
    pub kind: StmtKind,
}

pub(super) enum StmtKind {
    Null,
    Expr(ExprId),
    Decl(Vec<DeclId>),
    Return(Option<ExprId>),
    Compound {
        floating: FloatingRegion,
        statements: Vec<StmtId>,
    },
    If {
        condition: ExprId,
        then_branch: StmtId,
        else_branch: Option<StmtId>,
    },
    While {
        condition: ExprId,
        body: StmtId,
    },
    DoWhile {
        body: StmtId,
        condition: ExprId,
    },
    For {
        init: Option<StmtId>,
        condition: Option<ExprId>,
        increment: Option<ExprId>,
        body: StmtId,
    },
    Switch {
        discriminant: ExprId,
        body: StmtId,
    },
    Case {
        low: Operand,
        high: Option<Operand>,
        body: StmtId,
    },
    Default(StmtId),
    Label {
        label: BindingId,
        body: StmtId,
    },
    Goto(BindingId),
    ComputedGoto(ExprId),
    Break(StmtId),
    Continue(StmtId),
}

pub(super) struct Decl {
    pub site: Span<()>,
    pub binding: BindingId,
    pub kind: DeclKind,
}

pub(super) enum DeclKind {
    Object {
        ty: QualType,
        storage: StorageDuration,
        linkage: Option<Linkage>,
        symbol: SymbolAttributes,
        extents: Vec<Extent>,
        initializer: Option<Initializer>,
    },
    Function {
        ty: QualType,
        linkage: Linkage,
        symbol: SymbolAttributes,
        parameters: Vec<Parameter>,
        body: Option<StmtId>,
    },
    Typedef {
        ty: QualType,
        extents: Vec<Extent>,
    },
}

pub(super) struct Parameter {
    pub binding: BindingId,
    pub ty: QualType,
    pub promoted: Option<QualType>,
}
