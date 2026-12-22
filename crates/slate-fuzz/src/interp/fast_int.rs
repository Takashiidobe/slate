use super::{Int, IntType, Site, Stop, UbKind, overflowed, unsupported};
use num_bigint::BigInt;
use slate_ir::{ArithOp, CompareOp, Number, Overflow, ShiftFill};

#[derive(Debug, Clone, PartialEq, Eq)]
pub(crate) enum IntRepr {
    /// Two's-complement bits masked to `ty.width` (invariant: `ty.width <= 128`,
    /// all bits above `ty.width` are zero).
    Small(u128),
    /// Canonical `BigInt` value in `ty.min()..=ty.max()` (used when `ty.width > 128`).
    Big(BigInt),
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub(crate) struct FastInt {
    pub(crate) ty: IntType,
    pub(crate) repr: IntRepr,
}

#[inline]
pub(crate) fn mask(width: u32) -> u128 {
    if width >= 128 {
        u128::MAX
    } else {
        (1u128 << width) - 1
    }
}

#[inline]
pub(crate) fn sign_extend(bits: u128, width: u32) -> i128 {
    let shift = 128 - width;
    ((bits as i128) << shift) >> shift
}

#[inline]
fn min_signed(width: u32) -> i128 {
    if width == 128 {
        i128::MIN
    } else {
        -(1i128 << (width - 1))
    }
}

#[inline]
fn max_signed(width: u32) -> i128 {
    if width == 128 {
        i128::MAX
    } else {
        (1i128 << (width - 1)) - 1
    }
}

#[inline]
fn fits_signed(value: i128, width: u32) -> bool {
    value >= min_signed(width) && value <= max_signed(width)
}

#[inline]
fn overflow_i128(
    exact: Option<i128>,
    wrap_bits: u128,
    ty: IntType,
    overflow: Overflow,
    at: Site,
) -> Result<FastInt, Stop> {
    if let Some(value) = exact
        && fits_signed(value, ty.width)
    {
        return Ok(FastInt {
            ty,
            repr: IntRepr::Small((value as u128) & mask(ty.width)),
        });
    }
    match overflow {
        Overflow::Wrap => Ok(FastInt {
            ty,
            repr: IntRepr::Small(wrap_bits & mask(ty.width)),
        }),
        Overflow::Undefined => Err(Stop::Ub {
            kind: UbKind::SignedOverflow,
            at,
        }),
        Overflow::Trap => Err(Stop::Trap { at }),
    }
}

#[inline]
fn overflow_u128(
    exact: Option<u128>,
    wrap_bits: u128,
    ty: IntType,
    overflow: Overflow,
    at: Site,
) -> Result<FastInt, Stop> {
    if let Some(value) = exact
        && value <= mask(ty.width)
    {
        return Ok(FastInt {
            ty,
            repr: IntRepr::Small(value),
        });
    }
    match overflow {
        Overflow::Wrap => Ok(FastInt {
            ty,
            repr: IntRepr::Small(wrap_bits & mask(ty.width)),
        }),
        Overflow::Undefined => Err(Stop::Ub {
            kind: UbKind::SignedOverflow,
            at,
        }),
        Overflow::Trap => Err(Stop::Trap { at }),
    }
}

impl FastInt {
    #[inline]
    pub(crate) fn zero(ty: IntType) -> Self {
        if ty.width <= 128 {
            Self {
                ty,
                repr: IntRepr::Small(0),
            }
        } else {
            Self {
                ty,
                repr: IntRepr::Big(BigInt::from(0)),
            }
        }
    }

    #[inline]
    pub(crate) fn truth(flag: bool, ty: IntType) -> Self {
        if ty.width <= 128 {
            Self {
                ty,
                repr: IntRepr::Small(u128::from(flag)),
            }
        } else {
            Self {
                ty,
                repr: IntRepr::Big(BigInt::from(u8::from(flag))),
            }
        }
    }

