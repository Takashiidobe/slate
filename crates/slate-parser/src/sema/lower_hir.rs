use super::ctype::{CTypeKind, QualType};
use super::expression::{Lowerer, Projection, locate_conversions_at_cast, temporary_rooted};
use super::hir::{
    Assert, BuiltinCallee, BuiltinFacts, BuiltinFold, Callee as HirCallee, Category, ExprId,
    ExprKind as HirKind, Extent, Macros, Measure, TypeEvaluation, UnaryArith, Update,
};
use super::hir_build::rederived;
use super::numeric::ResolveError;
use super::operand::{Lvalue, Operand};
use super::typer::{Step, Typed};
use super::types::TypeResolver;
use crate::ast::{
    ArraySize, Declarator, Expr, ExprKind, GenericAssociation, GenericControl, GnuAsm, NodeId,
    OmpClause, SehHandler, Span, Stmt, StmtKind, TypeName, TypeOfOperand, TypeSpecifier,
};
use crate::const_expr::{BinaryOp, UnaryOp};
use crate::ir::*;
use foldhash::HashMap;

pub(super) struct BuiltinArg<'a> {
    ast: &'a AstIndex<'a>,
    id: ExprId,
    pub site: Span<()>,
}

#[derive(Default)]
pub(super) struct AstIndex<'a> {
    nodes: HashMap<ExprId, &'a Expr>,
}

impl<'a> AstIndex<'a> {
    fn find(&self, id: ExprId) -> Option<&'a Expr> {
        self.nodes.get(&id).copied()
    }

    fn get(&self, id: ExprId) -> Result<&'a Expr, ResolveError> {
        self.find(id).ok_or(ResolveError::Internal(
            "HIR node without its AST expression",
        ))
    }
}

pub(super) struct StatementIndex<'a> {
    pub(super) exprs: AstIndex<'a>,
    stmts: HashMap<NodeId, &'a Stmt>,
}

impl<'a> StatementIndex<'a> {
    pub(super) fn stmt(&self, node: NodeId) -> Result<&'a Stmt, ResolveError> {
        self.stmts.get(&node).copied().ok_or(ResolveError::Internal(
            "HIR statement without its AST statement",
        ))
    }
}

fn statement_roots<'a>(
    stmt: &'a Stmt,
    stmts: &mut HashMap<NodeId, &'a Stmt>,
    exprs: &mut Vec<&'a Expr>,
) {
    stmts.insert(stmt.id, stmt);
    let mut children: Vec<&'a Stmt> = Vec::new();
    match &stmt.value {
        StmtKind::Expr(e) | StmtKind::Return(e) | StmtKind::ComputedGoto(e) => exprs.push(e),
        StmtKind::Block(body) => children.extend(body),
        StmtKind::If {
            condition,
            then_branch,
            else_branch,
        } => {
            exprs.push(condition);
            children.push(then_branch);
            children.extend(else_branch.as_deref());
        }
        StmtKind::IfDeclaration {
            condition,
            then_branch,
            else_branch,
            ..
        } => {
            exprs.extend(condition);
            children.push(then_branch);
            children.extend(else_branch.as_deref());
        }
        StmtKind::Switch { discriminant, body } => {
            exprs.push(discriminant);
            children.push(body);
        }
        StmtKind::SwitchDeclaration {
            discriminant, body, ..
        } => {
            exprs.extend(discriminant);
            children.push(body);
        }
        StmtKind::While { condition, body } | StmtKind::DoWhile { body, condition } => {
            exprs.push(condition);
            children.push(body);
        }
        StmtKind::For {
            init,
            condition,
            increment,
            body,
        } => {
            children.extend(init.as_deref());
            exprs.extend(condition.iter().chain(increment));
            children.push(body);
        }
        StmtKind::Labeled { body, .. }
        | StmtKind::SwitchLabel { body, .. }
        | StmtKind::Attributed { body, .. }
        | StmtKind::Defer(body) => children.push(body),
        StmtKind::Omp { directive, body } => {
            for clause in &directive.value.clauses {
                match &clause.value {
                    OmpClause::NumThreads(value) | OmpClause::If(value) => exprs.push(value),
                    OmpClause::Schedule(schedule) => exprs.extend(&schedule.chunk),
                    _ => {}
                }
            }
            children.push(body);
        }
        StmtKind::Asm(GnuAsm {
            operands: Some(operands),
            ..
        }) => exprs.extend(
            operands
                .outputs
                .iter()
                .chain(&operands.inputs)
                .map(|operand| &operand.expr),
        ),
        StmtKind::SehTry { body, handler } => {
            children.push(body);
            match handler {
                SehHandler::Except { filter, body } => {
                    exprs.push(filter);
                    children.push(body);
                }
                SehHandler::Finally(body) => children.push(body),
            }
        }
        StmtKind::Comment(_)
        | StmtKind::Null
        | StmtKind::ReturnVoid
        | StmtKind::Decl(_)
        | StmtKind::StaticAssert(_)
        | StmtKind::Attribute(_)
        | StmtKind::LocalLabelDecl(_)
        | StmtKind::Asm(GnuAsm { operands: None, .. })
        | StmtKind::MsAsm(_)
        | StmtKind::Goto(_)
        | StmtKind::NestedFunction(_)
        | StmtKind::Pragma(_)
        | StmtKind::Break
        | StmtKind::Continue
        | StmtKind::NamedBreak(_)
        | StmtKind::NamedContinue(_)
        | StmtKind::SehLeave => {}
    }
    for child in children {
        statement_roots(child, stmts, exprs);
    }
}

impl TypeResolver {
    pub(super) fn statement_index<'a>(&self, body: &'a [Stmt]) -> StatementIndex<'a> {
        let mut stmts = HashMap::default();
        let mut exprs = Vec::new();
        for stmt in body {
            statement_roots(stmt, &mut stmts, &mut exprs);
        }
        StatementIndex {
            exprs: self.ast_index(exprs),
            stmts,
        }
    }

    fn ast_index<'a>(&self, roots: impl IntoIterator<Item = &'a Expr>) -> AstIndex<'a> {
        let mut nodes = HashMap::default();
        let mut pending: Vec<&'a Expr> = roots.into_iter().collect();
        while let Some(e) = pending.pop() {
            if let Some(&id) = self.hir_ids.get(&e.id) {
                nodes.insert(id, e);
            }
            match &e.value {
                ExprKind::Paren(value)
                | ExprKind::SizeOfExpr(value)
                | ExprKind::AlignOfExpr(value, _)
                | ExprKind::CountOfExpr(value)
                | ExprKind::Unary { operand: value, .. }
                | ExprKind::Postfix { operand: value, .. }
                | ExprKind::Member { base: value, .. }
                | ExprKind::BitCast { value, .. }
                | ExprKind::ConvertVector { value, .. }
                | ExprKind::OffsetOf { member: value, .. } => pending.push(value),
                ExprKind::Cast { value, ty } | ExprKind::VaArg { list: value, ty } => {
                    pending.push(value);
                    type_name_expressions(ty, &mut pending);
                }
                ExprKind::SizeOfType { ty } | ExprKind::CountOfType { ty } => {
                    type_name_expressions(ty, &mut pending);
                }
                ExprKind::Binary { left, right, .. }
                | ExprKind::Assign {
                    target: left,
                    value: right,
                    ..
                }
                | ExprKind::Comma { left, right }
                | ExprKind::Index {
                    base: left,
                    index: right,
                } => pending.extend([left, right]),
                ExprKind::Conditional {
                    condition,
                    then_value,
                    else_value,
                } => {
                    pending.push(condition);
                    pending.extend(then_value.as_ref());
                    pending.push(else_value);
                }
                ExprKind::Call { callee, arguments } => {
                    pending.push(callee);
                    pending.extend(arguments);
                }
                ExprKind::Generic {
                    controlling,
                    associations,
                } => {
                    if let GenericControl::Expr(value) = controlling {
                        pending.push(value);
                    }
                    pending.extend(associations.iter().map(|association| match association {
                        GenericAssociation::Type { value, .. }
                        | GenericAssociation::Default(value) => value,
                    }));
                }
                ExprKind::StaticAssert(assertion) => pending.push(&assertion.condition),
                ExprKind::CompoundLiteral { .. }
                | ExprKind::StatementExpression(_)
                | ExprKind::Block(_)
                | ExprKind::Identifier(_)
                | ExprKind::IntegerLiteral(_)
                | ExprKind::FloatLiteral(_)
                | ExprKind::CharLiteral(_)
                | ExprKind::StringLiteral(_)
                | ExprKind::LabelAddress(_)
                | ExprKind::BoolLiteral(_)
                | ExprKind::NullPtrLiteral
                | ExprKind::AlignOf { .. }
                | ExprKind::MaxOf { .. }
                | ExprKind::MinOf { .. }
                | ExprKind::TypesCompatible { .. } => {}
            }
        }
        AstIndex { nodes }
    }
}

