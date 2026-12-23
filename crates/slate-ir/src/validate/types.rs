use super::*;
use Type::*;

fn integer(t: &Type) -> bool {
    matches!(t, Numeric(NumericType::Integer { .. }))
}

fn integral(t: &Type) -> bool {
    integer(t)
        || matches!(
            t,
            Bool | Vector {
                element: NumericType::Integer { .. },
                ..
            }
        )
}

fn pointer(t: &Type) -> bool {
    matches!(t, Pointer { .. } | BlockPointer { .. })
}

fn number(t: &Type) -> bool {
    t.numeric_domain().is_some() || matches!(t, FixedPoint(_) | Vector { .. })
}

fn arithmetic(op: ArithOp, a: &Type, b: &Type, ty: &Type) -> bool {
    use NumericDomain::*;
    let (Some((x, l)), Some((y, r)), Some((z, out))) =
        (a.numeric_domain(), b.numeric_domain(), ty.numeric_domain())
    else {
        return a == b && a == ty && number(a);
    };
    let product = matches!(op, ArithOp::Mul | ArithOp::Div);
    let expected = match (l, r) {
        (Complex, _) | (_, Complex) => Complex,
        (Real, Real) => Real,
        (Imaginary, Imaginary) if product => Real,
        (Imaginary, Imaginary) => Imaginary,
        _ if product => Imaginary,
        _ => Complex,
    };
    x == y && y == z && out == expected
}