    #[inline]
    pub(crate) fn from_u64_wrapped(value: u64, ty: IntType) -> Self {
        if ty.width <= 128 {
            Self {
                ty,
                repr: IntRepr::Small(u128::from(value) & mask(ty.width)),
            }
        } else {
            Self {
                ty,
                repr: IntRepr::Big(ty.wrap(&BigInt::from(value))),
            }
        }
    }

    #[inline]
    pub(crate) fn from_u64_checked(value: u64, ty: IntType) -> Option<Self> {
        if ty.width <= 128 {
            let v = u128::from(value);
            let ok = if ty.signed {
                fits_signed(v as i128, ty.width)
            } else {
                v <= mask(ty.width)
            };
            ok.then_some(Self {
                ty,
                repr: IntRepr::Small(v & mask(ty.width)),
            })
        } else {
            let exact = BigInt::from(value);
            ty.fits(&exact).then_some(Self {
                ty,
                repr: IntRepr::Big(exact),
            })
        }
    }

    #[inline]
    pub(crate) fn from_number(number: &Number, ty: IntType) -> Result<Option<Self>, Stop> {
        if ty.width <= 128 {
            match number {
                Number::Bool(flag) => {
                    return Ok(Some(Self {
                        ty,
                        repr: IntRepr::Small(u128::from(*flag)),
                    }));
                }
                Number::Integer(magnitude) => {
                    if let Ok(v) = u128::try_from(magnitude) {
                        let ok = if ty.signed {
                            v <= max_signed(ty.width) as u128
                        } else {
                            v <= mask(ty.width)
                        };
                        return Ok(ok.then_some(Self {
                            ty,
                            repr: IntRepr::Small(v),
                        }));
                    }
                    return Ok(None);
                }
                Number::SignedInteger(signed) => {
                    if let Ok(v) = i128::try_from(signed) {
                        let ok = if ty.signed {
                            fits_signed(v, ty.width)
                        } else {
                            v >= 0 && (v as u128) <= mask(ty.width)
                        };
                        return Ok(ok.then_some(Self {
                            ty,
                            repr: IntRepr::Small((v as u128) & mask(ty.width)),
                        }));
                    }
                    return Ok(None);
                }
                Number::FloatBits(_) | Number::DecimalFloat(_) => {
                    return unsupported("floating constant");
                }
            }
        }
        let exact = match number {
            Number::Bool(flag) => BigInt::from(u8::from(*flag)),
            Number::Integer(magnitude) => BigInt::from(magnitude.clone()),
            Number::SignedInteger(signed) => signed.clone(),
            Number::FloatBits(_) | Number::DecimalFloat(_) => {
                return unsupported("floating constant");
            }
        };
        Ok(ty.fits(&exact).then_some(Self {
            ty,
            repr: IntRepr::Big(exact),
        }))
    }

    #[inline]
    pub(crate) fn from_int(int: &Int) -> Self {
        if int.ty.width <= 128 {
            let bits = if int.ty.signed {
                i128::try_from(&int.value).unwrap_or(0) as u128
            } else {
                u128::try_from(&int.value).unwrap_or(0)
            };
            Self {
                ty: int.ty,
                repr: IntRepr::Small(bits & mask(int.ty.width)),
            }
        } else {
            Self {
                ty: int.ty,
                repr: IntRepr::Big(int.value.clone()),
            }
        }
    }

    #[inline]
    pub(crate) fn to_int(&self) -> Int {
        let value = match &self.repr {
            IntRepr::Small(bits) => {
                if self.ty.signed {
                    BigInt::from(sign_extend(*bits, self.ty.width))
                } else {
                    BigInt::from(*bits)
                }
            }
            IntRepr::Big(big) => big.clone(),
        };
        Int::new(value, self.ty)
    }

    #[inline]
    pub(crate) fn to_bigint(&self) -> BigInt {
        match &self.repr {
            IntRepr::Small(bits) => {
                if self.ty.signed {
                    BigInt::from(sign_extend(*bits, self.ty.width))
                } else {
                    BigInt::from(*bits)
                }
            }
            IntRepr::Big(big) => big.clone(),
        }
    }