// extents and typeof operands can still hold Ast leaves (compound literals) until phase 5
fn type_name_expressions<'a>(ty: &'a TypeName, out: &mut Vec<&'a Expr>) {
    match &ty.specifiers.ty {
        TypeSpecifier::TypeOf(TypeOfOperand::Expression(operand))
        | TypeSpecifier::TypeOfUnqual(TypeOfOperand::Expression(operand)) => out.push(operand),
        TypeSpecifier::TypeOf(TypeOfOperand::Type(inner))
        | TypeSpecifier::TypeOfUnqual(TypeOfOperand::Type(inner)) => {
            type_name_expressions(inner, out);
        }
        _ => {}
    }
    let mut declarator = &ty.declarator;
    loop {
        declarator = match declarator {
            Declarator::Abstract | Declarator::Name(_) => return,
            Declarator::Grouped(inner)
            | Declarator::Attributed { inner, .. }
            | Declarator::Pointer { inner, .. }
            | Declarator::BlockPointer { inner, .. }
            | Declarator::Function { inner, .. } => inner,
            Declarator::Array { inner, size, .. } => {
                if let ArraySize::Expression(size) = size {
                    out.push(size);
                }
                inner
            }
        };
    }
}

fn arith_op(op: UnaryArith) -> UnaryOp {
    match op {
        UnaryArith::Plus => UnaryOp::Plus,
        UnaryArith::Minus => UnaryOp::Minus,
        UnaryArith::BitNot => UnaryOp::BitNot,
        UnaryArith::Real => UnaryOp::Real,
        UnaryArith::Imag => UnaryOp::Imag,
    }
}

impl Lowerer {
    pub(super) fn root(&mut self, e: &Expr) -> Result<Operand, ResolveError> {
        let id = self
            .types
            .operand_id(e, Vec::new())
            .map_err(|error| error.at(e.expansion))?;
        let ast = self.types.ast_index([e]);
        self.expr(&ast, id)
    }

    pub(super) fn expr(&mut self, ast: &AstIndex, id: ExprId) -> Result<Operand, ResolveError> {
        match self.types.hir[id].kind {
            HirKind::Convert { step, operand } => {
                let value = self.expr(ast, operand)?;
                return self.apply_steps(value, &[step]);
            }
            HirKind::Decay(operand) => return self.expr(ast, operand),
            HirKind::Load(operand) => {
                let object = &self.types.hir[operand];
                if object.category == Category::LValue && self.holes_whole_arguments(&object.macros)
                {
                    return self.read_argument_place(ast, operand);
                }
                return self.expr(ast, operand);
            }
            _ => {}
        }
        if self.is_binary_chain(id) {
            return self.binary_chain(ast, id);
        }
        let macros = self.types.hir[id].macros.clone();
        let enclosing_hole = self.macro_value_hole;
        if macros.has_holes() {
            self.macro_value_hole = Some(id);
        }
        let open = self.open_macros.len();
        self.open_macros.extend(macros.values().rev());
        let lowered = self.lower_node(ast, id);
        self.macro_value_hole = enclosing_hole;
        let expansion = self.types.hir[id].site.expansion;
        let lowered = lowered
            .map_err(|error| error.at(expansion))
            .and_then(|lowered| self.finish_node(id, lowered));
        for index in open..self.open_macros.len() {
            self.copy_macro_type_arguments(self.open_macros[index]);
        }
        self.open_macros.truncate(open);
        lowered.map(|lowered| self.macro_value_holes(&macros.wraps, lowered))
    }

    pub(super) fn place(&mut self, ast: &AstIndex, id: ExprId) -> Result<Lvalue, ResolveError> {
        let node = &self.types.hir[id];
        let (expansion, c) = (node.site.expansion, node.ty);
        if node.category != Category::LValue {
            return Err(ResolveError::Internal("place lowered for an rvalue").at(expansion));
        }
        let place = self
            .lower_place(ast, id)
            .map_err(|error| error.at(expansion))?;
        let place = self.macro_place_holes(id, place.place);
        Ok(Lvalue { c, place })
    }

    fn macro_place_holes(&mut self, id: ExprId, place: Place) -> Place {
        if self.macro_value_hole == Some(id) {
            return place;
        }
        let wraps = self.open_wraps(&self.types.hir[id].macros.wraps.clone(), false);
        if !wraps.is_empty() {
            self.module
                .macro_values
                .entry(place.id)
                .or_default()
                .extend(wraps);
        }
        place
    }

    fn macro_value_holes(&mut self, wraps: &[MacroWrap], lowered: Operand) -> Operand {
        let wraps = self.open_wraps(wraps, true);
        if !wraps.is_empty() {
            self.module
                .macro_values
                .entry(lowered.value.node.id)
                .or_default()
                .extend(wraps);
        }
        lowered
    }

    // a hole counts only inside an expansion opened by an enclosing node or an outer layer of this one
    fn open_wraps(&self, wraps: &[MacroWrap], values: bool) -> Vec<MacroWrap> {
        wraps
            .iter()
            .enumerate()
            .filter(|&(index, wrap)| match *wrap {
                MacroWrap::Value(_) => values,
                MacroWrap::Argument { expansion, .. } => {
                    self.open_macros.contains(&expansion)
                        || wraps[index + 1..].contains(&MacroWrap::Value(expansion))
                }
            })
            .map(|(_, wrap)| *wrap)
            .collect()
    }

    fn site(&self, id: ExprId) -> Span<()> {
        self.types.hir[id].site.clone()
    }

    fn field_bits(&self, id: ExprId) -> Option<u32> {
        match self.types.hir[id].kind {
            HirKind::Field { bit_width, .. } => bit_width,
            _ => None,
        }
    }

    fn typed_of(&self, id: ExprId) -> Typed {
        let node = &self.types.hir[id];
        Typed {
            c: node.ty,
            lvalue: node.category == Category::LValue,
            bits: self.field_bits(id),
            source_bits: match &node.kind {
                HirKind::Assign { stored_bits, .. }
                | HirKind::Update(Update { stored_bits, .. }) => *stored_bits,
                _ => None,
            },
        }
    }

    fn initializer_constant(&mut self, id: ExprId) -> Option<ValueKind> {
        if !self.in_constant_initializer {
            return None;
        }
        let foldable = match &self.types.hir[id].kind {
            HirKind::ConvertVector { .. }
            | HirKind::Builtin {
                facts:
                    BuiltinFacts::Clang {
                        fold: Some(BuiltinFold::Bit(_) | BuiltinFold::Constant(_)),
                        ..
                    },
                ..
            } => true,
            HirKind::Builtin {
                facts: BuiltinFacts::Shuffle { .. },
                arguments,
                ..
            } => arguments.len() > 2,
            _ => false,
        };
        if !foldable {
            return None;
        }
        let folded = self.types.fold(&self.context, id).ok()?;
        Some(folded.value.node.value)
    }

    fn rvalue_c(&mut self, id: ExprId) -> QualType {
        let typed = self.typed_of(id);
        self.types.rvalue_type(typed)
    }

    fn finish_node(&mut self, id: ExprId, lowered: Operand) -> Result<Operand, ResolveError> {
        let typed = self.typed_of(id);
        let c = self.types.rvalue_type(typed);
        if typed.source_bits.is_some() {
            let expansion = self.types.hir[id].site.expansion;
            return self
                .types
                .arithmetic_conversion(&self.context, lowered, c, ConversionReason::Promotion)
                .map_err(|error| error.at(expansion));
        }
        let finished = Operand { c, ..lowered };
        self.types.record_operand_c_type(&finished);
        Ok(finished)
    }

    pub(super) fn unconverted(&self, mut id: ExprId) -> (ExprId, Vec<Step>) {
        let mut steps = Vec::new();
        while let HirKind::Convert { step, operand } = self.types.hir[id].kind {
            steps.push(step);
            id = operand;
        }
        steps.reverse();
        (id, steps)
    }

    fn expr_unconverted(
        &mut self,
        ast: &AstIndex,
        id: ExprId,
    ) -> Result<(Operand, Vec<Step>), ResolveError> {
        let (base, steps) = self.unconverted(id);
        Ok((self.expr(ast, base)?, steps))
    }

    fn is_binary_chain(&self, id: ExprId) -> bool {
        let node = &self.types.hir[id];
        matches!(node.kind, HirKind::Binary { left, .. }
            if matches!(self.types.hir[self.unconverted(left).0].kind, HirKind::Binary { .. }))
            && !node.macros.has_values()
    }

