use super::*;

pub(super) struct InvalidConstantArithmetic<'a, 'r> {
    types: &'a mut Elaborator<'r>,
    flavor: crate::compiler_args::CompilerFlavor,
}

impl Visitor for InvalidConstantArithmetic<'_, '_> {
    type Error = (Expr, &'static str);

    fn visit_expr(&mut self, expr: &Expr) -> Result<(), Self::Error> {
        match &expr.value {
            ExprKind::Binary {
                op: BinaryOp::Div | BinaryOp::Rem,
                right,
                ..
            } if self.flavor != crate::compiler_args::CompilerFlavor::Msvc
                && self
                    .types
                    .constant_integer(right)
                    .is_ok_and(|value| value == 0.into()) =>
            {
                Err((expr.clone(), "division by zero"))
            }
            ExprKind::Binary {
                op: BinaryOp::ShiftLeft,
                left,
                right,
                ..
            } if self.flavor == crate::compiler_args::CompilerFlavor::Gcc
                && self
                    .types
                    .constant_integer(right)
                    .is_ok_and(|value| value.sign() == Sign::Minus)
                && self
                    .types
                    .constant_integer(left)
                    .is_ok_and(|value| value.sign() != Sign::NoSign) =>
            {
                Err((expr.clone(), "negative shift count"))
            }
            ExprKind::Binary {
                op: BinaryOp::And | BinaryOp::Or,
                left,
                right,
            } => {
                self.visit_expr(left)?;
                let truth = self
                    .types
                    .constant_integer(left)
                    .ok()
                    .map(|value| value.sign() != Sign::NoSign);
                if truth
                    != Some(matches!(
                        expr.value,
                        ExprKind::Binary {
                            op: BinaryOp::Or,
                            ..
                        }
                    ))
                {
                    self.visit_expr(right)?;
                }
                Ok(())
            }
            ExprKind::Conditional {
                condition,
                then_value,
                else_value,
            } => {
                self.visit_expr(condition)?;
                match self
                    .types
                    .constant_integer(condition)
                    .ok()
                    .map(|value| value.sign() != Sign::NoSign)
                {
                    Some(true) => {
                        if let Some(value) = then_value {
                            self.visit_expr(value)?;
                        }
                    }
                    Some(false) => self.visit_expr(else_value)?,
                    None => {
                        if let Some(value) = then_value {
                            self.visit_expr(value)?;
                        }
                        self.visit_expr(else_value)?;
                    }
                }
                Ok(())
            }
            ExprKind::SizeOfExpr(_)
            | ExprKind::SizeOfType { .. }
            | ExprKind::CountOfExpr(_)
            | ExprKind::CountOfType { .. }
                if self.types.constant_integer(expr).is_err() =>
            {
                Err((expr.clone(), "size of a variable length array"))
            }
            ExprKind::SizeOfExpr(_) | ExprKind::AlignOfExpr(..) | ExprKind::CountOfExpr(_) => {
                Ok(())
            }
            ExprKind::Generic {
                controlling,
                associations,
            } => {
                if let Ok(selected) = self.types.generic_selection(controlling, associations) {
                    self.visit_expr(selected)?;
                }
                Ok(())
            }
            ExprKind::Binary { left, right, .. } => {
                self.operand(left)?;
                self.operand(right)?;
                visit::walk_expr(self, expr)
            }
            ExprKind::Unary {
                op: UnaryOp::Plus | UnaryOp::Minus | UnaryOp::Not | UnaryOp::BitNot,
                operand,
            } => {
                self.operand(operand)?;
                visit::walk_expr(self, expr)
            }
            ExprKind::Index { index, .. } => {
                self.operand(index)?;
                visit::walk_expr(self, expr)
            }
            ExprKind::Cast { value, .. } => {
                self.operand(value)?;
                self.visit_expr(value)
            }
            _ => visit::walk_expr(self, expr),
        }
    }
}

impl<'a, 'r> InvalidConstantArithmetic<'a, 'r> {
    pub(super) fn new(types: &'a mut Elaborator<'r>, flavor: CompilerFlavor) -> Self {
        Self { types, flavor }
    }