impl Check<'_> {
    fn compatible(&self, a: &Type, b: &Type) -> bool {
        if a == b {
            return true;
        }
        match (a, b) {
            (
                Array {
                    element: x,
                    length: m,
                },
                Array {
                    element: y,
                    length: n,
                },
            ) => (m.is_none() || n.is_none()) && self.compatible(x, y),
            (
                VariableArray {
                    element: x,
                    extent: m,
                },
                VariableArray {
                    element: y,
                    extent: n,
                },
            ) => {
                (*m == VariableExtent::Unspecified || *n == VariableExtent::Unspecified)
                    && self.compatible(x, y)
            }
            (
                Pointer {
                    pointee: x,
                    space: s,
                    is_const: i,
                    access: u,
                },
                Pointer {
                    pointee: y,
                    space: t,
                    is_const: j,
                    access: v,
                },
            ) => s == t && i == j && u == v && self.compatible(x, y),
            (Defined(_), Defined(_)) => match (self.definition(a), self.definition(b)) {
                (
                    Some(TypeDefinitionKind::Record {
                        fields: Some(x),
                        kind: k,
                        ..
                    }),
                    Some(TypeDefinitionKind::Record {
                        fields: Some(y),
                        kind: l,
                        ..
                    }),
                ) => {
                    std::mem::discriminant(k) == std::mem::discriminant(l)
                        && x.len() == y.len()
                        && x.iter().zip(y).all(|(x, y)| {
                            x.name == y.name && x.ty == y.ty && x.bit_width == y.bit_width
                        })
                }
                _ => false,
            },
            _ => false,
        }
    }

    fn conversion(&self, kind: ConversionKind, from: &Type, to: &Type) -> bool {
        use ConversionKind::*;
        if let (
            Vector {
                element: a,
                lanes: m,
                ..
            },
            Vector {
                element: b,
                lanes: n,
                ..
            },
        ) = (from, to)
            && !matches!(kind, VectorBitCast | BitCast)
        {
            return m == n && self.conversion(kind, &Numeric(*a), &Numeric(*b));
        }
        let float = |t: &Type| matches!(t, Numeric(NumericType::Float(_)));
        let fixed = |t: &Type| matches!(t, FixedPoint(_));
        let imaginary = |t: &Type| matches!(t, Imaginary(_));
        let complex = |t: &Type| matches!(t, Complex(_));
        let vector = |t: &Type| matches!(t, Vector { .. });
        let real = |t: &Type| matches!(t, Numeric(_));
        let enumeration = |t: &Type, int: &Type| {
            matches!(self.definition(t),
            Some(TypeDefinitionKind::Enum { underlying: Some(u), .. }) if u == int)
        };
        match kind {
            Widen | Truncate | Reinterpret => {
                let (Some((a, sa)), Some((b, sb))) = (from.integer_bits(), to.integer_bits())
                else {
                    return false;
                };
                integer(from)
                    && integer(to)
                    && match kind {
                        Widen => a < b && sa == sb,
                        Truncate => a > b && sa == sb,
                        _ => a == b,
                    }
            }
            FromBool => *from == Bool && integer(to),
            IntToFloat => integer(from) && float(to),
            FloatToInt => float(from) && integer(to),
            FloatWiden | FloatNarrow | FloatConvert => {
                let (Numeric(NumericType::Float(a)), Numeric(NumericType::Float(b))) = (from, to)
                else {
                    return false;
                };
                match kind {
                    FloatWiden => b.widens_from(*a),
                    FloatNarrow => !b.widens_from(*a) && a.is_decimal() == b.is_decimal(),
                    _ => a.is_decimal() != b.is_decimal(),
                }
            }
            BitCast | VectorBitCast => {
                if kind == VectorBitCast && !vector(from) && !vector(to) {
                    return false;
                }
                !matches!(to, VariableArray { .. } | Void | Type::Function { .. })
                    && self
                        .size(from)
                        .zip(self.size(to))
                        .is_none_or(|(a, b)| a == b)
            }
            PointerCast => {
                pointer(from)
                    && pointer(to)
                    && !matches!((from,to),(Pointer{space:x,..},Pointer{space:y,..}) if x!=y)
            }
            AddressSpaceCast => {
                matches!((from,to), (Pointer{space:a,..},Pointer{space:b,..}) if a != b)
            }
            RealToComplex => real(from) && complex(to),
            ComplexToReal | ComplexToImag => complex(from) && real(to),
            ComplexConvert => complex(from) && complex(to),
            RealToImaginary => real(from) && imaginary(to),
            ImaginaryToReal => imaginary(from) && real(to),
            ImaginaryToComplex => imaginary(from) && complex(to),
            ComplexToImaginary => complex(from) && imaginary(to),
            ImaginaryConvert => imaginary(from) && imaginary(to),
            VectorSplat => matches!(to, Vector{element,..} if *from == Numeric(*element)),
            IntToFixed => integer(from) && fixed(to),
            FixedToInt => fixed(from) && integer(to),
            FloatToFixed => float(from) && fixed(to),
            FixedToFloat => fixed(from) && float(to),
            FixedConvert => fixed(from) && fixed(to),
            EnumToInt => enumeration(from, to),
            IntToEnum => enumeration(to, from),
            PtrToInt => pointer(from) && integer(to),
            IntToPtr => from.integer_bits().is_some() && pointer(to),
        }
    }

    pub(super) fn check_value(&mut self, v: &Value) {
        use ValueKind::*;
        let ty = &v.ty;
        let id = v.node.id;
        if matches!(ty, Defined(_)) && self.definition(ty).is_none() {
            self.fail(id, format!("unknown result type {ty}"))
        }
        match &v.node.value {
            Call {
                callee: Callee::Direct(f),
                ..
            } if !self.functions.contains(f) => {
                self.fail(id, format!("callee %{} is out of scope", f.0))
            }
            Store { place, value, .. } if !self.compatible(&place.ty, &value.ty) => {
                self.fail(id, format!("store of {} into {}", value.ty, place.ty))
            }
            Arith {
                op, left, right, ..
            } => {
                use ArithOp::*;
                let (a, b) = (&left.ty, &right.ty);
                let valid = match op {
                    Shl | Shr => {
                        a == ty && (integral(a) || matches!(a, FixedPoint(_))) && integral(b)
                    }
                    And | Or | Xor | Rem => a == b && a == ty && integral(a),
                    Add | Sub | Mul | Div => arithmetic(*op, a, b, ty),
                    MinNum | MaxNum | Minimum | Maximum | MinimumNum | MaximumNum => {
                        a == b && a == ty && matches!(a, Numeric(NumericType::Float(_)))
                    }
                };
                if !valid {
                    self.fail(id, format!("invalid {op} operands {a}, {b} for {ty}"))
                }
            }
            Unary { op, operand, .. } => {
                if operand.ty != *ty
                    || match op {
                        UnaryArithOp::Not => !integral(ty) && !matches!(ty, Complex(_)),
                        UnaryArithOp::Neg => !number(ty),
                        UnaryArithOp::ByteSwap => false,
                    }
                {
                    self.fail(id, format!("invalid {op} operand {} for {ty}", operand.ty))
                }
            }
            Compare {
                op, left, right, ..
            } => {
                let a = &left.ty;
                let result = match (a, ty) {
                    (Vector { lanes, .. }, Vector { lanes: n, .. }) => lanes == n && integral(ty),
                    _ => *ty == Bool,
                };
                let mixed = a
                    .numeric_domain()
                    .zip(right.ty.numeric_domain())
                    .is_some_and(|((l, _), (r, _))| l == r);
                if !matches!(op, CompareOp::Eq | CompareOp::Ne)
                    && matches!(a, Complex(_) | Imaginary(_))
                {
                    self.fail(id, "ordered comparison of complex or imaginary values")
                }
                if !result
                    || !(mixed || (*a == right.ty && (number(a) || pointer(a) || *a == Bool)))
                {
                    self.fail(
                        id,
                        format!("invalid comparison of {a} and {} yielding {ty}", right.ty),
                    )
                }
            }
            Logical { left, right, .. } if *ty != Bool || left.ty != Bool || right.ty != Bool => {
                self.fail(id, "logical operands and result must be bool")
            }
            Convert { kind, operand, .. } if !self.conversion(*kind, &operand.ty, ty) => {
                self.fail(id, format!("invalid {kind} from {} to {ty}", operand.ty))
            }
            Conditional {
                condition,
                then_value,
                else_value,
            } if condition.ty != Bool
                || !self.compatible(&then_value.ty, ty)
                || !self.compatible(&else_value.ty, ty) =>
            {
                self.fail(
                    id,
                    format!(
                        "invalid conditional on {} with arms {}, {} for {ty}",
                        condition.ty, then_value.ty, else_value.ty
                    ),
                )
            }
            Update {
                place,
                ordering: Some(_),
                ..
            } if place.ty == Type::integer(8, false) => self.atomic_byte = Some(place.id),
            Read { place, .. } if place.ty != *ty => {
                self.fail(id, format!("read of {} as {ty}", place.ty))
            }
            StatementExpression(_) => self.open(),
            Capture { id, extent, .. } => {
                self.open();
                self.bind(*id, &extent.ty);
            }
            _ => {}
        }
    }

    pub(super) fn check_place(&mut self, p: &Place) {
        use PlaceKind::*;
        let expected = match &p.kind {
            Binding(id) => {
                if self.functions.contains(id) && matches!(p.ty, Type::Function { .. }) {
                    return;
                }
                self.bindings.get(id)
            }
            Deref(value) => match &value.ty {
                Pointer { pointee, .. } if **pointee == Bool && self.atomic_byte == Some(p.id) => {
                    return;
                }
                Pointer { pointee, .. } => Some(pointee.as_ref()),
                BlockPointer { function } => Some(function.as_ref()),
                _ => None,
            },
            Index { base, index } if integer(&index.ty) => match &base.ty {
                Pointer { pointee, .. } => Some(pointee.as_ref()),
                Array { element, .. } | VariableArray { element, .. } => Some(element.as_ref()),
                _ => None,
            },
            Field { base, index, .. } => match self.definition(&base.ty) {
                Some(TypeDefinitionKind::Record {
                    fields: Some(fields),
                    ..
                }) => fields.get(*index).map(|field| &field.ty),
                _ => None,
            },
            CompoundLiteral { initializer, .. } | Temporary { initializer, .. } => {
                Some(&initializer.ty)
            }
            ComplexPart { base, .. } => match base.ty {
                Complex(n) if p.ty == Numeric(n) => return,
                _ => None,
            },
            Lane { base, index } => match base.ty {
                Vector { element, .. } if integer(&index.ty) && p.ty == Numeric(element) => return,
                _ => None,
            },
            Swizzle { base, lanes } => match (&base.ty, &p.ty) {
                (
                    Vector {
                        element, lanes: n, ..
                    },
                    Vector {
                        element: e,
                        lanes: m,
                        ..
                    },
                ) if element == e && *m as usize == lanes.len() && lanes.iter().all(|i| i < n) => {
                    return;
                }
                _ => None,
            },
            Index { .. } => None,
        };
        match expected {
            Some(t) if !self.compatible(t, &p.ty) => {
                self.fail(p.id, format!("place has type {}, expected {t}", p.ty))
            }
            None => match &p.kind {
                Binding(id) => self.fail(p.id, format!("binding %{} is out of scope", id.0)),
                _ => self.fail(p.id, format!("invalid place {p} of type {}", p.ty)),
            },
            _ => {}
        }
    }
}
