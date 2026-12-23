use super::Lift;
use super::c::{BinaryOp, CType, Expr};
use super::function::Lowerer;
use super::types::{int_ctype, promotes, uint64, unsigned_same, unsigned_wide};
use crate::interp::IntType;
use slate_ir::{ArithOp, ArithSema, Overflow, ShiftFill};

fn checked_builtin(op: ArithOp) -> (BinaryOp, &'static str) {
    match op {
        ArithOp::Add => (BinaryOp::Add, "__builtin_add_overflow"),
        ArithOp::Sub => (BinaryOp::Sub, "__builtin_sub_overflow"),
        _ => (BinaryOp::Mul, "__builtin_mul_overflow"),
    }
}

impl<'m> Lowerer<'m> {
    pub fn overflowing(
        &mut self,
        t: IntType,
        op: ArithOp,
        left: Expr,
        right: Expr,
        overflow: Overflow,
    ) -> Lift<Expr> {
        let (symbol, builtin) = checked_builtin(op);
        let c = int_ctype(t)?;
        let checked = |s: &mut Self, action: &str| -> Lift<Expr> {
            let result = s.declare(c.clone());
            let call = Expr::call(
                builtin,
                vec![
                    left.clone(),
                    right.clone(),
                    result.clone().unary(super::c::UnaryOp::AddressOf),
                ],
            );
            s.guard(call, action);
            Ok(result)
        };
        match overflow {
            Overflow::Wrap if !t.signed && !promotes(t) => {
                self.int_temp(t, left.binary(symbol, right).cast(c.clone()))
            }
            Overflow::Wrap => {
                let wide = int_ctype(unsigned_wide(t))?;
                let expression = left
                    .cast(wide.clone())
                    .binary(symbol, right.cast(wide))
                    .cast(c.clone());
                self.int_temp(t, expression)
            }
            Overflow::Undefined if t.signed && !promotes(t) => {
                self.int_temp(t, left.binary(symbol, right).cast(c.clone()))
            }
            Overflow::Undefined if promotes(t) => checked(self, "__builtin_unreachable"),
            Overflow::Undefined => Err(format!("ub {op} on {}", super::print::declarator(&c, ""))),
            Overflow::Trap => checked(self, "__builtin_trap"),
        }
    }

    fn promoted_arith(
        &mut self,
        t: IntType,
        op: ArithOp,
        left: Expr,
        right: Expr,
        semantics: ArithSema,
    ) -> Lift<Option<Expr>> {
        let c = int_ctype(t)?;
        let shift_in_range = |s: &mut Self| {
            let count = right.clone().cast(uint64());
            let condition = count.binary(BinaryOp::Ge, Expr::literal(t.width.to_string()));
            s.guard(condition, "__builtin_unreachable");
        };
        Ok(Some(match (op, semantics) {
            (ArithOp::Div | ArithOp::Rem, ArithSema::Division { min_by_neg_one, .. }) => {
                if t.signed && min_by_neg_one.is_some() {
                    let min = -(1_i64 << (t.width - 1));
                    let condition = left.clone().binary(BinaryOp::Eq, Expr::int(min)).binary(
                        BinaryOp::And,
                        right.clone().binary(BinaryOp::Eq, Expr::int(-1)),
                    );
                    self.guard(condition, "__builtin_unreachable");
                }
                let symbol = if op == ArithOp::Div {
                    BinaryOp::Div
                } else {
                    BinaryOp::Rem
                };
                self.int_temp(t, left.binary(symbol, right).cast(c))?
            }
            (
                ArithOp::Shl,
                ArithSema::ShiftLeft {
                    overflow,
                    negative_left,
                    ..
                },
            ) => {
                shift_in_range(self);
                if t.signed && negative_left.is_some() {
                    let condition = left.clone().binary(BinaryOp::Lt, Expr::literal("0"));
                    self.guard(condition, "__builtin_unreachable");
                }
                if overflow == Overflow::Wrap {
                    let shifted = left
                        .cast(CType::named("uint32_t"))
                        .binary(BinaryOp::Shl, right);
                    return Ok(Some(self.int_temp(t, shifted.cast(c))?));
                }
                let (low, high) = if t.signed {
                    (-(1_i64 << (t.width - 1)), (1_i64 << (t.width - 1)) - 1)
                } else {
                    (0, (1_i64 << t.width) - 1)
                };
                let product = left.cast(CType::named("int64_t")).binary(
                    BinaryOp::Mul,
                    Expr::literal("1LL").binary(BinaryOp::Shl, right),
                );
                let result = self.temp(CType::named("int64_t"), product);
                let condition = result.clone().binary(BinaryOp::Lt, Expr::int(low)).binary(
                    BinaryOp::Or,
                    result.clone().binary(BinaryOp::Gt, Expr::int(high)),
                );
                let action = if overflow == Overflow::Trap {
                    "__builtin_trap"
                } else {
                    "__builtin_unreachable"
                };
                self.guard(condition, action);
                self.int_temp(t, result.cast(c))?
            }
            (ArithOp::Shr, ArithSema::ShiftRight { fill, .. }) => {
                shift_in_range(self);
                let input = match fill {
                    ShiftFill::ZeroExtend => unsigned_same(t),
                    ShiftFill::SignExtend => IntType { signed: true, ..t },
                };
                let shifted = left.cast(int_ctype(input)?).binary(BinaryOp::Shr, right);
                self.int_temp(t, shifted.cast(c))?
            }
            _ => return Ok(None),
        }))
    }