    fn operand(&mut self, expr: &Expr) -> Result<(), (Expr, &'static str)> {
        let mut inner = expr;
        while let ExprKind::Paren(value) | ExprKind::Cast { value, .. } = &inner.value {
            inner = value;
        }
        if matches!(inner.value, ExprKind::Identifier(_))
            && self.types.references.contains_key(&inner.id)
            && self.types.constant_value(inner).is_err()
            && self.types.expression_type(inner).is_ok_and(|c| {
                !self.types.ctypes.is_function(c)
                    && self.types.ctypes.element(c).is_none()
                    && !self.types.ctypes.quals(c).is_const
            })
        {
            return Err((inner.clone(), "reads a variable"));
        }
        Ok(())
    }
}

// Fold evaluates executed IR only, so enforce the supported ICE syntax separately.
#[derive(Clone, Copy)]
enum Shape<'e> {
    Constant,
    Skip,
    NotConstant(&'e Expr),
}

impl<'e> Shape<'e> {
    fn and(self, other: Self) -> Self {
        match (self, other) {
            (Shape::NotConstant(expr), _) | (_, Shape::NotConstant(expr)) => {
                Shape::NotConstant(expr)
            }
            (Shape::Constant, Shape::Constant) => Shape::Constant,
            _ => Shape::Skip,
        }
    }

    fn opaque(self) -> Self {
        self.and(Shape::Skip)
    }

    fn unevaluated(self) -> Self {
        match self {
            Shape::NotConstant(_) => Shape::Skip,
            shape => shape,
        }
    }

    fn is_constant(self) -> bool {
        matches!(self, Shape::Constant)
    }
}

fn evaluated_shape<'e>(types: &mut Elaborator<'_>, expr: &'e Expr, evaluated: bool) -> Shape<'e> {
    let shape = ice_shape(types, expr);
    if evaluated {
        shape
    } else {
        shape.unevaluated()
    }
}

fn constant_truth(types: &mut Elaborator<'_>, expr: &Expr, shape: Shape) -> Option<bool> {
    if !shape.is_constant() {
        return None;
    }
    types
        .constant_integer(expr)
        .ok()
        .map(|value| value.sign() != Sign::NoSign)
}

fn call_shape<'e>(expr: &'e Expr, callee: &Expr, arguments: &'e [Expr]) -> Shape<'e> {
    if crate::sema::expression::constant_p_operand(callee, arguments).is_some()
        || crate::sema::builtins::BitBuiltin::of_call(callee, arguments).is_some()
        || crate::sema::builtins::ConstantBuiltin::of_call(callee, arguments).is_some()
        || matches!(&callee.value, ExprKind::Identifier(name) if crate::sema::builtins::mask_register_builtin(name).is_some())
    {
        return Shape::Constant;
    }
    if crate::sema::expression::choose_expr_operands(callee, arguments).is_some() {
        return Shape::Skip;
    }
    let mut callee = callee;
    while let ExprKind::Paren(inner) = &callee.value {
        callee = inner;
    }
    match &callee.value {
        ExprKind::Identifier(name)
            if matches!(
                name.as_str(),
                "__builtin_add_overflow_p"
                    | "__builtin_sub_overflow_p"
                    | "__builtin_mul_overflow_p"
            ) =>
        {
            Shape::Constant
        }
        ExprKind::Identifier(name) if crate::sema::builtins::is_foldable_builtin(name) => {
            Shape::Skip
        }
        _ => Shape::NotConstant(expr),
    }
}

pub(in crate::sema) enum IntegerConstant<'e> {
    Value(BigInt),
    Skipped,
    NotConstant(&'e Expr),
    Rejected(String),
}

pub(in crate::sema) fn integer_constant_expression<'e>(
    types: &mut Elaborator<'_>,
    expr: &'e Expr,
) -> IntegerConstant<'e> {
    match ice_shape(types, expr) {
        Shape::Constant => {}
        Shape::Skip => return IntegerConstant::Skipped,
        Shape::NotConstant(call) => return IntegerConstant::NotConstant(call),
    }
    let target = types.fold_target();
    let result = types.constant_value(expr).and_then(|value| {
        let enumerated = types.ctypes.enum_underlying(value.c).is_some();
        match value.ty {
            Type::Bool | Type::Numeric(NumericType::Integer { .. }) => {}
            Type::Defined(_) if enumerated => {}
            _ => return Err(ResolveError::Rejected("non-integer constant expression")),
        }
        crate::sema::fold::integer_constant(&value, target).ok_or(ResolveError::Rejected(
            "nonconstant or undefined integer expression",
        ))
    });
    match result {
        Ok(value) => IntegerConstant::Value(value),
        Err(error) => IntegerConstant::Rejected(error.to_string()),
    }
}

