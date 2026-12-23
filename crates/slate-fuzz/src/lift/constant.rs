use super::Lift;
use super::c::{CType, Declaration, Designator, Expr, Quals, Stmt, UnaryOp};
use super::function::Lowerer;
use super::types::{float_type_of, hex_float, ir_scalar, qualifiers, scalar_ctype};
use super::value::compare_op;
use slate_ir::{
    ConversionKind, Global, Number, Overflow, Place, PlaceKind, StorageDuration, Type,
    UnaryArithOp, Value, ValueKind,
};

pub fn global_name(global: &Global) -> String {
    let stem: String = global
        .variable
        .name
        .chars()
        .filter(|c| c.is_ascii_alphanumeric() || *c == '_')
        .collect();
    match stem.chars().next() {
        Some(first) if !first.is_ascii_digit() => format!("{stem}_{}", global.variable.id.0),
        _ => format!("v_{}", global.variable.id.0),
    }
}

pub struct LiftedGlobal {
    pub declaration: Declaration,
    pub definition: Declaration,
    pub pristine: Option<(Declaration, Stmt)>,
}

impl<'m> Lowerer<'m> {
    fn constant_place(&mut self, place: &'m Place) -> Lift<Expr> {
        match &place.kind {
            PlaceKind::Binding(id) => self
                .global(*id)
                .ok_or_else(|| format!("non-global %{} in a global initializer", id.0)),
            PlaceKind::Field { base, index, .. } => {
                let name = self.types.field_name(&base.ty, *index)?;
                Ok(self.constant_place(base)?.member(name))
            }
            PlaceKind::Index { base, index } => {
                let base = self.constant(base)?;
                Ok(base.index(self.constant(index)?))
            }
            PlaceKind::Deref(pointer) => Ok(self.constant(pointer)?.unary(UnaryOp::Deref)),
            _ => Err("nonconstant place in a global initializer".to_owned()),
        }
    }

    fn scalar_cast(&self, ty: &Type) -> Lift<CType> {
        scalar_ctype(ir_scalar(self.module(), ty)?)
    }

    fn constant(&mut self, value: &'m Value) -> Lift<Expr> {
        Ok(match &value.node.value {
            ValueKind::Constant(Number::FloatBits(bits)) => {
                hex_float(float_type_of(self.module(), &value.ty)?, *bits)?
            }
            ValueKind::Constant(number) => self.number(value, number)?,
            ValueKind::Copy { operand, .. } => self.constant(operand)?,
            ValueKind::Null => {
                self.types.c_type(&value.ty)?;
                Expr::literal("0").cast(CType::Void.pointer())
            }
            ValueKind::Aggregate { members, .. } => {
                let mut list = Vec::new();
                for member in members {
                    let designator = self.designator(&value.ty, member.target)?;
                    list.push((designator, self.constant(&member.value)?));
                }
                Expr::InitList(list)
            }
            ValueKind::CodeUnits(units) => Expr::InitList(
                units
                    .iter()
                    .map(|unit| (Designator::None, Expr::literal(unit.to_string())))
                    .collect(),
            ),
            ValueKind::AddressOf(place) => self.constant_place(place)?.unary(UnaryOp::AddressOf),
            ValueKind::ArrayDecay { place, .. } => self.constant_place(place)?,
            ValueKind::FunctionDecay {
                place:
                    Place {
                        kind: PlaceKind::Binding(id),
                        ..
                    },
            } => self.function_name(*id)?,
            ValueKind::Convert {
                kind: ConversionKind::PointerCast | ConversionKind::IntToPtr,
                operand,
                ..
            } => {
                let cast = self.types.c_type(&value.ty)?;
                self.constant(operand)?.cast(cast)
            }
            ValueKind::Convert {
                kind: ConversionKind::PtrToInt,
                ..
            } => return Err("pointer to integer in a global initializer".to_owned()),
            ValueKind::Convert { operand, .. } => {
                let cast = self.scalar_cast(&value.ty)?;
                self.constant(operand)?.cast(cast)
            }
            ValueKind::PointerOffset {
                pointer,
                amount,
                subtract,
                overflow: Overflow::Undefined,
                ..
            } => {
                let op = if *subtract {
                    super::c::BinaryOp::Sub
                } else {
                    super::c::BinaryOp::Add
                };
                let pointer = self.constant(pointer)?;
                pointer.binary(op, self.constant(amount)?)
            }
            ValueKind::Unary {
                op: op @ (UnaryArithOp::Neg | UnaryArithOp::Not),
                operand,
                ..
            } => {
                let cast = self.scalar_cast(&value.ty)?;
                let op = if *op == UnaryArithOp::Neg {
                    UnaryOp::Neg
                } else {
                    UnaryOp::BitNot
                };
                self.constant(operand)?.unary(op).cast(cast)
            }
            ValueKind::Compare {
                op, left, right, ..
            } => {
                let cast = self.scalar_cast(&value.ty)?;
                let left = self.constant(left)?;
                left.binary(compare_op(*op), self.constant(right)?)
                    .cast(cast)
            }
            _ => return Err("nonconstant global initializer".to_owned()),
        })
    }

    pub fn global_object(&mut self, global: &'m Global) -> Lift<LiftedGlobal> {
        let variable = &global.variable;
        if !global.definition && !global.common {
            return Err("no definition".to_owned());
        }
        if variable.storage != StorageDuration::Static {
            return Err("thread-local storage".to_owned());
        }
        let symbol = &global.symbol;
        if symbol.alias.is_some() || symbol.weakref.is_some() || symbol.ifunc.is_some() {
            return Err("aliased symbol".to_owned());
        }
        if variable.register.is_some() {
            return Err("register variable".to_owned());
        }
        if matches!(
            variable.ty,
            Type::Function { .. } | Type::VariableArray { .. } | Type::Array { length: None, .. }
        ) {
            return Err(format!("{} object", variable.ty));
        }
        let name = global_name(global);
        let readonly = variable.is_const || variable.constexpr;
        let ty = self.types.c_type(&variable.ty)?;
        let init = variable
            .initializer
            .as_ref()
            .map(|value| self.constant(value))
            .transpose()?;
        let declaration = Declaration {
            is_static: true,
            align: variable.alignment,
            ty: ty.clone().qualified(qualifiers(readonly, variable.access)?),
            name: name.clone(),
            init: None,
        };
        let pristine = (!readonly).then(|| {
            let twin = format!("slate_lift_init_{}", variable.id.0);
            let reset = Stmt::call(
                "memcpy",
                vec![
                    Expr::name(&name)
                        .unary(UnaryOp::AddressOf)
                        .cast(CType::Void.pointer()),
                    Expr::name(&twin).unary(UnaryOp::AddressOf),
                    Expr::SizeofValue(Box::new(Expr::name(&name))),
                ],
            );
            let twin = Declaration {
                is_static: true,
                align: None,
                ty: ty.qualified(Quals::CONST),
                name: twin,
                init: init.clone(),
            };
            (twin, reset)
        });
        Ok(LiftedGlobal {
            definition: Declaration {
                init,
                ..declaration.clone()
            },
            declaration,
            pristine,
        })
    }
}