    #[inline]
    pub(crate) fn is_true(&self) -> bool {
        match &self.repr {
            IntRepr::Small(bits) => *bits != 0,
            IntRepr::Big(big) => *big != BigInt::from(0),
        }
    }

    #[inline]
    pub(crate) fn neg(&self, overflow: Overflow, at: Site) -> Result<Self, Stop> {
        if let IntRepr::Small(bits) = self.repr {
            let ty = self.ty;
            if ty.signed {
                let li = sign_extend(bits, ty.width);
                return overflow_i128(li.checked_neg(), bits.wrapping_neg(), ty, overflow, at);
            }
            let exact = (bits == 0).then_some(0);
            return overflow_u128(exact, bits.wrapping_neg(), ty, overflow, at);
        }
        let val = overflowed(-self.to_bigint(), self.ty, overflow, at)?;
        Ok(Self {
            ty: self.ty,
            repr: IntRepr::Big(val),
        })
    }

    #[inline]
    pub(crate) fn not(&self) -> Self {
        match &self.repr {
            IntRepr::Small(bits) => Self {
                ty: self.ty,
                repr: IntRepr::Small((!bits) & mask(self.ty.width)),
            },
            IntRepr::Big(big) => Self {
                ty: self.ty,
                repr: IntRepr::Big(self.ty.wrap(&!big)),
            },
        }
    }

    #[inline]
    pub(crate) fn convert_to(&self, to: IntType) -> Self {
        if let IntRepr::Small(bits) = self.repr
            && to.width <= 128
        {
            let ext = if self.ty.signed {
                sign_extend(bits, self.ty.width) as u128
            } else {
                bits
            };
            return Self {
                ty: to,
                repr: IntRepr::Small(ext & mask(to.width)),
            };
        }
        Self::from_int(&Int::new(to.wrap(&self.to_bigint()), to))
    }

    #[inline]
    pub(crate) fn compare(&self, other: &Self, op: CompareOp) -> bool {
        if let (IntRepr::Small(l), IntRepr::Small(r)) = (&self.repr, &other.repr) {
            if self.ty.signed {
                let li = sign_extend(*l, self.ty.width);
                let ri = sign_extend(*r, other.ty.width);
                return match op {
                    CompareOp::Eq => li == ri,
                    CompareOp::Ne => li != ri,
                    CompareOp::Lt => li < ri,
                    CompareOp::Le => li <= ri,
                    CompareOp::Gt => li > ri,
                    CompareOp::Ge => li >= ri,
                };
            }
            return match op {
                CompareOp::Eq => l == r,
                CompareOp::Ne => l != r,
                CompareOp::Lt => l < r,
                CompareOp::Le => l <= r,
                CompareOp::Gt => l > r,
                CompareOp::Ge => l >= r,
            };
        }
        let l = self.to_bigint();
        let r = other.to_bigint();
        match op {
            CompareOp::Eq => l == r,
            CompareOp::Ne => l != r,
            CompareOp::Lt => l < r,
            CompareOp::Le => l <= r,
            CompareOp::Gt => l > r,
            CompareOp::Ge => l >= r,
        }
    }