pub(in crate::sema) fn static_assertion_error(
    types: &mut Elaborator<'_>,
    assertion: &StaticAssert,
) -> Option<SemaError> {
    let condition = &assertion.condition;
    let message = match integer_constant_expression(types, condition) {
        IntegerConstant::Skipped => return None,
        IntegerConstant::NotConstant(call) => {
            return Some(error(
                call.provenance,
                call.expansion,
                "static assertion requires an integer constant expression: call to a function that cannot be constant folded",
            ));
        }
        IntegerConstant::Value(value) if value.sign() != Sign::NoSign => return None,
        IntegerConstant::Value(_) => assertion.message.as_ref().map_or_else(
            || "static assertion failed".to_owned(),
            |message| format!("static assertion failed: {message}"),
        ),
        IntegerConstant::Rejected(reason) => {
            format!("static assertion requires an integer constant expression: {reason}")
        }
    };
    Some(error(condition.provenance, condition.expansion, message))
}

pub(super) fn constexpr_literal_root(expr: &Expr) -> bool {
    match &expr.value {
        ExprKind::Paren(inner) => constexpr_literal_root(inner),
        ExprKind::Member {
            base, arrow: false, ..
        } => constexpr_literal_root(base),
        ExprKind::CompoundLiteral { ty, .. } => ty.specifiers.is_constexpr,
        _ => false,
    }
}

pub(super) fn literal_initializer_constant(
    types: &mut Elaborator<'_>,
    expr: &Expr,
    constexpr: bool,
) -> bool {
    if types.constant_value(expr).is_ok() {
        return true;
    }
    match &expr.value {
        ExprKind::Paren(inner) | ExprKind::Cast { value: inner, .. } => {
            literal_initializer_constant(types, inner, constexpr)
        }
        ExprKind::StringLiteral(_) => true,
        ExprKind::Call { callee, arguments } => {
            !matches!(call_shape(expr, callee, arguments), Shape::NotConstant(_))
        }
        ExprKind::CompoundLiteral { initializer, .. } if !constexpr => initializer
            .iter()
            .all(|item| literal_initializer_list(types, &item.value, false)),
        ExprKind::Unary {
            op: UnaryOp::AddrOf,
            operand,
        } if !constexpr => constant_literal_address(types, operand),
        ExprKind::Identifier(_) | ExprKind::Member { .. } | ExprKind::Index { .. }
            if !constexpr =>
        {
            types
                .expression_type(expr)
                .is_ok_and(|c| types.ctypes.is_function(c) || types.ctypes.element(c).is_some())
                && constant_literal_address(types, expr)
        }
        ExprKind::Unary {
            op: UnaryOp::Plus | UnaryOp::Minus | UnaryOp::Not | UnaryOp::BitNot,
            operand,
        } => literal_initializer_constant(types, operand, constexpr),
        ExprKind::Binary { left, right, .. } => {
            literal_initializer_constant(types, left, constexpr)
                && literal_initializer_constant(types, right, constexpr)
        }
        ExprKind::Conditional {
            condition,
            then_value,
            else_value,
        } => match types.constant_integer(condition) {
            Ok(value) if value.sign() == Sign::NoSign => {
                literal_initializer_constant(types, else_value, constexpr)
            }
            Ok(_) => then_value
                .as_ref()
                .is_none_or(|value| literal_initializer_constant(types, value, constexpr)),
            Err(_) => false,
        },
        _ => false,
    }
}

fn literal_initializer_list(
    types: &mut Elaborator<'_>,
    initializer: &Initializer,
    constexpr: bool,
) -> bool {
    match initializer {
        Initializer::Expr(expr) => literal_initializer_constant(types, expr, constexpr),
        Initializer::List(items) => items
            .iter()
            .all(|item| literal_initializer_list(types, &item.value, constexpr)),
    }
}