    fn binary_chain(&mut self, ast: &AstIndex, id: ExprId) -> Result<Operand, ResolveError> {
        let mut spine = Vec::new();
        let mut node = id;
        while let HirKind::Binary { op, left, right } = self.types.hir[node].kind {
            if !spine.is_empty() && self.types.hir[node].macros.has_values() {
                break;
            }
            let (left, left_steps) = self.unconverted(left);
            spine.push((node, op, left_steps, right));
            node = left;
        }
        let mut accumulated = self.expr(ast, node)?;
        for (node, op, left_steps, right) in spine.into_iter().rev() {
            let expansion = self.types.hir[node].site.expansion;
            let lowered = self
                .expr_unconverted(ast, right)
                .and_then(|(right, right_steps)| {
                    self.binary_operands(
                        node,
                        op,
                        (accumulated, &left_steps),
                        (right, &right_steps),
                    )
                })
                .map_err(|error| error.at(expansion))?;
            let finished = self.finish_node(node, lowered)?;
            let wraps = self.types.hir[node].macros.wraps.clone();
            accumulated = self.macro_value_holes(&wraps, finished);
        }
        Ok(accumulated)
    }

    fn lower_node(&mut self, ast: &AstIndex, id: ExprId) -> Result<Operand, ResolveError> {
        let node = &self.types.hir[id];
        let library = matches!(
            node.kind,
            HirKind::LibraryAssert { .. }
                | HirKind::DiscardedAssert { .. }
                | HirKind::LibraryCall { .. }
        );
        if !library
            && (node.category == Category::LValue
                || matches!(
                    node.kind,
                    HirKind::Field { .. } | HirKind::Swizzle { .. } | HirKind::VectorElement { .. }
                ))
        {
            return match self.projection(ast, id)? {
                Projection::Place(place) => self.read_node(id, place),
                Projection::Value(value) => Ok(value),
            };
        }
        let site = self.site(id);
        match &self.types.hir[id].kind {
            HirKind::StatementExpression { body, result } => {
                let (body, result) = (body.clone()?, *result);
                let e = ast.get(id)?;
                let ExprKind::StatementExpression(source) = &e.value else {
                    return Err(ResolveError::Internal("expected statement expression"));
                };
                let index = self.types.statement_index(source);
                let (statements, value) = self.compound(|lower| {
                    let mut statements =
                        lower.hir_statements(&index, &body.leading, lower.return_type)?;
                    if let Some(label) = body.labels {
                        statements.extend(lower.hir_statements(
                            &index,
                            &[label],
                            lower.return_type,
                        )?);
                    }
                    let value = match result {
                        Some(result) => lower.expr(&index.exprs, result)?,
                        None => {
                            let c = lower.types.ctypes.qual(CTypeKind::Void);
                            lower.operand(&site, c, ValueKind::Void)
                        }
                    };
                    statements.extend(lower.hir_statements(
                        &index,
                        &body.trailing,
                        lower.return_type,
                    )?);
                    Ok((statements, value))
                })?;
                let ty = value.ty.clone();
                let result = self.context.peel_fast_x87_excess(value.value);
                let evaluation = self.value(
                    &site,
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
            HirKind::BlockLiteral {
                signature,
                body,
                outer,
            } => {
                let e = ast.get(id)?;
                let ExprKind::Block(block) = &e.value else {
                    return Err(ResolveError::Internal("expected block literal"));
                };
                self.block_literal(e, block, *signature, &body.clone()?, outer.clone())
            }
            HirKind::Builtin {
                builtin,
                arguments,
                signature,
                facts,
            } => {
                let (builtin, arguments, signature, facts) =
                    (*builtin, arguments.clone(), *signature, facts.clone());
                if let Some(constant) = self.initializer_constant(id) {
                    let name = match builtin {
                        BuiltinCallee::Clang(builtin) => builtin.name,
                        BuiltinCallee::Custom { name, .. } => name,
                        _ => return Err(ResolveError::Internal("folded builtin without a name")),
                    };
                    let c = self.types.hir[id].ty;
                    let value = self.operand(&site, c, constant);
                    self.module
                        .annotate(&value.node, [("c_builtin".into(), name.to_owned())]);
                    return Ok(value);
                }
                self.builtin_node(ast, id, &site, builtin, &arguments, signature, &facts)
            }
            HirKind::Constant {
                value,
                spelling,
                x87_extended,
            } => {
                let (value, spelling, bits) = (value.clone(), spelling.clone(), *x87_extended);
                if let Some(bits) = bits
                    && let Some(wide) = self.context.x87_literal(&site, bits, &value.value.ty)
                {
                    return Ok(Operand {
                        value: wide,
                        c: value.c,
                    });
                }
                let operand = Operand {
                    value: rederived(&site, &value.value),
                    c: value.c,
                };
                if let Some(spelling) = spelling {
                    self.types
                        .literal_spellings
                        .insert(operand.value.node.id, spelling);
                }
                self.types.record_c_type(&operand.value.node, operand.c);
                Ok(operand)
            }
            &HirKind::Enumerator(binding) => {
                let operand = self.types.enumerator(&site, binding)?;
                self.types.record_c_type(&operand.value.node, operand.c);
                Ok(operand)
            }
            HirKind::Null => {
                let c = self.rvalue_c(id);
                Ok(self.operand(&site, c, ValueKind::Null))
            }
            &HirKind::LabelAddress(label) => {
                let c = self.rvalue_c(id);
                Ok(self.operand(&site, c, ValueKind::LabelAddress(label)))
            }
            HirKind::Layout { value, annotation } => {
                let (value, annotation) = (value.clone(), annotation.clone());
                let c = self.rvalue_c(id);
                let operand = self.operand(&site, c, value);
                if let Some((key, detail)) = annotation {
                    self.module.annotate(&operand.node, [(key.into(), detail)]);
                }
                Ok(operand)
            }
            &HirKind::Unary { op, operand } => self.unary(ast, id, &site, op, operand),
            &HirKind::Not(operand) => {
                let value = self.expr(ast, operand)?;
                if matches!(value.ty, Type::Vector { .. }) {
                    let c = self.rvalue_c(id);
                    let value = self.vector_lanes_compare(&site, BinaryOp::Equal, value.value)?;
                    return Ok(Operand { value, c });
                }
                let value = self.enum_operand(value);
                let value = self.condition(value.value, None)?;
                Ok(self.truth(
                    &site,
                    ValueKind::Unary {
                        op: UnaryArithOp::Not,
                        operand: Box::new(value),
                        semantics: ArithSema::Exact,
                    },
                ))
            }
            &HirKind::Binary { op, left, right } => {
                let (left, left_steps) = self.expr_unconverted(ast, left)?;
                let (right, right_steps) = self.expr_unconverted(ast, right)?;
                self.binary_operands(id, op, (left, &left_steps), (right, &right_steps))
            }
            &HirKind::Offset {
                pointer,
                index,
                index_first,
                negate,
                subscript,
            } => {
                let (left, right) = if index_first {
                    (index, pointer)
                } else {
                    (pointer, index)
                };
                let left = if subscript {
                    self.subscript_base(ast, left)?
                } else {
                    self.expr(ast, left)?
                };
                let right = self.expr(ast, right)?;
                let (pointer, amount) = if index_first {
                    (right, left)
                } else {
                    (left, right)
                };
                let c = self.types.hir[id].ty;
                let element = self
                    .types
                    .ctypes
                    .pointee(pointer.c)
                    .ok_or(ResolveError::Internal("pointer offset of a non-pointer"))?;
                self.pointer_offset(&site, c, pointer, amount, element, negate)
            }
            &HirKind::Assign { target, value, .. } => {
                let value = self.expr(ast, value)?;
                let place = self.place(ast, target)?;
                self.types.require_modifiable_lvalue(place.c)?;
                if temporary_rooted(&place.place) {
                    return Err(ResolveError::Internal("expression is not assignable"));
                }
                let c = value.c;
                Ok(self.operand(
                    &site,
                    c,
                    ValueKind::Store {
                        ordering: place.implicit_ordering(),
                        place: place.place,
                        value: Box::new(value.value),
                    },
                ))
            }
            HirKind::Update(update) => {
                let update = Update {
                    old: update.old.clone(),
                    right: update.right.clone(),
                    ..*update
                };
                let rhs = match update.value {
                    Some(value) => self.expr(ast, value)?,
                    None => {
                        let c = self.types.ctypes.int();
                        self.operand(&site, c, ValueKind::Constant(Number::Integer(1u32.into())))
                    }
                };
                self.update(ast, &site, update, rhs)
            }
            &HirKind::Comma { left, right } => {
                let left = self.expr(ast, left)?;
                let right = self.expr(ast, right)?;
                let ty = right.value.ty.clone();
                let right_value = self.context.peel_x87_excess(right.value);
                let sequence = self.value(
                    &site,
                    right_value.ty.clone(),
                    ValueKind::Sequence {
                        left: Box::new(left.value),
                        right: Box::new(right_value),
                    },
                );
                Ok(Operand {
                    c: right.c,
                    value: self.context.narrow_x87_excess(sequence, ty)?,
                })
            }
            HirKind::Conditional {
                condition,
                then_value,
                shared,
                else_value,
                ..
            } => {
                let (condition, then_value, shared, else_value) =
                    (*condition, *then_value, shared.clone(), *else_value);
                self.conditional(ast, id, &site, condition, then_value, shared, else_value)
            }
            HirKind::Call {
                callee,
                arguments,
                signature,
            } => {
                let (callee, arguments, signature) = (*callee, arguments.clone(), *signature);
                self.call_node(ast, &site, callee, &arguments, signature)
            }
            HirKind::Cast {
                operand,
                evaluations,
            } => {
                let (operand, evaluations) = (*operand, evaluations.clone());
                let to = self.types.hir[id].ty;
                let (value, steps) = self.expr_unconverted(ast, operand)?;
                let cast = if self.types.ctypes.is_void(to) {
                    let value = self.apply_steps(value, &steps)?;
                    let end = self.value(&site, Type::Void, ValueKind::Void);
                    self.operand(
                        &site,
                        to,
                        ValueKind::Sequence {
                            left: Box::new(value.value),
                            right: Box::new(end),
                        },
                    )
                } else {
                    let source = value.value.node.id;
                    let mut cast = self.apply_steps(value, &steps)?;
                    locate_conversions_at_cast(&mut cast.value, source, &site);
                    cast
                };
                let extents = self.type_evaluations(ast, &evaluations)?;
                Ok(self.with_extents(&site, extents, cast))
            }
            HirKind::UnionCast {
                member,
                operand,
                evaluations,
            } => {
                let (member, operand, evaluations) = (*member, *operand, evaluations.clone());
                let to = self.types.hir[id].ty;
                let value = self.expr(ast, operand)?;
                let cast = self.operand(
                    &site,
                    to,
                    ValueKind::Aggregate {
                        members: vec![AggregateMember {
                            target: AggregateTarget::Field(member),
                            value: value.value,
                        }],
                        zero_fill: false,
                    },
                );
                let extents = self.type_evaluations(ast, &evaluations)?;
                Ok(self.with_extents(&site, extents, cast))
            }
            &HirKind::AddressOf(operand) => {
                let place = self.place(ast, operand)?;
                self.addressable(&place.place)?;
                let c = self.rvalue_c(id);
                Ok(self.operand(&site, c, ValueKind::AddressOf(place.place)))
            }
            HirKind::VlaSize {
                of,
                measure,
                operand,
                evaluations,
            } => {
                let (of, measure, operand) = (*of, *measure, *operand);
                let evaluations = evaluations.clone();
                self.vla_size(ast, &site, of, measure, operand, &evaluations)
            }
            HirKind::OffsetOf {
                offset,
                detail,
                runtime_indices,
            } => {
                let (offset, detail, runtime_indices) =
                    (*offset, detail.clone(), runtime_indices.clone());
                let offset = self.layout_constant(&site, offset, "offset_of", detail);
                runtime_indices
                    .into_iter()
                    .try_fold(offset, |offset, (index, size)| {
                        let index = self.expr(ast, index)?;
                        let index = self.types.arithmetic_conversion(
                            &self.context,
                            index,
                            offset.c,
                            ConversionReason::Explicit,
                        )?;
                        let size = self.operand(
                            &site,
                            offset.c,
                            ValueKind::Constant(Number::Integer(size.into())),
                        );
                        let (ty, kind) =
                            self.context
                                .emit_binary(BinaryOp::Mul, index.value, size.value)?;
                        let scaled = self.value(&site, ty, kind);
                        let (ty, kind) =
                            self.context
                                .emit_binary(BinaryOp::Add, offset.value, scaled)?;
                        Ok(Operand {
                            value: self.value(&site, ty, kind),
                            c: offset.c,
                        })
                    })
            }
            HirKind::VaArg {
                list,
                convention,
                evaluations,
            } => {
                let (list, convention, evaluations) = (*list, *convention, evaluations.clone());
                let list = self.place(ast, list)?;
                let extents = self.type_evaluations(ast, &evaluations)?;
                let resolved = self.types.hir[id].ty;
                let ty = self.types.object_type(resolved, "va_arg of void")?;
                self.types.storage(ty.clone())?;
                let passing = match convention {
                    VaConvention::Target => self.va_passing(&ty)?,
                    VaConvention::Win64 => VaPassing::Scalar,
                };
                let value = self.operand(
                    &site,
                    resolved,
                    ValueKind::VaArg {
                        list: list.place,
                        convention,
                        passing,
                    },
                );
                Ok(self.with_extents(&site, extents, value))
            }
            &HirKind::BitCast(operand) => {
                let resolved = self.types.hir[id].ty;
                let ty = self
                    .types
                    .layout(resolved)
                    .ok_or(ResolveError::Internal("bit cast to void"))?;
                if matches!(ty, Type::VariableArray { .. }) {
                    return Err(ResolveError::Internal(
                        "bit cast to a variable length array",
                    ));
                }
                let value = self.expr(ast, operand)?;
                if self.types.storage(ty.clone())?.size_bytes
                    != self.types.storage(value.ty.clone())?.size_bytes
                {
                    return Err(ResolveError::Internal(
                        "bit cast between types of different sizes",
                    ));
                }
                let cast = self.operand(
                    &site,
                    resolved,
                    ValueKind::Convert {
                        kind: ConversionKind::BitCast,
                        operand: Box::new(value.value),
                        reason: ConversionReason::Explicit,
                        semantics: ConversionSema::Exact,
                    },
                );
                if matches!(ty, Type::Array { .. }) {
                    let object = self.materialize(cast);
                    return self.read_node(id, object);
                }
                Ok(cast)
            }
            HirKind::ConvertVector { operand } => {
                let operand = *operand;
                let resolved = self.types.hir[id].ty;
                if let Some(constant) = self.initializer_constant(id) {
                    let c = self.rvalue_c(id);
                    return Ok(self.operand(&site, c, constant));
                }
                let value = self.expr(ast, operand)?;
                let (element, lanes) = self.vector_parts(value.c)?;
                let (target, target_lanes) = self.vector_parts(resolved)?;
                if lanes != target_lanes {
                    return Err(ResolveError::Internal(
                        "convertvector operands differ in lane count",
                    ));
                }
                let from = self.types.ir_type(element);
                let to = self.types.ir_type(target);
                let converted = self.context.elementwise_conversion(
                    value.value,
                    from,
                    to,
                    lanes,
                    ConversionReason::Explicit,
                )?;
                Ok(Operand {
                    value: converted,
                    c: resolved,
                })
            }
            HirKind::LibraryAssert { assert, .. } => {
                let assert = assert.clone();
                let source = self.types.library_asserts.at(ast.get(id)?.id);
                let condition = self.types.ast_index(source.iter().map(|s| s.condition()));
                self.library_assert(&condition, &site, assert)
            }
            HirKind::DiscardedAssert { assert, .. } => {
                let assert = assert.clone();
                let source = self
                    .types
                    .library_asserts
                    .discarded_at(ast.get(id)?.id)
                    .flatten();
                let condition = self.types.ast_index(source.iter().map(|s| s.condition()));
                let Some(assert) = assert else {
                    let void = self.types.ctypes.qual(CTypeKind::Void);
                    return Ok(self.operand(&site, void, ValueKind::Void));
                };
                let diagnostics = self.types.diagnostics.len();
                let lowered = self.library_assert(&condition, &site, assert);
                self.types.diagnostics.truncate(diagnostics);
                lowered
            }
            HirKind::LibraryCall {
                function,
                arguments,
                ..
            } => {
                let (function, arguments) = (*function, arguments.clone());
                let source = self.types.library_calls.at(ast.get(id)?.id);
                let ast = &self
                    .types
                    .ast_index(source.iter().flat_map(|call| call.arguments()));
                let signature = self
                    .types
                    .entities
                    .ty(&function)
                    .ok_or(ResolveError::Internal("library call without a declaration"))?;
                let (returned, ..) = self
                    .types
                    .ctypes
                    .function_parts(signature)
                    .ok_or(ResolveError::Internal("library call to a non-function"))?;
                let mut lowered = Vec::with_capacity(arguments.len());
                for argument in arguments {
                    lowered.push(self.expr(ast, argument)?.value);
                }
                let ty = self.types.ir_type(signature);
                self.lowered_call(
                    &site,
                    Callee::Direct(function),
                    signature,
                    (returned, ty, lowered),
                )
            }
            HirKind::Var(_)
            | HirKind::Function(_)
            | HirKind::StringLiteral(_)
            | HirKind::PredefinedName(_)
            | HirKind::Convert { .. }
            | HirKind::Load(_)
            | HirKind::Decay(_)
            | HirKind::Deref(_)
            | HirKind::LvalueCast { .. }
            | HirKind::Field { .. }
            | HirKind::VectorElement { .. }
            | HirKind::Swizzle { .. }
            | HirKind::CompoundLiteral(_) => Err(ResolveError::Internal(
                "HIR node lowered as the wrong category",
            )),
        }
    }

    fn library_assert(
        &mut self,
        ast: &AstIndex,
        site: &Span<()>,
        assert: Assert,
    ) -> Result<Operand, ResolveError> {
        let void = self.types.ctypes.qual(CTypeKind::Void);
        let kind = match assert.condition {
            Some(condition) => {
                let value = self.expr(ast, condition)?;
                ValueKind::Assert {
                    condition: Some(Box::new(self.condition(value.value, None)?)),
                    message: assert.message,
                    debug_only: assert.debug_only,
                }
            }
            None => ValueKind::Assert {
                condition: None,
                message: Some(
                    assert
                        .message
                        .unwrap_or_else(|| format!("assertion failed: {}", assert.spelling)),
                ),
                debug_only: assert.debug_only,
            },
        };
        Ok(self.operand(site, void, kind))
    }

    fn type_evaluations(
        &mut self,
        ast: &AstIndex,
        evaluations: &[TypeEvaluation],
    ) -> Result<Vec<(BindingId, Value)>, ResolveError> {
        let mut extents = Vec::with_capacity(evaluations.len());
        for evaluation in evaluations {
            match *evaluation {
                TypeEvaluation::Extent(Extent { binding, size }) => {
                    let count = self.expr(ast, size)?;
                    self.types.entities.declare(binding, count.c, false);
                    extents.push((binding, count.value));
                }
                TypeEvaluation::Operand(operand) => {
                    let value = self.expr(ast, operand)?;
                    if !super::effects::has_effects(&value.value) {
                        continue;
                    }
                    let binding = self.fresh();
                    self.types.entities.declare(binding, value.c, false);
                    extents.push((binding, value.value));
                }
            }
        }
        Ok(extents)
    }

    fn unary(
        &mut self,
        ast: &AstIndex,
        id: ExprId,
        site: &Span<()>,
        op: UnaryArith,
        operand: ExprId,
    ) -> Result<Operand, ResolveError> {
        match op {
            UnaryArith::Plus => {
                let value = self.expr(ast, operand)?;
                match value.ty {
                    Type::Bool
                    | Type::Numeric(_)
                    | Type::Complex(_)
                    | Type::Imaginary(_)
                    | Type::FixedPoint(_)
                    | Type::Vector { .. } => Ok(value),
                    _ => Err(ResolveError::Internal("non-numeric unary plus")),
                }
            }
            UnaryArith::Minus | UnaryArith::BitNot => {
                let value = self.expr(ast, operand)?;
                let (ty, kind) = self.context.emit_unary_arith(arith_op(op), value.value)?;
                Ok(Operand {
                    value: self.value(site, ty, kind),
                    c: value.c,
                })
            }
            UnaryArith::Real | UnaryArith::Imag => {
                let real = op == UnaryArith::Real;
                let (value, steps) = self.expr_unconverted(ast, operand)?;
                let Type::Complex(_) = value.ty else {
                    let value = self.apply_steps(value, &steps)?;
                    if real {
                        return Ok(value);
                    }
                    let c = value.c;
                    let ty = value.ty.clone();
                    let zero =
                        self.value(site, ty, ValueKind::Constant(Number::Integer(0u8.into())));
                    return Ok(self.operand(
                        site,
                        c,
                        ValueKind::Sequence {
                            left: Box::new(value.value),
                            right: Box::new(zero),
                        },
                    ));
                };
                let c = self.rvalue_c(id);
                Ok(self.operand(
                    site,
                    c,
                    ValueKind::Convert {
                        kind: if real {
                            ConversionKind::ComplexToReal
                        } else {
                            ConversionKind::ComplexToImag
                        },
                        operand: Box::new(value.value),
                        reason: ConversionReason::Explicit,
                        semantics: ConversionSema::Exact,
                    },
                ))
            }
        }
    }

    fn binary_operands(
        &mut self,
        id: ExprId,
        op: BinaryOp,
        (left, left_steps): (Operand, &[Step]),
        (right, right_steps): (Operand, &[Step]),
    ) -> Result<Operand, ResolveError> {
        let site = self.site(id);
        if matches!(op, BinaryOp::And | BinaryOp::Or)
            && [&left.ty, &right.ty]
                .into_iter()
                .any(|ty| matches!(ty, Type::Vector { .. }))
        {
            let c = self.rvalue_c(id);
            let left = self.apply_steps(left, left_steps)?;
            let right = self.apply_steps(right, right_steps)?;
            let (left, right) = match (&left.ty, &right.ty) {
                (Type::Vector { .. }, Type::Vector { .. }) => (left.value, right.value),
                (Type::Vector { .. }, _) => {
                    let ty = left.ty.clone();
                    (left.value, self.context.splat(right.value, ty)?)
                }
                _ => {
                    let ty = right.ty.clone();
                    (self.context.splat(left.value, ty)?, right.value)
                }
            };
            let left = self.vector_lanes_compare(&site, BinaryOp::NotEqual, left)?;
            let right = self.vector_lanes_compare(&site, BinaryOp::NotEqual, right)?;
            let bitwise = if op == BinaryOp::And {
                BinaryOp::BitAnd
            } else {
                BinaryOp::BitOr
            };
            let value = self.vector_bitwise(&site, bitwise, left, right)?;
            return Ok(Operand { value, c });
        }
        if matches!(op, BinaryOp::And | BinaryOp::Or) {
            let left = self.enum_operand(left);
            let right = self.enum_operand(right);
            return Ok(self.truth(
                &site,
                ValueKind::Logical {
                    op: if op == BinaryOp::And {
                        LogicalOp::And
                    } else {
                        LogicalOp::Or
                    },
                    left: Box::new(self.condition(left.value, None)?),
                    right: Box::new(self.condition(right.value, None)?),
                },
            ));
        }
        let compare = match op {
            BinaryOp::Equal => Some(CompareOp::Eq),
            BinaryOp::NotEqual => Some(CompareOp::Ne),
            BinaryOp::Less => Some(CompareOp::Lt),
            BinaryOp::LessEqual => Some(CompareOp::Le),
            BinaryOp::Greater => Some(CompareOp::Gt),
            BinaryOp::GreaterEqual => Some(CompareOp::Ge),
            _ => None,
        }
        .filter(|_| {
            [&left.ty, &right.ty]
                .into_iter()
                .any(|ty| self.pointee(ty).is_ok() || matches!(ty, Type::BlockPointer { .. }))
        });
        let left = self.apply_steps(left, left_steps)?;
        let right = self.apply_steps(right, right_steps)?;
        if let Some(op) = compare {
            return Ok(self.truth(
                &site,
                ValueKind::Compare {
                    op,
                    left: Box::new(left.value),
                    right: Box::new(right.value),
                    exceptions: None,
                    reason: None,
                },
            ));
        }
        let c = self.types.hir[id].ty;
        self.binary(&site, c, op, left, right)
    }

    fn update(
        &mut self,
        ast: &AstIndex,
        site: &Span<()>,
        update: Update,
        mut rhs: Operand,
    ) -> Result<Operand, ResolveError> {
        let place = self.place(ast, update.target)?;
        let captured = if super::effects::has_effects(&rhs.value)
            || super::effects::place_has_effects(&place.place)
        {
            if rhs.value.ty == Type::Bool && self.types.ir_type(rhs.c) != Type::Bool {
                rhs.value = self.emit_convert_to(rhs.value, rhs.c, ConversionReason::Promotion)?;
            }
            let id = self.fresh();
            self.types.entities.declare(id, rhs.c, false);
            let place = Place::new(
                rhs.value.ty.clone(),
                PlaceKind::Binding(id),
                self.types.access_of(rhs.c),
            );
            let read = self.operand(
                site,
                rhs.c,
                ValueKind::Read {
                    place,
                    ordering: None,
                },
            );
            Some((id, std::mem::replace(&mut rhs, read).value))
        } else {
            None
        };
        self.types.require_modifiable_lvalue(place.c)?;
        if temporary_rooted(&place.place) {
            return Err(ResolveError::Internal("expression is not assignable"));
        }
        let c = self.types.ctypes.unqualified(place.c);
        let target_site = self.site(update.target);
        let old = self.operand(&target_site, c, ValueKind::OldValue);
        let old = self.apply_steps(old, &update.old)?;
        let rhs = self.apply_steps(rhs, &update.right)?;
        let computation = self.binary(site, update.computation, update.op, old, rhs)?;
        let computation = self.apply_steps(computation, &[update.back])?;
        let updated = self.operand(
            site,
            c,
            ValueKind::Update {
                ordering: place.implicit_ordering(),
                place: place.place,
                computation: Box::new(computation.value),
                postfix: update.postfix,
            },
        );
        let Some((id, extent)) = captured else {
            return Ok(updated);
        };
        Ok(self.operand(
            site,
            c,
            ValueKind::Capture {
                id,
                extent: Box::new(extent),
                value: Box::new(updated.value),
            },
        ))
    }

    #[expect(
        clippy::too_many_arguments,
        reason = "the conditional's three operands and its GNU shared conversion"
    )]
    fn conditional(
        &mut self,
        ast: &AstIndex,
        id: ExprId,
        site: &Span<()>,
        condition: ExprId,
        then_value: Option<ExprId>,
        shared_steps: Vec<Step>,
        else_value: ExprId,
    ) -> Result<Operand, ResolveError> {
        if self.in_constant_initializer
            && let c = self.rvalue_c(id)
            && !self.types.ctypes.is_void(c)
            && let Some(truth) = self.types.folded_condition(&self.context, condition)
        {
            let (selected, steps) = match (then_value, truth) {
                (Some(then_value), true) => self.unconverted(then_value),
                (None, true) => (condition, shared_steps),
                (_, false) => self.unconverted(else_value),
            };
            let mut value = self.expr(ast, selected)?;
            if then_value.is_none()
                && truth
                && value.value.ty == Type::Bool
                && self.types.ir_type(value.c) != Type::Bool
            {
                value.value =
                    self.emit_convert_to(value.value, value.c, ConversionReason::Promotion)?;
            }
            return self.apply_steps(value, &steps);
        }
        if let Some(then_value) = then_value
            && self.types.ctypes.is_vector(self.types.hir[condition].ty)
        {
            return self.vector_select(ast, id, site, condition, then_value, else_value);
        }
        let (test, mut left, then_site, then_steps, shared) = match then_value {
            Some(then_value) => {
                let test = self.expr(ast, condition)?;
                let test = self.condition(test.value, None)?;
                let (left, steps) = self.expr_unconverted(ast, then_value)?;
                (test, left, self.site(then_value), steps, None)
            }
            None => {
                let mut shared = self.expr(ast, condition)?;
                if shared.value.ty == Type::Bool && self.types.ir_type(shared.c) != Type::Bool {
                    shared.value =
                        self.emit_convert_to(shared.value, shared.c, ConversionReason::Promotion)?;
                }
                let binding = self.fresh();
                self.types.entities.declare(binding, shared.c, false);
                let place = Place::new(
                    shared.value.ty.clone(),
                    PlaceKind::Binding(binding),
                    self.types.access_of(shared.c),
                );
                let condition_site = self.site(condition);
                let read = |this: &mut Self| {
                    this.operand(
                        &condition_site,
                        shared.c,
                        ValueKind::Read {
                            place: place.clone(),
                            ordering: None,
                        },
                    )
                };
                let left = read(self);
                let test = read(self).value;
                let test = self.condition(test, None)?;
                (
                    test,
                    left,
                    condition_site,
                    shared_steps,
                    Some((binding, shared.value)),
                )
            }
        };
        let else_site = self.site(else_value);
        let (mut right, else_steps) = self.expr_unconverted(ast, else_value)?;
        if self.types.ctypes.is_void(left.c) || self.types.ctypes.is_void(right.c) {
            left = self.voided(&then_site, left);
            right = self.voided(&else_site, right);
        } else {
            left = self.apply_steps(left, &then_steps)?;
            right = self.apply_steps(right, &else_steps)?;
        }
        let ty = left.value.ty.clone();
        let excess =
            self.context.is_x87_excess(&left.value) || self.context.is_x87_excess(&right.value);
        if excess {
            left.value = self.context.widen_to_excess_type(left.value)?;
            right.value = self.context.widen_to_excess_type(right.value)?;
        }
        let wide = left.value.ty.clone();
        let mut result = self.operand(
            site,
            left.c,
            ValueKind::Conditional {
                condition: Box::new(test),
                then_value: Box::new(left.value),
                else_value: Box::new(right.value),
            },
        );
        if excess {
            result.value.ty = wide;
            result.value = self.context.narrow_x87_excess(result.value, ty)?;
        }
        let Some((binding, extent)) = shared else {
            return Ok(result);
        };
        let c = result.c;
        Ok(self.operand(
            site,
            c,
            ValueKind::Capture {
                id: binding,
                extent: Box::new(extent),
                value: Box::new(result.value),
            },
        ))
    }