    #[inline]
    pub(crate) fn add_sub_mul(
        &self,
        other: &Self,
        op: ArithOp,
        overflow: Overflow,
        at: Site,
    ) -> Result<Self, Stop> {
        if let (IntRepr::Small(l), IntRepr::Small(r)) = (&self.repr, &other.repr) {
            let ty = self.ty;
            if ty.signed {
                let li = sign_extend(*l, ty.width);
                let ri = sign_extend(*r, ty.width);
                let (exact, wrap) = match op {
                    ArithOp::Add => (li.checked_add(ri), l.wrapping_add(*r)),
                    ArithOp::Sub => (li.checked_sub(ri), l.wrapping_sub(*r)),
                    _ => (li.checked_mul(ri), l.wrapping_mul(*r)),
                };
                return overflow_i128(exact, wrap, ty, overflow, at);
            }
            let (exact, wrap) = match op {
                ArithOp::Add => (l.checked_add(*r), l.wrapping_add(*r)),
                ArithOp::Sub => (l.checked_sub(*r), l.wrapping_sub(*r)),
                _ => (l.checked_mul(*r), l.wrapping_mul(*r)),
            };
            return overflow_u128(exact, wrap, ty, overflow, at);
        }
        let (l, r) = (self.to_bigint(), other.to_bigint());
        let exact = match op {
            ArithOp::Add => l + r,
            ArithOp::Sub => l - r,
            _ => l * r,
        };
        Ok(Self {
            ty: self.ty,
            repr: IntRepr::Big(overflowed(exact, self.ty, overflow, at)?),
        })
    }

    #[inline]
    pub(crate) fn div_rem(
        &self,
        other: &Self,
        op: ArithOp,
        min_by_neg_one: Option<slate_ir::UbPolicy>,
        at: Site,
    ) -> Result<Self, Stop> {
        if let (IntRepr::Small(l), IntRepr::Small(r)) = (&self.repr, &other.repr) {
            let ty = self.ty;
            if *r == 0 {
                return Err(Stop::Ub {
                    kind: UbKind::DivisionByZero,
                    at,
                });
            }
            if ty.signed {
                let li = sign_extend(*l, ty.width);
                let ri = sign_extend(*r, ty.width);
                if li == min_signed(ty.width) && ri == -1 {
                    if min_by_neg_one.is_some() {
                        return Err(Stop::Ub {
                            kind: UbKind::DivisionOverflow,
                            at,
                        });
                    }
                    let bits = if op == ArithOp::Div { *l } else { 0 };
                    return Ok(Self {
                        ty,
                        repr: IntRepr::Small(bits),
                    });
                }
                let out = if op == ArithOp::Div { li / ri } else { li % ri };
                return Ok(Self {
                    ty,
                    repr: IntRepr::Small((out as u128) & mask(ty.width)),
                });
            }
            let out = if op == ArithOp::Div { l / r } else { l % r };
            return Ok(Self {
                ty,
                repr: IntRepr::Small(out),
            });
        }
        let (l, r) = (self.to_bigint(), other.to_bigint());
        let zero = BigInt::from(0);
        if r == zero {
            return Err(Stop::Ub {
                kind: UbKind::DivisionByZero,
                at,
            });
        }
        let quotient = &l / &r;
        if !self.ty.fits(&quotient) && min_by_neg_one.is_some() {
            return Err(Stop::Ub {
                kind: UbKind::DivisionOverflow,
                at,
            });
        }
        let res = if op == ArithOp::Div {
            self.ty.wrap(&quotient)
        } else {
            l % r
        };
        Ok(Self {
            ty: self.ty,
            repr: IntRepr::Big(res),
        })
    }

    #[inline]
    pub(crate) fn bitwise(&self, other: &Self, op: ArithOp) -> Self {
        if let (IntRepr::Small(l), IntRepr::Small(r)) = (&self.repr, &other.repr) {
            let bits = match op {
                ArithOp::And => l & r,
                ArithOp::Or => l | r,
                _ => l ^ r,
            };
            return Self {
                ty: self.ty,
                repr: IntRepr::Small(bits),
            };
        }
        let (l, r) = (self.to_bigint(), other.to_bigint());
        let out = match op {
            ArithOp::And => l & r,
            ArithOp::Or => l | r,
            _ => l ^ r,
        };
        Self {
            ty: self.ty,
            repr: IntRepr::Big(out),
        }
    }