fn constant_literal_address(types: &mut Elaborator<'_>, expr: &Expr) -> bool {
    match &expr.value {
        ExprKind::Paren(inner) => constant_literal_address(types, inner),
        ExprKind::Identifier(_) => types.references.get(&expr.id).is_some_and(|id| {
            types.entities.storage(*id) == Some(crate::ir::StorageDuration::Static)
                || types.entities.linkage(*id).is_some()
        }),
        ExprKind::StringLiteral(_) => true,
        ExprKind::Member {
            base, arrow: false, ..
        } => constant_literal_address(types, base),
        ExprKind::Index { base, index } => {
            constant_literal_address(types, base) && types.constant_integer(index).is_ok()
        }
        ExprKind::CompoundLiteral { .. } => {
            types.compound_literal_storage(expr) == Some(crate::ir::StorageDuration::Static)
        }
        _ => false,
    }
}

pub(super) fn is_integer_constant(types: &mut Elaborator<'_>, expr: &Expr) -> bool {
    ice_shape(types, expr).is_constant()
}

fn ice_shape<'e>(types: &mut Elaborator<'_>, expr: &'e Expr) -> Shape<'e> {
    match &expr.value {
        ExprKind::CompoundLiteral { ty, .. } if ty.specifiers.is_constexpr => Shape::Constant,
        ExprKind::Member { .. } | ExprKind::Index { .. } if types.constant_value(expr).is_ok() => {
            Shape::Constant
        }
        ExprKind::IntegerLiteral(_)
        | ExprKind::FloatLiteral(_)
        | ExprKind::CharLiteral(_)
        | ExprKind::BoolLiteral(_)
        | ExprKind::Identifier(_)
        | ExprKind::SizeOfType { .. }
        | ExprKind::AlignOf { .. }
        | ExprKind::SizeOfExpr(_)
        | ExprKind::AlignOfExpr(..)
        | ExprKind::MaxOf { .. }
        | ExprKind::MinOf { .. }
        | ExprKind::CountOfType { .. }
        | ExprKind::CountOfExpr(_)
        | ExprKind::OffsetOf { .. }
        | ExprKind::TypesCompatible { .. } => Shape::Constant,
        ExprKind::Call { callee, arguments } => call_shape(expr, callee, arguments),
        ExprKind::Paren(expr) | ExprKind::Cast { value: expr, .. } => ice_shape(types, expr),
        ExprKind::Unary { op, operand } => {
            let shape = ice_shape(types, operand);
            if matches!(
                op,
                UnaryOp::Plus | UnaryOp::Minus | UnaryOp::Not | UnaryOp::BitNot
            ) {
                shape
            } else {
                shape.opaque()
            }
        }
        ExprKind::Binary {
            op: op @ (BinaryOp::And | BinaryOp::Or),
            left,
            right,
        } => {
            let left_shape = ice_shape(types, left);
            let short_circuits = constant_truth(types, left, left_shape)
                .map(|truth| truth == matches!(op, BinaryOp::Or));
            left_shape.and(evaluated_shape(types, right, short_circuits == Some(false)))
        }
        ExprKind::Binary { left, right, .. } => ice_shape(types, left).and(ice_shape(types, right)),
        ExprKind::Comma { left, right } => {
            ice_shape(types, left).and(ice_shape(types, right)).opaque()
        }
        ExprKind::Conditional {
            condition,
            then_value,
            else_value,
        } => {
            let condition_shape = ice_shape(types, condition);
            let truth = constant_truth(types, condition, condition_shape);
            let then_shape = then_value.as_ref().map_or(Shape::Constant, |value| {
                evaluated_shape(types, value, truth == Some(true))
            });
            let else_shape = evaluated_shape(types, else_value, truth == Some(false));
            condition_shape.and(then_shape).and(else_shape)
        }
        ExprKind::Generic {
            controlling,
            associations,
        } => types
            .generic_selection(controlling, associations)
            .map_or(Shape::Skip, |selected| ice_shape(types, selected)),
        _ => Shape::Skip,
    }
}