    fn vector_select(
        &mut self,
        ast: &AstIndex,
        id: ExprId,
        site: &Span<()>,
        condition: ExprId,
        then_value: ExprId,
        else_value: ExprId,
    ) -> Result<Operand, ResolveError> {
        let c = self.rvalue_c(id);
        let test = self.expr(ast, condition)?;
        let binding = self.fresh();
        self.types.entities.declare(binding, test.c, false);
        let place = Place::new(
            test.value.ty.clone(),
            PlaceKind::Binding(binding),
            self.types.access_of(test.c),
        );
        let mask_c = self
            .types
            .binary_types(BinaryOp::Less, test.c, test.c)?
            .result;
        let mask_ty = self.types.ir_type(mask_c);
        let reason = ConversionReason::Explicit;
        let condition_site = self.site(condition);
        let sign_mask = |this: &mut Self| {
            let read = this.operand(
                &condition_site,
                test.c,
                ValueKind::Read {
                    place: place.clone(),
                    ordering: None,
                },
            );
            let signed = this
                .context
                .vector_convert(read.value, mask_ty.clone(), reason)?;
            this.vector_lanes_compare(site, BinaryOp::Less, signed)
        };
        let taken_mask = sign_mask(self)?;
        let other_mask = sign_mask(self)?;
        let then_value = self.expr(ast, then_value)?;
        let else_value = self.expr(ast, else_value)?;
        let ty = self.types.ir_type(c);
        let lane_bits = |this: &mut Self, arm: Value| {
            let arm = if matches!(arm.ty, Type::Vector { .. }) {
                arm
            } else {
                this.context.splat(arm, ty.clone())?
            };
            this.context.vector_convert(arm, mask_ty.clone(), reason)
        };
        let then_bits = lane_bits(self, then_value.value)?;
        let else_bits = lane_bits(self, else_value.value)?;
        let (inverse_ty, kind) = self.context.emit_unary_arith(UnaryOp::BitNot, other_mask)?;
        let inverse = self.value(site, inverse_ty, kind);
        let taken = self.vector_bitwise(site, BinaryOp::BitAnd, then_bits, taken_mask)?;
        let other = self.vector_bitwise(site, BinaryOp::BitAnd, else_bits, inverse)?;
        let merged = self.vector_bitwise(site, BinaryOp::BitOr, taken, other)?;
        let merged = self.context.vector_convert(merged, ty, reason)?;
        Ok(self.operand(
            site,
            c,
            ValueKind::Capture {
                id: binding,
                extent: Box::new(test.value),
                value: Box::new(merged),
            },
        ))
    }