    pub fn arith(
        &mut self,
        t: IntType,
        op: ArithOp,
        left: Expr,
        right: Expr,
        semantics: ArithSema,
    ) -> Lift<Expr> {
        if promotes(t)
            && let Some(result) =
                self.promoted_arith(t, op, left.clone(), right.clone(), semantics)?
        {
            return Ok(result);
        }
        let c = int_ctype(t)?;
        let unsigned = int_ctype(unsigned_same(t))?;
        let expression = match (op, semantics) {
            (ArithOp::Add | ArithOp::Sub | ArithOp::Mul, ArithSema::Integer { overflow }) => {
                return self.overflowing(t, op, left, right, overflow);
            }
            (
                ArithOp::Div | ArithOp::Rem,
                ArithSema::Division {
                    min_by_neg_one: None,
                    ..
                },
            ) if t.signed => {
                let by_neg_one = right.clone().binary(BinaryOp::Eq, Expr::int(-1));
                if op == ArithOp::Div {
                    let negated = Expr::literal("0")
                        .cast(unsigned.clone())
                        .binary(BinaryOp::Sub, left.clone().cast(unsigned))
                        .cast(c.clone());
                    by_neg_one.conditional(negated, left.binary(BinaryOp::Div, right))
                } else {
                    let zero = Expr::literal("0").cast(c.clone());
                    by_neg_one.conditional(zero, left.binary(BinaryOp::Rem, right))
                }
            }
            (ArithOp::Div, ArithSema::Division { .. }) => left.binary(BinaryOp::Div, right),
            (ArithOp::Rem, ArithSema::Division { .. }) => left.binary(BinaryOp::Rem, right),
            (ArithOp::And, ArithSema::Exact) => left.binary(BinaryOp::BitAnd, right),
            (ArithOp::Or, ArithSema::Exact) => left.binary(BinaryOp::BitOr, right),
            (ArithOp::Xor, ArithSema::Exact) => left.binary(BinaryOp::BitXor, right),
            (
                ArithOp::Shl,
                ArithSema::ShiftLeft {
                    overflow,
                    negative_left,
                    ..
                },
            ) => match (t.signed, overflow, negative_left) {
                (false, Overflow::Wrap, _) | (true, Overflow::Undefined, Some(_)) => {
                    left.binary(BinaryOp::Shl, right)
                }
                (true, Overflow::Wrap, None) => left.cast(unsigned).binary(BinaryOp::Shl, right),
                _ => return Err(format!("shl with {semantics:?}")),
            },
            (ArithOp::Shr, ArithSema::ShiftRight { fill, .. }) => match (t.signed, fill) {
                (true, ShiftFill::SignExtend) | (false, ShiftFill::ZeroExtend) => {
                    left.binary(BinaryOp::Shr, right)
                }
                (true, ShiftFill::ZeroExtend) => left.cast(unsigned).binary(BinaryOp::Shr, right),
                (false, ShiftFill::SignExtend) => {
                    return Err("sign-extending shr on an unsigned type".to_owned());
                }
            },
            _ => return Err(format!("{op} with {semantics:?}")),
        };
        self.int_temp(t, expression.cast(c))
    }
}
