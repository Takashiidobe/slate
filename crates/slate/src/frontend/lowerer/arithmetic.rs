use super::*;

pub(super) fn overflow_method(op: ir::ArithOp) -> Option<&'static str> {
    match op {
        ir::ArithOp::Add => Some("add"),
        ir::ArithOp::Sub => Some("sub"),
        ir::ArithOp::Mul => Some("mul"),
        _ => None,
    }
}

pub(super) fn checked_trap_method(op: ir::ArithOp) -> Option<(&'static str, &'static str)> {
    Some(match op {
        ir::ArithOp::Add => ("checked_add", "attempt to add with overflow"),
        ir::ArithOp::Sub => ("checked_sub", "attempt to subtract with overflow"),
        ir::ArithOp::Mul => ("checked_mul", "attempt to multiply with overflow"),
        _ => return None,
    })
}

pub(super) fn is_trap_overflow(semantics: &ir::ArithSema) -> bool {
    matches!(
        semantics,
        ir::ArithSema::Integer {
            overflow: ir::Overflow::Trap,
        }
    )
}

pub(super) fn checked_expect(recv: Expr, method: &str, args: Vec<Expr>, message: &str) -> Expr {
    Expr::MethodCall {
        recv: Box::new(Expr::MethodCall {
            recv: Box::new(recv),
            method: method.into(),
            args,
            unsafe_: rust::Unsafe(false),
        }),
        method: "expect".into(),
        args: vec![Expr::Str(message.into())],
        unsafe_: rust::Unsafe(false),
    }
}

impl FunctionLowerer<'_, '_> {
    pub(super) fn lower_overflow(
        &mut self,
        value: &ir::Value,
        op: ir::ArithOp,
        left: &ir::Value,
        right: &ir::Value,
        result: &ir::OverflowResult,
    ) -> Result<Expr> {
        let method = overflow_method(op).ok_or_else(|| unsupported_value(value))?;
        let mut all_narrow = true;
        for ty in [&left.ty, &right.ty, result.ty()] {
            match self.tables.resolve_type(ty) {
                ir::Type::Numeric(ir::NumericType::Integer { width, .. }) => {
                    all_narrow &= *width <= 64;
                }
                _ => return Err(unsupported_value(value)),
            }
        }
        if !all_narrow {
            return self.lower_wide_overflow(value, method, left, right, result);
        }
        if let ir::OverflowResult::Discard(ty) = result
            && self.tables.resolve_type(&left.ty) == self.tables.resolve_type(ty)
            && self.tables.resolve_type(&right.ty) == self.tables.resolve_type(ty)
        {
            return Ok(Expr::Field {
                base: Box::new(Expr::MethodCall {
                    recv: Box::new(self.lower_value(left)?),
                    method: format!("overflowing_{method}"),
                    args: vec![self.lower_value(right)?],
                    unsafe_: rust::Unsafe(false),
                }),
                field: "1".into(),
                union: rust::UnsafeCmp(false),
            });
        }
        let wide = rust::Type::Prim(Prim::I128);
        let value_bits = |ty: &ir::Type| match self.tables.resolve_type(ty) {
            ir::Type::Numeric(ir::NumericType::Integer { width, signed, .. }) => {
                *width - u32::from(*signed)
            }
            _ => 64,
        };
        if !matches!(op, ir::ArithOp::Mul) || value_bits(&left.ty) + value_bits(&right.ty) < 128 {
            return self.lower_exact_overflow(op, left, right, result);
        }
        let [lhs, rhs, exact] = [self.next_temp(), self.next_temp(), self.next_temp()];
        let var = |name: &String| Expr::var(name.as_str().into());
        let bind = |name: &String, init: Expr| {
            Stmt::local(
                rust::LocalOrigin::Synthetic,
                name.clone(),
                false,
                Some(wide.clone()),
                Some(init),
            )
        };
        let call = |method: String| Expr::MethodCall {
            recv: Box::new(var(&lhs)),
            method,
            args: vec![var(&rhs)],
            unsafe_: rust::Unsafe(false),
        };
        let truncated = self.narrow_integer(var(&exact), result.ty())?;
        let mut stmts = vec![
            bind(&lhs, cast_integer(self.lower_value(left)?, wide.clone())),
            bind(&rhs, cast_integer(self.lower_value(right)?, wide.clone())),
            bind(&exact, call(format!("wrapping_{method}"))),
        ];
        if let Some(place) = result.place() {
            stmts.push(self.lower_assignment(place, truncated.clone())?);
        }
        Ok(Expr::Block(Box::new(rust::Block {
            stmts,
            tail: Some(Box::new(Expr::Binary {
                op: BinOp::Or,
                lhs: Box::new(Expr::MethodCall {
                    recv: Box::new(call(format!("checked_{method}"))),
                    method: "is_none".into(),
                    args: Vec::new(),
                    unsafe_: rust::Unsafe(false),
                }),
                rhs: Box::new(Expr::Binary {
                    op: BinOp::Ne,
                    lhs: Box::new(Expr::cast(truncated, wide.clone())),
                    rhs: Box::new(var(&exact)),
                }),
            })),
        })))
    }

    fn lower_exact_overflow(
        &mut self,
        op: ir::ArithOp,
        left: &ir::Value,
        right: &ir::Value,
        result: &ir::OverflowResult,
    ) -> Result<Expr> {
        let wide = rust::Type::Prim(Prim::I128);
        let widen = |expr: Expr| Box::new(cast_integer(expr, wide.clone()));
        let init = Expr::Binary {
            op: match op {
                ir::ArithOp::Add => BinOp::Add,
                ir::ArithOp::Sub => BinOp::Sub,
                _ => BinOp::Mul,
            },
            lhs: widen(self.lower_value(left)?),
            rhs: widen(self.lower_value(right)?),
        };
        let exact = self.next_temp();
        let var = || Expr::var(exact.as_str().into());
        let truncated = self.narrow_integer(var(), result.ty())?;
        let mut stmts = vec![Stmt::local(
            rust::LocalOrigin::Synthetic,
            exact.clone(),
            false,
            Some(wide.clone()),
            Some(init),
        )];
        if let Some(place) = result.place() {
            stmts.push(self.lower_assignment(place, truncated.clone())?);
        }
        Ok(Expr::Block(Box::new(rust::Block {
            stmts,
            tail: Some(Box::new(Expr::Binary {
                op: BinOp::Ne,
                lhs: widen(truncated),
                rhs: Box::new(var()),
            })),
        })))
    }
}