    fn call_node(
        &mut self,
        ast: &AstIndex,
        site: &Span<()>,
        callee: HirCallee,
        arguments: &[ExprId],
        signature: QualType,
    ) -> Result<Operand, ResolveError> {
        let named = match callee {
            HirCallee::Direct(binding) => self
                .names
                .bindings
                .get(binding.0 as usize)
                .map(|binding| binding.value.name.clone()),
            HirCallee::Indirect(_) => None,
        };
        let lowered = match callee {
            HirCallee::Direct(binding) => Callee::Direct(binding),
            HirCallee::Indirect(callee) => {
                let value = self.expr(ast, callee)?;
                match &value.node.value {
                    ValueKind::FunctionDecay {
                        place:
                            Place {
                                kind: PlaceKind::Binding(binding),
                                ..
                            },
                    } => Callee::Direct(*binding),
                    _ => Callee::Indirect(Box::new(value.value)),
                }
            }
        };
        let implicit = matches!(&lowered, Callee::Direct(binding) if self.names.implicit_functions.contains(binding));
        if !arguments.is_empty() && !implicit {
            self.warn_without_prototype(site, named.as_deref(), signature);
        }
        let parts = self.call_parts(ast, signature, arguments)?;
        self.lowered_call(site, lowered, signature, parts)
    }