    #[inline]
    fn shift_amount(&self, width: u32, at: &Site) -> Result<u32, Stop> {
        match &self.repr {
            IntRepr::Small(bits) => {
                if self.ty.signed {
                    let v = sign_extend(*bits, self.ty.width);
                    if v < 0 || v >= i128::from(width) {
                        return Err(Stop::Ub {
                            kind: UbKind::ShiftAmount,
                            at: at.clone(),
                        });
                    }
                    Ok(v as u32)
                } else {
                    if *bits >= u128::from(width) {
                        return Err(Stop::Ub {
                            kind: UbKind::ShiftAmount,
                            at: at.clone(),
                        });
                    }
                    Ok(*bits as u32)
                }
            }
            IntRepr::Big(r) => {
                if *r < BigInt::from(0) || *r >= BigInt::from(width) {
                    return Err(Stop::Ub {
                        kind: UbKind::ShiftAmount,
                        at: at.clone(),
                    });
                }
                u32::try_from(r).or_else(|_| unsupported("shift amount"))
            }
        }
    }

    #[inline]
    pub(crate) fn shl(
        &self,
        right: &Self,
        overflow: Overflow,
        negative_left: Option<slate_ir::UbPolicy>,
        at: Site,
    ) -> Result<Self, Stop> {
        let amount = right.shift_amount(self.ty.width, &at)?;
        if let IntRepr::Small(l) = self.repr {
            let ty = self.ty;
            if negative_left.is_some() && ty.signed && sign_extend(l, ty.width) < 0 {
                return Err(Stop::Ub {
                    kind: UbKind::NegativeShift,
                    at,
                });
            }
            let wrapped = (l << amount) & mask(ty.width);
            if overflow == Overflow::Wrap {
                return Ok(Self {
                    ty,
                    repr: IntRepr::Small(wrapped),
                });
            }
            let fits = if ty.signed {
                let li = sign_extend(l, ty.width);
                let shifted = li << amount;
                (shifted >> amount) == li && fits_signed(shifted, ty.width)
            } else {
                (wrapped >> amount) == l
            };
            if fits {
                return Ok(Self {
                    ty,
                    repr: IntRepr::Small(wrapped),
                });
            }
            return match overflow {
                Overflow::Undefined => Err(Stop::Ub {
                    kind: UbKind::ShiftOverflow,
                    at,
                }),
                Overflow::Trap => Err(Stop::Trap { at }),
                Overflow::Wrap => Ok(Self {
                    ty,
                    repr: IntRepr::Small(wrapped),
                }),
            };
        }
        let l = self.to_bigint();
        if negative_left.is_some() && l < BigInt::from(0) {
            return Err(Stop::Ub {
                kind: UbKind::NegativeShift,
                at,
            });
        }
        let exact = l << (amount as usize);
        if !self.ty.fits(&exact) && overflow == Overflow::Undefined {
            return Err(Stop::Ub {
                kind: UbKind::ShiftOverflow,
                at,
            });
        }
        Ok(Self {
            ty: self.ty,
            repr: IntRepr::Big(overflowed(exact, self.ty, overflow, at)?),
        })
    }

    #[inline]
    pub(crate) fn shr(&self, right: &Self, fill: ShiftFill, at: Site) -> Result<Self, Stop> {
        let amount = right.shift_amount(self.ty.width, &at)?;
        if let IntRepr::Small(l) = self.repr {
            let ty = self.ty;
            let bits = if fill == ShiftFill::SignExtend {
                ((sign_extend(l, ty.width) >> amount) as u128) & mask(ty.width)
            } else {
                (l >> amount) & mask(ty.width)
            };
            return Ok(Self {
                ty,
                repr: IntRepr::Small(bits),
            });
        }
        let l = self.to_bigint();
        let fill_type = IntType {
            width: self.ty.width,
            signed: fill == ShiftFill::SignExtend,
            boolean: false,
            bit_precise: self.ty.bit_precise,
        };
        Ok(Self {
            ty: self.ty,
            repr: IntRepr::Big(self.ty.wrap(&(fill_type.wrap(&l) >> (amount as usize)))),
        })
    }
}