    pub(super) fn call_parts(
        &mut self,
        ast: &AstIndex,
        signature: QualType,
        arguments: &[ExprId],
    ) -> Result<(QualType, Type, Vec<Value>), ResolveError> {
        let (returned, parameters, _, _) = self
            .types
            .ctypes
            .function_parts(signature)
            .ok_or(ResolveError::Internal("non-function callee"))?;
        let parameters = parameters.to_vec();
        let ty = self.types.ir_type(signature);
        let Type::Function {
            parameters: lowered_parameters,
            variadic,
            prototyped,
            ..
        } = &ty
        else {
            return Err(ResolveError::Internal("non-function callee"));
        };
        if *prototyped
            && (arguments.len() < lowered_parameters.len()
                || (!*variadic && arguments.len() != lowered_parameters.len()))
        {
            return Err(ResolveError::Internal("call argument count"));
        }
        let values = self.arg_values(ast, &parameters, arguments)?;
        Ok((returned, ty, values))
    }

    #[expect(
        clippy::too_many_arguments,
        reason = "the fields of a HIR builtin node, unpacked out of the arena borrow"
    )]
    fn builtin_node(
        &mut self,
        ast: &AstIndex,
        id: ExprId,
        site: &Span<()>,
        builtin: BuiltinCallee,
        arguments: &[ExprId],
        signature: Option<QualType>,
        facts: &BuiltinFacts,
    ) -> Result<Operand, ResolveError> {
        let c = self.types.hir[id].ty;
        let arguments: Vec<_> = arguments
            .iter()
            .map(|&argument| BuiltinArg {
                ast,
                id: argument,
                site: self.site(argument),
            })
            .collect();
        match (builtin, facts) {
            (BuiltinCallee::Custom { custom, name }, _) => {
                let value = self.custom_builtin(site, c, custom, &arguments, facts)?;
                self.module
                    .annotate(&value.value.node, [("c_builtin".into(), name.to_owned())]);
                Ok(value)
            }
            (
                BuiltinCallee::Clang(builtin),
                BuiltinFacts::Clang {
                    declaration,
                    literal,
                    ..
                },
            ) => {
                let signature = signature
                    .ok_or_else(|| ResolveError::UnsupportedBuiltin(builtin.name.to_owned()))?;
                let arguments: Vec<_> = arguments.iter().map(|argument| argument.id).collect();
                self.clang_builtin(
                    site,
                    ast,
                    builtin,
                    signature,
                    &arguments,
                    *declaration,
                    literal.as_ref(),
                )
            }
            (BuiltinCallee::Atomic(atomic), BuiltinFacts::Atomic(metadata)) => {
                self.atomic_builtin(site, atomic, &arguments, metadata.clone())
            }
            (BuiltinCallee::Va { builtin, microsoft }, _) => {
                self.va_builtin(site, builtin, microsoft, &arguments)
            }
            (BuiltinCallee::SourceLocation(builtin), BuiltinFacts::SourceLocation(callee)) => {
                self.source_location(site, callee, builtin)
            }
            (BuiltinCallee::ConstantP, &BuiltinFacts::ConstantP { comma, constant }) => {
                let [operand] = &arguments[..] else {
                    return Err(ResolveError::Internal("__builtin_constant_p arity"));
                };
                let lowered = self.arg(operand)?.value;
                let constant = !comma && (super::types::is_folded(&lowered) || constant);
                self.constant_p(site, c, constant, lowered)
            }
            _ => Err(ResolveError::Internal(
                "builtin elaborated without its facts",
            )),
        }
    }

    pub(super) fn arg(&mut self, argument: &BuiltinArg) -> Result<Operand, ResolveError> {
        let (id, _) = self.unconverted(argument.id);
        self.expr(argument.ast, id)
    }

    pub(super) fn arg_converted(
        &mut self,
        argument: &BuiltinArg,
        value: Operand,
    ) -> Result<Operand, ResolveError> {
        let (_, steps) = self.unconverted(argument.id);
        self.apply_steps(value, &steps)
    }

    pub(super) fn arg_place(&mut self, argument: &BuiltinArg) -> Result<Lvalue, ResolveError> {
        let (mut id, _) = self.unconverted(argument.id);
        if let HirKind::Load(operand) | HirKind::Decay(operand) = self.types.hir[id].kind {
            id = operand;
        }
        self.place(argument.ast, id)
    }

    pub(super) fn arg_type(&self, argument: &BuiltinArg) -> Result<QualType, ResolveError> {
        Ok(self.types.hir[argument.id].ty)
    }

    pub(super) fn arg_node(
        &mut self,
        argument: &BuiltinArg,
        id: ExprId,
    ) -> Result<Operand, ResolveError> {
        self.expr(argument.ast, id)
    }

    pub(super) fn counter_place(
        &mut self,
        argument: &BuiltinArg,
        member: ExprId,
        counter: &[usize],
    ) -> Result<Lvalue, ResolveError> {
        let HirKind::Field { base, .. } = self.types.hir[member].kind else {
            return Err(ResolveError::Internal(
                "counted_by member without a HIR field",
            ));
        };
        match self.member_object(argument.ast, base)? {
            Projection::Place(object) => self.project(object, counter),
            Projection::Value(_) => {
                Err(ResolveError::Internal("counted_by counter is not a place"))
            }
        }
    }

    fn arg_values(
        &mut self,
        ast: &AstIndex,
        parameters: &[QualType],
        arguments: &[ExprId],
    ) -> Result<Vec<Value>, ResolveError> {
        let mut values = Vec::with_capacity(arguments.len());
        for (index, &argument) in arguments.iter().enumerate() {
            let value = match self.types.hir[argument].kind {
                HirKind::UnionCast {
                    member, operand, ..
                } => {
                    let value = self.expr(ast, operand)?.value;
                    let to = match parameters.get(index) {
                        Some(&parameter) => self.types.ctypes.adjust_parameter(parameter),
                        None => self.types.hir[argument].ty,
                    };
                    let argument_site = self.site(argument);
                    self.value(
                        &argument_site,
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
                _ => self.expr(ast, argument)?.value,
            };
            values.push(value);
        }
        Ok(values)
    }

    fn vla_size(
        &mut self,
        ast: &AstIndex,
        site: &Span<()>,
        of: QualType,
        measure: Measure,
        operand: Option<ExprId>,
        evaluations: &[TypeEvaluation],
    ) -> Result<Operand, ResolveError> {
        let measured = |this: &mut Self| match measure {
            Measure::Size => {
                let ty = this.types.ir_type(of);
                this.runtime_size(site, &ty)
            }
            Measure::Count => this.element_count(site, of),
        };
        let extents = self.type_evaluations(ast, evaluations)?;
        let evaluated = match operand {
            Some(operand) if self.types.hir[operand].category == Category::LValue => {
                let lvalue = self.place(ast, operand)?;
                let ty = self.types.ir_type(lvalue.c);
                let operand_site = self.site(operand);
                Some(self.value(
                    &operand_site,
                    Type::Pointer {
                        pointee: Box::new(ty),
                        is_const: false,
                        access: Access::default(),
                        space: PointerSpace::Default,
                    },
                    ValueKind::AddressOf(lvalue.place),
                ))
            }
            Some(operand) => Some(self.expr(ast, operand)?.value),
            None => None,
        };
        let evaluated = evaluated.filter(super::effects::has_effects);
        let size = measured(self)?;
        let size = self.with_extents(site, extents, size);
        Ok(self.after_operand(site, evaluated, size))
    }

    fn projection(&mut self, ast: &AstIndex, id: ExprId) -> Result<Projection, ResolveError> {
        match &self.types.hir[id].kind {
            HirKind::Field { base, path, .. } => {
                let (base, path) = (*base, path.clone());
                match self.member_object(ast, base)? {
                    Projection::Place(object) => self.project(object, &path).map(Projection::Place),
                    Projection::Value(_) => {
                        Err(ResolveError::Internal("member of a non-record value"))
                    }
                }
            }
            HirKind::Swizzle { vector, lanes } => {
                let (vector, mask) = (*vector, lanes.clone());
                let site = self.site(id);
                let object = match self.member_object(ast, vector)? {
                    Projection::Value(value) => {
                        let c = self.rvalue_c(id);
                        return Ok(Projection::Value(self.operand(
                            &site,
                            c,
                            ValueKind::Shuffle {
                                left: Box::new(value.value),
                                right: None,
                                mask: ShuffleMask::Lanes(mask),
                            },
                        )));
                    }
                    Projection::Place(object) => object,
                };
                let lanes: Option<Vec<u32>> = mask.iter().copied().collect();
                let assignable = lanes.as_ref().is_some_and(|lanes| {
                    lanes
                        .iter()
                        .enumerate()
                        .all(|(position, lane)| !lanes[..position].contains(lane))
                });
                match lanes.filter(|_| assignable) {
                    Some(lanes) if lanes.len() == 1 => {
                        let index = self.types.ctypes.int();
                        let index = self.operand(
                            &site,
                            index,
                            ValueKind::Constant(Number::Integer(lanes[0].into())),
                        );
                        Ok(Projection::Place(self.lane(id, object, index)?))
                    }
                    Some(lanes) => {
                        let c = self.lvalue_c(id)?;
                        let access = object.place.access;
                        Ok(Projection::Place(Lvalue {
                            c,
                            place: Place::new(
                                self.types.ir_type(c),
                                PlaceKind::Swizzle {
                                    base: Box::new(object.place),
                                    lanes,
                                },
                                access,
                            ),
                        }))
                    }
                    None => {
                        let value = self.read_node(vector, object)?;
                        let c = self.rvalue_c(id);
                        Ok(Projection::Value(self.operand(
                            &site,
                            c,
                            ValueKind::Shuffle {
                                left: Box::new(value.value),
                                right: None,
                                mask: ShuffleMask::Lanes(mask),
                            },
                        )))
                    }
                }
            }
            &HirKind::VectorElement { vector, lane } => {
                if self.types.hir[vector].category == Category::LValue {
                    let object = self.place(ast, vector)?;
                    let index = self.expr(ast, lane)?;
                    return Ok(Projection::Place(self.lane(id, object, index)?));
                }
                let object = self.expr(ast, vector)?;
                let index = self.expr(ast, lane)?;
                let c = self.rvalue_c(id);
                let site = self.site(id);
                Ok(Projection::Value(self.operand(
                    &site,
                    c,
                    ValueKind::Lane {
                        vector: Box::new(object.value),
                        index: Box::new(index.value),
                    },
                )))
            }
            _ => self.place(ast, id).map(Projection::Place),
        }
    }

    fn member_object(&mut self, ast: &AstIndex, base: ExprId) -> Result<Projection, ResolveError> {
        if self.types.hir[base].category == Category::LValue {
            return self.place(ast, base).map(Projection::Place);
        }
        let value = self.expr(ast, base)?;
        if self.types.ctypes.is_record(value.c) {
            return Ok(Projection::Place(self.materialize(value)));
        }
        if self.types.ctypes.is_vector(value.c) {
            return Ok(Projection::Value(value));
        }
        Err(ResolveError::Internal("member of a non-record value"))
    }

    fn lvalue_c(&self, id: ExprId) -> Result<QualType, ResolveError> {
        let node = &self.types.hir[id];
        if node.category != Category::LValue {
            return Err(ResolveError::Internal("place lowered for an rvalue"));
        }
        Ok(node.ty)
    }

    fn lane(&mut self, id: ExprId, object: Lvalue, index: Operand) -> Result<Lvalue, ResolveError> {
        let c = self.lvalue_c(id)?;
        let access = object.place.access;
        Ok(Lvalue {
            c,
            place: Place::new(
                self.types.ir_type(c),
                PlaceKind::Lane {
                    base: Box::new(object.place),
                    index: Box::new(index.value),
                },
                access,
            ),
        })
    }

    fn lower_place(&mut self, ast: &AstIndex, id: ExprId) -> Result<Lvalue, ResolveError> {
        let site = self.site(id);
        let c = self.types.hir[id].ty;
        match &self.types.hir[id].kind {
            &HirKind::Var(binding) | &HirKind::Function(binding) => {
                if let Some(&builtin) = self.types.library_functions.get(&binding) {
                    self.builtin_declaration(&site, builtin, c)?;
                }
                Ok(Lvalue {
                    c,
                    place: Place::new(
                        self.types.ir_type(c),
                        PlaceKind::Binding(binding),
                        self.types.access_of(c),
                    ),
                })
            }
            HirKind::StringLiteral(units) | HirKind::PredefinedName(units) => {
                let units = units.clone();
                Ok(self.code_unit_global(&site, c, units))
            }
            &HirKind::Deref(pointer) => {
                let value = self.expr(ast, pointer)?;
                self.deref(value)
            }
            &HirKind::LvalueCast { source, .. } => self.reinterpreted_place(ast, id, source),
            HirKind::Field { .. } | HirKind::Swizzle { .. } | HirKind::VectorElement { .. } => {
                match self.projection(ast, id)? {
                    Projection::Place(place) => Ok(place),
                    Projection::Value(_) => Err(ResolveError::Internal(
                        "vector components of a value are not a place",
                    )),
                }
            }
            &HirKind::Unary {
                op: op @ (UnaryArith::Real | UnaryArith::Imag),
                operand,
            } => {
                let base = self.place(ast, operand)?;
                let Type::Complex(component) = base.ty else {
                    if op == UnaryArith::Real {
                        return Ok(base);
                    }
                    return Err(ResolveError::Rejected("__imag__ of a non-complex place"));
                };
                let access = base.access;
                Ok(Lvalue {
                    c,
                    place: Place::new(
                        Type::Numeric(component),
                        PlaceKind::ComplexPart {
                            base: Box::new(base.place),
                            imaginary: op == UnaryArith::Imag,
                        },
                        access,
                    ),
                })
            }
            HirKind::CompoundLiteral(_) => self.lower_ast_place(ast.get(id)?),
            _ => Err(ResolveError::Internal(
                "expression is not a supported place",
            )),
        }
    }

    fn reinterpreted_place(
        &mut self,
        ast: &AstIndex,
        cast: ExprId,
        source: ExprId,
    ) -> Result<Lvalue, ResolveError> {
        let address_site = self.site(source);
        let source = self.place(ast, source)?;
        let access = source.access;
        let source_pointer = self.types.ctypes.pointer(source.c);
        let address = self.operand(
            &address_site,
            source_pointer,
            ValueKind::AddressOf(source.place),
        );
        let to = self.types.ctypes.pointer(self.types.hir[cast].ty);
        let cast_site = self.site(cast);
        let cast = self.operand(
            &cast_site,
            to,
            ValueKind::Convert {
                kind: ConversionKind::PointerCast,
                operand: Box::new(address.value),
                reason: ConversionReason::Explicit,
                semantics: ConversionSema::Exact,
            },
        );
        let mut place = self.deref(cast)?;
        place.place.access = place.place.access.union(access);
        Ok(place)
    }

    fn subscript_base(&mut self, ast: &AstIndex, id: ExprId) -> Result<Operand, ResolveError> {
        let (base, steps) = self.unconverted(id);
        if let HirKind::Decay(object) = self.types.hir[base].kind
            && self.types.hir[object].category == Category::LValue
            && self.holes_whole_arguments(&self.types.hir[object].macros)
        {
            let value = self.read_argument_place(ast, object)?;
            return self.apply_steps(value, &steps);
        }
        self.expr(ast, id)
    }

    fn holes_whole_arguments(&self, macros: &Macros) -> bool {
        macros.has_holes()
            && macros.wraps.iter().all(|wrap| match *wrap {
                MacroWrap::Argument {
                    expansion,
                    argument,
                } => !self
                    .types
                    .macro_structure
                    .is_list_argument(expansion, argument),
                MacroWrap::Value(_) => true,
            })
    }

    fn read_argument_place(
        &mut self,
        ast: &AstIndex,
        object: ExprId,
    ) -> Result<Operand, ResolveError> {
        let macros = self.types.hir[object].macros.clone();
        let open = self.open_macros.len();
        self.open_macros.extend(macros.values().rev());
        let expansion = self.types.hir[object].site.expansion;
        let lowered = self
            .place(ast, object)
            .and_then(|lvalue| self.read_node(object, lvalue))
            .map_err(|error| error.at(expansion))
            .and_then(|lowered| self.finish_node(object, lowered));
        for index in open..self.open_macros.len() {
            self.copy_macro_type_arguments(self.open_macros[index]);
        }
        self.open_macros.truncate(open);
        let values: Vec<MacroWrap> = macros
            .wraps
            .iter()
            .copied()
            .filter(|wrap| matches!(wrap, MacroWrap::Value(_)))
            .collect();
        lowered.map(|lowered| self.macro_value_holes(&values, lowered))
    }

    fn read_node(&mut self, id: ExprId, lvalue: Lvalue) -> Result<Operand, ResolveError> {
        let site = self.site(id);
        let promoted = self.rvalue_c(id);
        self.read_at(&site, lvalue, promoted)
    }
}
