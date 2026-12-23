use super::libc_calls::method_call;
use super::*;
use rustc_apfloat::{
    Float,
    ieee::{Half, Quad},
};
use slate_ir::target_info::TargetFamily;
use slate_parser::const_expr::{Encoding, Radix};

const MAX_ZERO_PADDED_ELEMENTS: u64 = 16;

fn byte_swapped(value: Expr, prim: Prim) -> Expr {
    if !matches!(prim, Prim::F16 | Prim::F32 | Prim::F64 | Prim::F128) {
        return method_call(value, "swap_bytes", Vec::new());
    }
    let bits = method_call(value, "to_bits", Vec::new());
    Expr::Call {
        func: Box::new(Expr::var(
            format!(
                "{}::from_bits",
                crate::backend::codegen::type_to_string(&rust::Type::Prim(prim))
            )
            .as_str()
            .into(),
        )),
        args: vec![method_call(bits, "swap_bytes", Vec::new())],
        binding: CallBinding::Generated,
        unsafe_: rust::Unsafe(false),
    }
}

pub(super) fn is_small_bit_precise(ty: &ir::Type) -> bool {
    matches!(
        ty,
        ir::Type::Numeric(ir::NumericType::Integer {
            bit_precise: true,
            ..
        })
    ) && odd_width(ty).is_some()
}

pub(super) fn odd_width(ty: &ir::Type) -> Option<(u32, bool, Prim)> {
    let ir::Type::Numeric(ir::NumericType::Integer {
        width,
        signed,
        bit_precise,
    }) = *ty
    else {
        return None;
    };
    let container = match (width, signed) {
        (8 | 16 | 32 | 64 | 128, _) | (129.., _) | (0, _) => return None,
        (65.., _) if bit_precise => return None,
        (..8, true) => Prim::I8,
        (..8, false) => Prim::U8,
        (..16, true) => Prim::I16,
        (..16, false) => Prim::U16,
        (..32, true) => Prim::I32,
        (..32, false) => Prim::U32,
        (..64, true) => Prim::I64,
        (..64, false) => Prim::U64,
        (_, true) => Prim::I128,
        (_, false) => Prim::U128,
    };
    Some((width, signed, container))
}

fn thin_pointer(ty: &rust::Type) -> bool {
    matches!(
        ty,
        rust::Type::Ptr { inner, .. } if !matches!(
            **inner,
            rust::Type::Slice(_) | rust::Type::Str | rust::Type::VaList | rust::Type::Variadic
        )
    )
}

fn is_byte_ptr(ty: &rust::Type) -> bool {
    let rust::Type::Ptr { inner, .. } = ty else {
        return false;
    };
    match **inner {
        rust::Type::CLib(rust::CLibType::CHAR) => true,
        rust::Type::Prim(prim) => matches!(prim.resolved(), Prim::I8 | Prim::U8),
        _ => false,
    }
}

fn is_c_char_const_ptr(ty: &rust::Type, rust_char_signed: bool) -> bool {
    let c_char = if rust_char_signed { Prim::I8 } else { Prim::U8 };
    matches!(ty, rust::Type::Ptr { mutable: false, inner } if **inner == rust::Type::CLib(rust::CLibType::CHAR) || matches!(**inner, rust::Type::Prim(prim) if prim.resolved() == c_char))
}

pub(super) fn integer_prim(ty: &rust::Type) -> bool {
    matches!(
        ty,
        rust::Type::Prim(prim) if !matches!(
            prim.resolved(),
            Prim::Bool | Prim::F16 | Prim::F32 | Prim::F64 | Prim::F128
        )
    )
}

pub(super) fn bit_count_method(builtin: &str) -> Option<&'static str> {
    match builtin {
        "__builtin_clz"
        | "__builtin_clzl"
        | "__builtin_clzll"
        | "__builtin_clzg"
        | "__builtin_elementwise_clzg"
        | "__builtin_arm_clz"
        | "__builtin_arm_clz64"
        | "__lzcnt16"
        | "__lzcnt"
        | "__lzcnt64" => Some("leading_zeros"),
        "__builtin_ctz"
        | "__builtin_ctzl"
        | "__builtin_ctzll"
        | "__builtin_ctzg"
        | "__builtin_elementwise_ctzg" => Some("trailing_zeros"),
        "__builtin_popcount"
        | "__builtin_popcountl"
        | "__builtin_popcountll"
        | "__builtin_popcountg"
        | "__popcnt16"
        | "__popcnt"
        | "__popcnt64" => Some("count_ones"),
        _ => None,
    }
}

pub(super) fn is_find_first_set(builtin: &str) -> bool {
    matches!(
        builtin,
        "__builtin_ffs" | "__builtin_ffsl" | "__builtin_ffsll" | "__builtin_ffsg"
    )
}

pub(super) fn is_parity_or_clrsb(builtin: &str) -> bool {
    matches!(
        builtin,
        "__builtin_parity"
            | "__builtin_parityl"
            | "__builtin_parityll"
            | "__builtin_parityg"
            | "__builtin_clrsb"
            | "__builtin_clrsbl"
            | "__builtin_clrsbll"
            | "__builtin_clrsbg"
    )
}

pub(super) fn is_integer_abs(builtin: &str) -> bool {
    matches!(
        builtin,
        "abs" | "labs" | "llabs" | "__builtin_abs" | "__builtin_labs" | "__builtin_llabs"
    )
}

fn effect_free_value(value: &ir::Value) -> bool {
    match &value.node.value {
        ValueKind::Constant(_) | ValueKind::LayoutQuery { .. } | ValueKind::Null => true,
        ValueKind::Read {
            place,
            ordering: None,
        } => !place.access.volatile && effect_free_place(place),
        ValueKind::AddressOf(place)
        | ValueKind::ArrayDecay { place, .. }
        | ValueKind::FunctionDecay { place } => effect_free_place(place),
        ValueKind::Convert { operand, .. } => effect_free_value(operand),
        ValueKind::PointerOffset {
            pointer: left,
            amount: right,
            ..
        }
        | ValueKind::Arith { left, right, .. } => {
            effect_free_value(left) && effect_free_value(right)
        }
        _ => false,
    }
}

fn effect_free_place(place: &ir::Place) -> bool {
    match &place.kind {
        PlaceKind::Binding(_) => true,
        PlaceKind::Deref(pointer) => effect_free_value(pointer),
        PlaceKind::Field { base, .. } => effect_free_place(base),
        PlaceKind::Index { base, index } => effect_free_value(base) && effect_free_value(index),
        _ => false,
    }
}

pub(super) fn open_coded_builtin(builtin: &str) -> bool {
    bit_count_method(builtin).is_some()
        || bit_scan_builtin(builtin).is_some()
        || bitreverse_function(builtin).is_some()
        || is_find_first_set(builtin)
        || is_parity_or_clrsb(builtin)
        || stdc_rotate_method(builtin).is_some()
        || shift64_op(builtin).is_some()
        || shift128_op(builtin).is_some()
        || is_stdc_bit(builtin)
        || carry_chain_op(builtin).is_some()
        || matches!(
            builtin,
            "__builtin_elementwise_abs"
                | "__builtin_elementwise_add_sat"
                | "__builtin_elementwise_bitreverse"
                | "__builtin_elementwise_sub_sat"
                | "__builtin_arm_rev16si2"
                | "__builtin_aarch64_rev16"
                | "__builtin_aarch64_rev16l"
                | "__builtin_aarch64_rev16ll"
                | "__builtin_aarch64_rbitl"
                | "__pld"
                | "__pldir"
                | "__pldx"
                | "__builtin_setjmp"
                | "__builtin_longjmp"
                | "_ReadWriteBarrier"
                | "_ReadBarrier"
                | "_WriteBarrier"
                | "__readgsqword"
                | "__readfsdword"
                | "__debugbreak"
                | "__fastfail"
        )
}

fn peel_contractible_mul(value: &ir::Value) -> Option<(&ir::Value, &ir::Value, bool)> {
    match &value.node.value {
        ValueKind::Copy { operand, .. } => peel_contractible_mul(operand),
        ValueKind::Unary {
            op: ir::UnaryArithOp::Neg,
            operand,
            semantics: ir::ArithSema::Exact,
        } => peel_contractible_mul(operand).map(|(a, b, neg)| (a, b, !neg)),
        ValueKind::Unary {
            op: ir::UnaryArithOp::Neg,
            operand,
            semantics:
                ir::ArithSema::Floating {
                    floating:
                        ir::FloatingSemantics {
                            rounding: ir::Rounding::NearestEven,
                            ..
                        },
                    ..
                },
        } => peel_contractible_mul(operand).map(|(a, b, neg)| (a, b, !neg)),
        ValueKind::Arith {
            op: ir::ArithOp::Mul,
            left,
            right,
            semantics:
                ir::ArithSema::Floating {
                    floating:
                        ir::FloatingSemantics {
                            rounding: ir::Rounding::NearestEven,
                            ..
                        },
                    contract: ir::Contraction::On | ir::Contraction::Fast,
                },
        } => Some((left, right, false)),
        _ => None,
    }
}

fn is_trivially_pure(value: &ir::Value) -> bool {
    match &value.node.value {
        ValueKind::Constant(_) => true,
        ValueKind::Copy { operand, .. } => is_trivially_pure(operand),
        ValueKind::Unary {
            op: ir::UnaryArithOp::Neg,
            operand,
            ..
        } => is_trivially_pure(operand),
        ValueKind::Read {
            place,
            ordering: None,
        } => matches!(place.kind, PlaceKind::Binding(_)) && place.access.is_plain(),
        _ => false,
    }
}

fn carry_chain_op(builtin: &str) -> Option<BinOp> {
    match builtin {
        "__builtin_addcb" | "__builtin_addcs" | "__builtin_addc" | "__builtin_addcl"
        | "__builtin_addcll" => Some(BinOp::Add),
        "__builtin_subcb" | "__builtin_subcs" | "__builtin_subc" | "__builtin_subcl"
        | "__builtin_subcll" => Some(BinOp::Sub),
        _ => None,
    }
}

fn bit_scan_builtin(builtin: &str) -> Option<(&'static str, Option<i64>)> {
    match builtin {
        "_BitScanForward" | "_BitScanForward64" => Some(("trailing_zeros", None)),
        "_BitScanReverse" => Some(("leading_zeros", Some(31))),
        "_BitScanReverse64" => Some(("leading_zeros", Some(63))),
        _ => None,
    }
}

fn bitreverse_function(builtin: &str) -> Option<&'static str> {
    match builtin {
        "__builtin_bitreverse8" => Some("u8::reverse_bits"),
        "__builtin_bitreverse16" => Some("u16::reverse_bits"),
        "__builtin_bitreverse32" | "__builtin_arm_rbit" | "__builtin_aarch64_rbit" => {
            Some("u32::reverse_bits")
        }
        "__builtin_bitreverse64" | "__builtin_arm_rbit64" | "__builtin_aarch64_rbitll" => {
            Some("u64::reverse_bits")
        }
        _ => None,
    }
}

fn stdc_rotate_method(builtin: &str) -> Option<&'static str> {
    match builtin {
        "__builtin_stdc_rotate_left" => Some("rotate_left"),
        "__builtin_stdc_rotate_right" => Some("rotate_right"),
        _ => None,
    }
}

fn rotate_method(builtin: &str) -> Option<&'static str> {
    match builtin {
        "__builtin_rotateleft8"
        | "__builtin_rotateleft16"
        | "__builtin_rotateleft32"
        | "__builtin_rotateleft64"
        | "_rotl8"
        | "_rotl16"
        | "_rotl"
        | "_rotl64" => Some("rotate_left"),
        "__builtin_rotateright8"
        | "__builtin_rotateright16"
        | "__builtin_rotateright32"
        | "__builtin_rotateright64"
        | "_rotr8"
        | "_rotr16"
        | "_rotr"
        | "_rotr64" => Some("rotate_right"),
        _ => None,
    }
}

fn shift64_op(builtin: &str) -> Option<BinOp> {
    match builtin {
        "__ll_lshift" => Some(BinOp::Shl),
        "__ll_rshift" | "__ull_rshift" => Some(BinOp::Shr),
        _ => None,
    }
}

fn shift128_op(builtin: &str) -> Option<BinOp> {
    match builtin {
        "__shiftleft128" => Some(BinOp::Shl),
        "__shiftright128" => Some(BinOp::Shr),
        _ => None,
    }
}

pub(super) fn prim_width(prim: Prim) -> u32 {
    match prim.resolved() {
        Prim::I8 | Prim::U8 => 8,
        Prim::I16 | Prim::U16 => 16,
        Prim::I32 | Prim::U32 => 32,
        Prim::I64 | Prim::U64 => 64,
        _ => 128,
    }
}

pub(super) fn mark_unsafe(expr: &mut Expr) {
    match expr {
        Expr::Cast { expr, .. } => mark_unsafe(expr),
        Expr::Var { unsafe_, .. }
        | Expr::Call { unsafe_, .. }
        | Expr::MethodCall { unsafe_, .. }
        | Expr::MethodCallGeneric { unsafe_, .. } => *unsafe_ = rust::Unsafe(true),
        _ => {}
    }
}

pub(super) fn unsafe_op(mut expr: Expr) -> Expr {
    mark_unsafe(&mut expr);
    expr
}

pub(super) fn zeroed() -> Expr {
    unsafe_op(Expr::Call {
        func: Box::new(Expr::var("core::mem::zeroed".into())),
        args: Vec::new(),
        binding: CallBinding::Generated,
        unsafe_: rust::Unsafe(false),
    })
}

pub(super) fn is_local(expr: &Expr) -> bool {
    matches!(
        expr,
        Expr::Var {
            unsafe_: rust::Unsafe(false),
            ..
        }
    )
}

fn is_literal(expr: &Expr) -> bool {
    match expr {
        Expr::Value(_) => true,
        Expr::Cast { expr, .. } | Expr::Unary { expr, .. } => is_literal(expr),
        #[expect(
            slate::sensitive_wildcard,
            reason = "only a literal under casts and unary operators is a constant"
        )]
        _ => false,
    }
}

fn with_temps(stmts: Vec<Stmt>, tail: Expr) -> Expr {
    if stmts.is_empty() {
        return tail;
    }
    Expr::Block(Box::new(rust::Block {
        stmts,
        tail: Some(Box::new(tail)),
    }))
}

pub(super) fn noreturn_unreachable() -> Expr {
    unsafe_op(Expr::Call {
        func: Box::new(Expr::var("core::hint::unreachable_unchecked".into())),
        args: Vec::new(),
        binding: CallBinding::Generated,
        unsafe_: rust::Unsafe(true),
    })
}

impl FunctionLowerer<'_, '_> {
    fn string_literal_pointer(&self, bytes: &[u8], ty: rust::Type) -> Expr {
        let c_string = bytes
            .split_last()
            .filter(|(last, rest)| **last == 0 && !rest.contains(&0) && is_byte_ptr(&ty));
        let pointer = Expr::MethodCall {
            recv: Box::new(match c_string {
                Some((_, content)) => Expr::CStr(content.to_vec()),
                None => Expr::ByteStr(bytes.to_vec()),
            }),
            method: "as_ptr".into(),
            args: Vec::new(),
            unsafe_: rust::Unsafe(false),
        };
        if c_string.is_some() && is_c_char_const_ptr(&ty, self.tables.rust_layout.char_signed) {
            pointer
        } else {
            Expr::cast(pointer, ty)
        }
    }

    fn lower_function_address(&mut self, value: &ir::Value, id: BindingId) -> Result<Expr> {
        if self.tables.stdio.functions.contains_key(&id) {
            self.dependencies.stdio_layout_used = true;
        }
        if self.tables.intrinsics.contains_key(&id)
            || self.tables.sve_intrinsics.contains_key(&id)
            || self.tables.stdarch.contains_key(&id)
        {
            return Err(unsupported_value(value));
        }
        if let Some(nested) = self.tables.nested.get(&id)
            && !nested.captures.is_empty()
        {
            return Err(Construct::Function {
                name: nested.function.name.clone(),
                detail: "address of a nested function that captures enclosing locals".into(),
            }
            .into());
        }
        if self
            .tables
            .names
            .get(&id)
            .is_some_and(|name| name.weak_extern)
        {
            let name = &self.tables.names[&id];
            return Ok(unsafe_op(Expr::var(name.rust.as_str().into())));
        }
        self.dependencies.taken_functions.insert(id);
        if self.tables.names.contains_key(&id)
            && self.tables.function_type_passes_long_double(&value.ty)
        {
            return self.lower_long_double_function_address(value, id);
        }
        Ok(match self.tables.names.get(&id) {
            Some(name) if !name.is_extern => {
                if !self.tables.function_type_has_vector(&value.ty) {
                    self.dependencies.address_taken.insert(name.rust.clone());
                }
                let address = Expr::Call {
                    func: Box::new(Expr::var("Some".into())),
                    args: vec![Expr::var(name.rust.as_str().into())],
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                };
                match self.tables.function_abi_boundary(id, true)? {
                    Some(boundary) => {
                        let declared = self.lower_type(&value.ty)?;
                        Expr::Transmute {
                            from: boundary.retype(declared.clone()),
                            to: declared,
                            expr: Box::new(address),
                        }
                    }
                    None => address,
                }
            }
            Some(name) => {
                let address = rust::Type::Ptr {
                    mutable: false,
                    inner: Box::new(rust::Type::Unit),
                };
                Expr::Transmute {
                    from: address.clone(),
                    to: self.lower_type(&value.ty)?,
                    expr: Box::new(Expr::cast(Expr::var(name.rust.as_str().into()), address)),
                }
            }
            None => return Err(unsupported_value(value)),
        })
    }

    fn lower_bit_count(
        &mut self,
        value: &ir::Value,
        method: &str,
        arguments: &[ir::Value],
    ) -> Result<Expr> {
        let Some(operand) = arguments.first() else {
            return Err(unsupported_value(value));
        };
        if let Some(element) = self.tables.vector_element(&operand.ty) {
            return self.lower_vector_bit_count(value, element, method, arguments);
        }
        let Some(shape) = self.tables.bit_shape(&operand.ty) else {
            return Err(unsupported_value(value));
        };
        let result = self.lower_type(&value.ty)?;
        let count = |recv: Expr| Expr::cast(bit_count_expr(shape, recv, method), result.clone());
        let fallback = match arguments {
            [_] => return Ok(count(self.lower_value(operand)?)),
            [_, fallback] if method != "count_ones" => fallback,
            _ => return Err(unsupported_value(value)),
        };
        let mut stmts = Vec::new();
        let mut bits = self.lower_value(operand)?;
        let mut otherwise = self.lower_value(fallback)?;
        if is_local(&otherwise) || is_literal(&otherwise) {
            bits = self.bind_unless_local(&mut stmts, bits);
        } else {
            bits = self.bind_temp(&mut stmts, bits);
            otherwise = self.bind_temp(&mut stmts, otherwise);
        }
        let tail = Expr::If {
            cond: Box::new(Expr::Binary {
                op: BinOp::Eq,
                lhs: Box::new(bits.clone()),
                rhs: Box::new(self.lower_number(&Number::Integer(0u32.into()), &operand.ty)?),
            }),
            then_expr: Box::new(otherwise),
            else_expr: Box::new(count(bits)),
        };
        Ok(with_temps(stmts, tail))
    }

    fn lower_vector_bit_count(
        &mut self,
        value: &ir::Value,
        element: ir::NumericType,
        method: &str,
        arguments: &[ir::Value],
    ) -> Result<Expr> {
        let ir::NumericType::Integer {
            signed,
            bit_precise: false,
            width,
        } = element
        else {
            return Err(unsupported_value(value));
        };
        if value.ty != arguments[0].ty || vectors::is_slate_vector(&self.lower_type(&value.ty)?) {
            return Err(unsupported_value(value));
        }
        let unsigned_lane =
            self.lower_type(&ir::Type::Numeric(ir::NumericType::integer(width, false)))?;
        let signed_lane = self.lower_type(&ir::Type::Numeric(element))?;
        let simd_cast = |trait_name: &str, lane: rust::Type, lanes: Expr| Expr::Call {
            func: Box::new(Expr::GenericPath {
                path: rust::Path::new(
                    ["core", "simd", "num", trait_name, "cast"].map(rust::Ident::from),
                ),
                type_args: vec![lane],
            }),
            args: vec![lanes],
            binding: CallBinding::Generated,
            unsafe_: rust::Unsafe(false),
        };
        let count = |lanes: Expr| {
            let lanes = if signed {
                simd_cast("SimdInt", unsigned_lane.clone(), lanes)
            } else {
                lanes
            };
            let counted = Expr::Call {
                func: Box::new(Expr::var(
                    format!("core::simd::num::SimdUint::{method}").into(),
                )),
                args: vec![lanes],
                binding: CallBinding::Generated,
                unsafe_: rust::Unsafe(false),
            };
            if signed {
                simd_cast("SimdUint", signed_lane.clone(), counted)
            } else {
                counted
            }
        };
        let fallback = match arguments {
            [operand] => return Ok(count(self.lower_value(operand)?)),
            [_, fallback] if method != "count_ones" && fallback.ty == value.ty => fallback,
            _ => return Err(unsupported_value(value)),
        };
        let mut stmts = Vec::new();
        let lanes = self.lower_value(&arguments[0])?;
        let lanes = self.bind_unless_local(&mut stmts, lanes);
        let otherwise = self.lower_value(fallback)?;
        let otherwise = self.bind_unless_local(&mut stmts, otherwise);
        let zero_lanes = Expr::Call {
            func: Box::new(Expr::var("core::simd::cmp::SimdPartialEq::simd_eq".into())),
            args: vec![
                lanes.clone(),
                Expr::Call {
                    func: Box::new(Expr::var("core::simd::Simd::splat".into())),
                    args: vec![self.lower_number(
                        &Number::Integer(0u32.into()),
                        &ir::Type::Numeric(element),
                    )?],
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                },
            ],
            binding: CallBinding::Generated,
            unsafe_: rust::Unsafe(false),
        };
        let tail = Expr::Call {
            func: Box::new(Expr::var("core::simd::Select::select".into())),
            args: vec![zero_lanes, otherwise, count(lanes)],
            binding: CallBinding::Generated,
            unsafe_: rust::Unsafe(false),
        };
        Ok(with_temps(stmts, tail))
    }

    fn bind_temp(&mut self, stmts: &mut Vec<Stmt>, init: Expr) -> Expr {
        let name = self.next_temp();
        stmts.push(Stmt::local(
            rust::LocalOrigin::Synthetic,
            name.clone(),
            false,
            None,
            Some(init),
        ));
        Expr::var(name.into())
    }

    fn then_evaluate(&mut self, result: Expr, discarded: &[ir::Value]) -> Result<Expr> {
        if discarded.iter().all(effect_free_value) {
            return Ok(result);
        }
        let mut stmts = Vec::new();
        let result = self.bind_temp(&mut stmts, result);
        for argument in discarded.iter().filter(|a| !effect_free_value(a)) {
            stmts.push(Stmt::local(
                rust::LocalOrigin::Synthetic,
                "_",
                false,
                None,
                Some(self.lower_value(argument)?),
            ));
        }
        Ok(with_temps(stmts, result))
    }

    fn bind_unless_local(&mut self, stmts: &mut Vec<Stmt>, init: Expr) -> Expr {
        if is_local(&init) {
            init
        } else {
            self.bind_temp(stmts, init)
        }
    }

    fn lower_bit_scan(
        &mut self,
        value: &ir::Value,
        arguments: &[ir::Value],
        method: &str,
        max_index: Option<i64>,
    ) -> Result<Expr> {
        let [output, mask] = arguments else {
            return Err(unsupported_value(value));
        };
        let [pointer, bits] = [self.next_temp(), self.next_temp()];
        let var = |name: &String| Expr::var(name.as_str().into());
        let bind = |name: &String, ty, init| {
            Stmt::local(
                rust::LocalOrigin::Synthetic,
                name.clone(),
                false,
                ty,
                Some(init),
            )
        };
        let status = |n| Expr::Value(rust::RustValue::TypedUInt(n, Prim::U8));
        let count = Expr::MethodCall {
            recv: Box::new(var(&bits)),
            method: method.into(),
            args: Vec::new(),
            unsafe_: rust::Unsafe(false),
        };
        let index = match max_index {
            Some(max_index) => Expr::Binary {
                op: BinOp::Sub,
                lhs: Box::new(Expr::Value(max_index.into())),
                rhs: Box::new(count),
            },
            None => count,
        };
        let store = Stmt::Expr(Expr::MethodCall {
            recv: Box::new(var(&pointer)),
            method: "write".into(),
            args: vec![index],
            unsafe_: rust::Unsafe(true),
        });
        Ok(Expr::Block(Box::new(rust::Block {
            stmts: vec![
                bind(
                    &pointer,
                    Some(self.lower_type(&output.ty)?),
                    self.lower_value(output)?,
                ),
                bind(&bits, None, self.lower_value(mask)?),
            ],
            tail: Some(Box::new(Expr::If {
                cond: Box::new(Expr::Binary {
                    op: BinOp::Eq,
                    lhs: Box::new(var(&bits)),
                    rhs: Box::new(Expr::Value(0i64.into())),
                }),
                then_expr: Box::new(status(0)),
                else_expr: Box::new(Expr::Block(Box::new(rust::Block {
                    stmts: vec![store],
                    tail: Some(Box::new(status(1))),
                }))),
            })),
        })))
    }

    fn lower_carry_chain(
        &mut self,
        value: &ir::Value,
        arguments: &[ir::Value],
        op: BinOp,
    ) -> Result<Expr> {
        let [lhs, rhs, carry_in, carry_out] = arguments else {
            return Err(unsupported_value(value));
        };
        let ty = self.lower_value_type(value)?;
        let mut stmts = Vec::new();
        let lhs = self.lower_value(lhs)?;
        let lhs = self.bind_unless_local(&mut stmts, lhs);
        let rhs = self.lower_value(rhs)?;
        let rhs = self.bind_unless_local(&mut stmts, rhs);
        let carry_in = self.lower_value(carry_in)?;
        let carry_in = self.bind_unless_local(&mut stmts, carry_in);
        let pointer = self.lower_value(carry_out)?;
        let pointer = self.bind_unless_local(&mut stmts, pointer);
        let method = match op {
            BinOp::Add => "wrapping_add",
            _ => "wrapping_sub",
        };
        let step = |recv: &Expr, arg: &Expr| Expr::MethodCall {
            recv: Box::new(recv.clone()),
            method: method.into(),
            args: vec![arg.clone()],
            unsafe_: rust::Unsafe(false),
        };
        let less = |lhs: &Expr, rhs: &Expr| Expr::Binary {
            op: BinOp::Lt,
            lhs: Box::new(lhs.clone()),
            rhs: Box::new(rhs.clone()),
        };
        let partial = step(&lhs, &rhs);
        let partial = self.bind_temp(&mut stmts, partial);
        let result = step(&partial, &carry_in);
        let result = self.bind_temp(&mut stmts, result);
        let (first, second) = match op {
            BinOp::Add => (less(&partial, &lhs), less(&result, &partial)),
            _ => (less(&lhs, &rhs), less(&partial, &carry_in)),
        };
        stmts.push(Stmt::Expr(Expr::MethodCall {
            recv: Box::new(pointer),
            method: "write".into(),
            args: vec![Expr::cast(
                Expr::Binary {
                    op: BinOp::BitOr,
                    lhs: Box::new(first),
                    rhs: Box::new(second),
                },
                ty,
            )],
            unsafe_: rust::Unsafe(true),
        }));
        Ok(with_temps(stmts, result))
    }

    fn lower_parity_or_clrsb(
        &mut self,
        value: &ir::Value,
        builtin: &str,
        arguments: &[ir::Value],
    ) -> Result<Expr> {
        let [operand] = arguments else {
            return Err(unsupported_value(value));
        };
        let Some(shape) = self.tables.bit_shape(&operand.ty) else {
            return Err(unsupported_value(value));
        };
        let mut stmts = Vec::new();
        let init = self.lower_value(operand)?;
        let bits = self.bind_unless_local(&mut stmts, init);
        let var = || bits.clone();
        let result = self.lower_type(&value.ty)?;
        let one = || {
            Expr::cast(
                Expr::Value(rust::RustValue::U128(1)),
                rust::Type::Prim(Prim::U32),
            )
        };
        let tail = if builtin.starts_with("__builtin_parity") {
            Expr::Binary {
                op: BinOp::BitAnd,
                lhs: Box::new(bit_count_expr(shape, var(), "count_ones")),
                rhs: Box::new(one()),
            }
        } else if self.tables.wide_int(&operand.ty).is_some() {
            Expr::MethodCall {
                recv: Box::new(var()),
                method: "redundant_sign_bits".into(),
                args: Vec::new(),
                unsafe_: rust::Unsafe(false),
            }
        } else {
            Expr::Binary {
                op: BinOp::Sub,
                lhs: Box::new(Expr::If {
                    cond: Box::new(Expr::Binary {
                        op: BinOp::Lt,
                        lhs: Box::new(var()),
                        rhs: Box::new(
                            self.lower_number(&Number::Integer(0u32.into()), &operand.ty)?,
                        ),
                    }),
                    then_expr: Box::new(bit_count_expr(
                        shape,
                        Expr::Unary {
                            op: rust::UnaryOp::Not,
                            expr: Box::new(var()),
                        },
                        "leading_zeros",
                    )),
                    else_expr: Box::new(bit_count_expr(shape, var(), "leading_zeros")),
                }),
                rhs: Box::new(one()),
            }
        };
        Ok(with_temps(stmts, Expr::cast(tail, result)))
    }

    fn lower_find_first_set(&mut self, value: &ir::Value, arguments: &[ir::Value]) -> Result<Expr> {
        let [operand] = arguments else {
            return Err(unsupported_value(value));
        };
        let Some(shape) = self.tables.bit_shape(&operand.ty) else {
            return Err(unsupported_value(value));
        };
        let mut stmts = Vec::new();
        let init = self.lower_value(operand)?;
        let bits = self.bind_unless_local(&mut stmts, init);
        let result = self.lower_type(&value.ty)?;
        let tail = Expr::If {
            cond: Box::new(Expr::Binary {
                op: BinOp::Eq,
                lhs: Box::new(bits.clone()),
                rhs: Box::new(self.lower_number(&Number::Integer(0u32.into()), &operand.ty)?),
            }),
            then_expr: Box::new(self.lower_number(&Number::Integer(0u32.into()), &value.ty)?),
            else_expr: Box::new(Expr::Binary {
                op: BinOp::Add,
                lhs: Box::new(Expr::cast(
                    bit_count_expr(shape, bits, "trailing_zeros"),
                    result,
                )),
                rhs: Box::new(self.lower_number(&Number::Integer(1u32.into()), &value.ty)?),
            }),
        };
        Ok(with_temps(stmts, tail))
    }

    fn lower_shift128(
        &mut self,
        value: &ir::Value,
        op: BinOp,
        arguments: &[ir::Value],
    ) -> Result<Expr> {
        let [low, high, count] = arguments else {
            return Err(unsupported_value(value));
        };
        let binary = |op, lhs, rhs| Expr::Binary {
            op,
            lhs: Box::new(lhs),
            rhs: Box::new(rhs),
        };
        let as_u128 = |expr| cast_integer(expr, rust::Type::Prim(Prim::U128));
        let low = as_u128(self.lower_value(low)?);
        let high = as_u128(self.lower_value(high)?);
        let half_width = Expr::Value(64i64.into());
        let bits = binary(
            BinOp::BitOr,
            low,
            binary(BinOp::Shl, high, half_width.clone()),
        );
        let shift = binary(
            BinOp::BitAnd,
            self.lower_value(count)?,
            Expr::Value(63i64.into()),
        );
        let shifted = binary(op, bits, shift);
        let half = if matches!(op, BinOp::Shl) {
            binary(BinOp::Shr, shifted, half_width)
        } else {
            shifted
        };
        Ok(Expr::cast(half, rust::Type::Prim(Prim::U64)))
    }

    pub(super) fn lower_evaluation_statements(
        &mut self,
        evaluation: &ir::Evaluation,
    ) -> Result<Vec<Stmt>> {
        let mut statements = self.lower_evaluation_list(evaluation)?;
        if !matches!(evaluation.value.node.value, ValueKind::Void) {
            statements.push(Stmt::Expr(self.lower_value(&evaluation.value)?));
        }
        Ok(statements)
    }

    pub(super) fn lower_exit_condition(
        &mut self,
        evaluation: &ir::Evaluation,
    ) -> Result<(Vec<Stmt>, Expr)> {
        let statements = self.lower_evaluation_list(evaluation)?;
        let negated = matches!(evaluation.value.ty, ir::Type::Bool)
            .then(|| {
                slate_analysis::transform::negation(&evaluation.value, self.tables.macro_values)
            })
            .flatten();
        let condition = match negated {
            Some(negated) => self.lower_condition(&negated)?,
            None => Expr::Unary {
                op: rust::UnaryOp::Not,
                expr: Box::new(self.lower_condition(&evaluation.value)?),
            },
        };
        Ok((statements, condition))
    }

    pub(super) fn lower_condition(&mut self, value: &ir::Value) -> Result<Expr> {
        let condition = self.lower_value(value)?;
        if matches!(value.ty, ir::Type::Bool) {
            Ok(condition)
        } else if self.tables.is_long_double(&value.ty) {
            Ok(Expr::Binary {
                op: BinOp::Ne,
                lhs: Box::new(condition),
                rhs: Box::new(long_double_literal(0)),
            })
        } else {
            Ok(Expr::Binary {
                op: BinOp::Ne,
                lhs: Box::new(condition),
                rhs: Box::new(self.lower_number(&Number::Integer(0u32.into()), &value.ty)?),
            })
        }
    }

    pub(super) fn lower_value(&mut self, value: &ir::Value) -> Result<Expr> {
        let arch = self
            .arch_value(value)
            .filter(|_| !self.take_arch_request(value.node.id));
        let mut expr = stacker::maybe_grow(512 << 10, 16 << 20, || self.lower_value_node(value))
            .map_err(|error| error.at(Site::of(&value.node)))?;
        if let Some(arch) = arch {
            expr = self.convert_arch(expr, &value.ty, Some(arch), None)?;
        }
        if let Expr::Cast { ty, spelling, .. } = &mut expr {
            *spelling = types::type_spelling(
                &self.tables.c_types.types,
                self.tables.c_types.value(value),
                ty,
            );
            if spelling.0.is_some()
                && let Ok(named) = self.lower_value_type(value)
                && named.same_resolved(ty)
            {
                *spelling = types::type_spelling(
                    &self.tables.c_types.types,
                    self.tables.c_types.value(value),
                    &named,
                );
                *ty = named;
            }
        }
        if self.discarded_call == Some(value.node.id)
            || !matches!(
                value.node.value,
                ValueKind::Call { callee: ir::Callee::Direct(id), .. }
                    if self.tables.needs_noreturn_unreachable(id)
            )
            || structure::is_exit_path(&expr)
        {
            return Ok(expr);
        }
        let result = self.next_temp();
        Ok(Expr::Block(Box::new(rust::Block {
            tail: Some(Box::new(Expr::var(result.as_str().into()))),
            stmts: vec![
                Stmt::local(
                    rust::LocalOrigin::Synthetic,
                    result,
                    false,
                    None,
                    Some(expr),
                ),
                Stmt::Expr(noreturn_unreachable()),
            ],
        })))
    }

    fn lower_byte_swap(&mut self, value: &ir::Value, operand: &ir::Value) -> Result<Expr> {
        let ty = self.lower_type(&value.ty)?;
        let scalar = match self.tables.resolve_type(&value.ty) {
            ir::Type::Complex(component) => self.lower_type(&ir::Type::Numeric(*component))?,
            _ => ty,
        };
        let rust::Type::Prim(prim) = scalar else {
            return Err(unsupported_value(value));
        };
        let prim = prim.resolved();
        if self.tables.wide_int(&value.ty).is_some()
            || is_small_bit_precise(self.tables.resolve_type(&value.ty))
        {
            return Err(unsupported_value(value));
        }
        let operand = self.lower_value(operand)?;
        if !matches!(self.tables.resolve_type(&value.ty), ir::Type::Complex(_)) {
            return Ok(byte_swapped(operand, prim));
        }
        let whole = self.next_temp();
        let part = |name: &str| {
            let part = Expr::Field {
                base: Box::new(Expr::var(whole.as_str().into())),
                field: name.into(),
                union: rust::UnsafeCmp(false),
            };
            byte_swapped(part, prim)
        };
        let swapped = super::complex::complex_literal(part("re"), part("im"));
        Ok(Expr::Block(Box::new(rust::Block {
            stmts: vec![Stmt::local(
                rust::LocalOrigin::Synthetic,
                whole.clone(),
                false,
                None,
                Some(operand),
            )],
            tail: Some(Box::new(swapped)),
        })))
    }

    pub(super) fn lower_value_node(&mut self, value: &ir::Value) -> Result<Expr> {
        if let Some(lowered) = self.lower_bf16_value(value)? {
            return Ok(lowered);
        }
        if self
            .tables
            .macro_written_casts
            .get(&value.node.id)
            .is_some_and(|cast| cast.operand == value.node.id)
            && let Some(cast) = self.lower_written_cast(value)
        {
            return cast;
        }
        if let Some(wrapped) = self.lower_macro_wrap(value) {
            return wrapped;
        }
        if let Some(cast) = self.lower_written_cast(value) {
            return cast;
        }
        if let Some(promoted) = self.lower_promoted_hole(value) {
            return promoted;
        }
        if let Some(captured) = self.capture_asm_read(value)? {
            return Ok(captured);
        }
        if let Some(stream) = self.lower_stdio_stream(value) {
            return Ok(stream);
        }
        if let ValueKind::Unary {
            op: ir::UnaryArithOp::ByteSwap,
            operand,
            ..
        } = &value.node.value
        {
            return self.lower_byte_swap(value, operand);
        }
        if let Some(lowered) = self.lower_complex_value(value)? {
            return Ok(lowered);
        }
        if let Some(load) = self.lower_heap_load(value) {
            return Ok(load);
        }
        if let Some(read) = self.borrowed_read(value)? {
            return Ok(read);
        }
        if let Some(call) = self.lower_lifted_call_raw(value)? {
            return Ok(call);
        }
        Ok(match &value.node.value {
            ValueKind::Constant(_) if let Some(named) = self.named_enumerator(value)? => named,
            ValueKind::Constant(number) => {
                let mut literal = self.lower_number(number, &value.ty)?;
                if let Expr::Cast { ty, .. } = &mut literal {
                    *ty = self.lower_value_type(value)?;
                }
                self.spell_literal(value, literal)
            }
            ValueKind::LayoutQuery { query, amount } => {
                self.lower_layout_query(value, query, *amount)?
            }
            ValueKind::CodeUnits(units) => {
                let ir::Type::Array { element, .. } = &value.ty else {
                    return Err(unsupported_value(value));
                };
                if let ir::Type::Numeric(ir::NumericType::Integer {
                    width: 8,
                    bit_precise: false,
                    ..
                }) = **element
                    && let Ok(bytes) = units.iter().map(|unit| u8::try_from(*unit)).collect()
                {
                    if let rust::Type::Array { elem, .. } = self.lower_value_type(value)?
                        && *elem == rust::Type::Prim(Prim::U8)
                    {
                        return Ok(Expr::Unary {
                            op: rust::UnaryOp::Deref(rust::Pointee::Ref),
                            expr: Box::new(Expr::ByteStr(bytes)),
                        });
                    }
                    return Ok(libc_calls::support_call(
                        "__slate_chars",
                        vec![Expr::ByteStr(bytes)],
                        false,
                    ));
                }
                let signed_width = match **element {
                    ir::Type::Numeric(ir::NumericType::Integer {
                        width,
                        signed: true,
                        ..
                    }) => Some(128 - width),
                    _ => None,
                };
                let element = self.lower_type(element)?;
                Expr::ArrayLit(
                    units
                        .iter()
                        .map(|unit| {
                            Expr::cast(
                                Expr::Value(match signed_width {
                                    Some(shift) => {
                                        rust::RustValue::I128((i128::from(*unit) << shift) >> shift)
                                    }
                                    None => rust::RustValue::U128(u128::from(*unit)),
                                }),
                                element.clone(),
                            )
                        })
                        .collect(),
                )
            }
            ValueKind::VaArg {
                list, convention, ..
            } if *convention == ir::VaConvention::Win64
                || (self.tables.target.family == TargetFamily::X86_64
                    && matches!(self.tables.resolve_type(&list.ty), ir::Type::Pointer { .. })) =>
            {
                if self.tables.target.family != TargetFamily::X86_64
                    || self.tables.is_long_double(&value.ty)
                {
                    return Err(unsupported_value(value));
                }
                self.dependencies.win64_va = true;
                unsafe_op(Expr::Call {
                    func: Box::new(Expr::GenericPath {
                        path: rust::Path::new(["__slate_win64_va", "arg"].map(rust::Ident::from)),
                        type_args: vec![
                            rust::Type::Custom("_".into()),
                            self.lower_type(&value.ty)?,
                        ],
                    }),
                    args: vec![Expr::AddrOf {
                        mutable: true,
                        expr: Box::new(self.lower_place(list)?),
                    }],
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                })
            }
            ValueKind::VaArg { list, passing, .. }
                if self.tables.target.family == TargetFamily::AArch64
                    && matches!(self.tables.resolve_type(&list.ty), ir::Type::Pointer { .. }) =>
            {
                self.dependencies.darwin_arm64_va = true;
                let function = if *passing == ir::VaPassing::Indirect {
                    "indirect"
                } else {
                    "arg"
                };
                unsafe_op(Expr::Call {
                    func: Box::new(Expr::GenericPath {
                        path: rust::Path::new(
                            ["__slate_darwin_arm64_va", function].map(rust::Ident::from),
                        ),
                        type_args: vec![
                            rust::Type::Custom("_".into()),
                            self.lower_type(&value.ty)?,
                        ],
                    }),
                    args: vec![Expr::AddrOf {
                        mutable: true,
                        expr: Box::new(self.lower_place(list)?),
                    }],
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                })
            }
            ValueKind::VaArg { list, passing, .. } if *passing != ir::VaPassing::Scalar => {
                let usize_arg = |n: u8| Expr::Value(rust::RustValue::Usize(usize::from(n)));
                let (module, function, extra) = match (self.tables.target.family, passing) {
                    (TargetFamily::X86_64, ir::VaPassing::Registers(_) | ir::VaPassing::Memory) => {
                        self.dependencies.sysv_va = true;
                        let classes =
                            match passing {
                                ir::VaPassing::Registers(classes) => classes
                                    .iter()
                                    .enumerate()
                                    .fold(0u128, |code, (index, class)| {
                                        let bits = match class {
                                            ir::VaClass::Integer => 1,
                                            ir::VaClass::Sse => 2,
                                            ir::VaClass::SseWide => 3,
                                        };
                                        code | (bits << (2 * index))
                                    }),
                                _ => 0,
                            };
                        (
                            "__slate_sysv_va",
                            "arg",
                            vec![Expr::Value(rust::RustValue::TypedUInt(classes, Prim::U32))],
                        )
                    }
                    (TargetFamily::X86, ir::VaPassing::Memory) => {
                        self.dependencies.i386_va = true;
                        ("__slate_i386_va", "record", Vec::new())
                    }
                    (TargetFamily::Arm32, ir::VaPassing::Memory) => {
                        self.dependencies.arm_va = true;
                        ("__slate_arm_va", "arg", Vec::new())
                    }
                    (TargetFamily::AArch64, ir::VaPassing::Registers(_)) => {
                        self.dependencies.aapcs_va = true;
                        (
                            "__slate_aapcs_va",
                            "gp",
                            vec![Expr::Value(rust::RustValue::Bool(
                                self.aapcs_va_align16(&value.ty),
                            ))],
                        )
                    }
                    (TargetFamily::AArch64, ir::VaPassing::Homogeneous { count, width }) => {
                        self.dependencies.aapcs_va = true;
                        (
                            "__slate_aapcs_va",
                            "hfa",
                            vec![
                                usize_arg(*count),
                                usize_arg(*width),
                                Expr::Value(rust::RustValue::Bool(*width == 16)),
                            ],
                        )
                    }
                    (TargetFamily::AArch64, ir::VaPassing::Indirect) => {
                        self.dependencies.aapcs_va = true;
                        ("__slate_aapcs_va", "indirect", Vec::new())
                    }
                    _ => return Err(unsupported_value(value)),
                };
                let mut args = vec![Expr::AddrOf {
                    mutable: true,
                    expr: Box::new(self.lower_place(list)?),
                }];
                args.extend(extra);
                unsafe_op(Expr::Call {
                    func: Box::new(Expr::GenericPath {
                        path: rust::Path::new([module, function].map(rust::Ident::from)),
                        type_args: vec![
                            rust::Type::Custom("_".into()),
                            self.lower_type(&value.ty)?,
                        ],
                    }),
                    args,
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                })
            }
            ValueKind::VaArg { list, .. }
                if let Some((fits_registers, read_ty)) = self.tables.wide_va_arg(&value.ty) =>
            {
                let (module, function, extra) = match self.tables.target.family {
                    TargetFamily::X86_64 => {
                        self.dependencies.sysv_va = true;
                        let classes = if fits_registers { 0b0101 } else { 0 };
                        (
                            "__slate_sysv_va",
                            "arg",
                            vec![Expr::Value(rust::RustValue::TypedUInt(classes, Prim::U32))],
                        )
                    }
                    TargetFamily::X86 => {
                        self.dependencies.i386_va = true;
                        ("__slate_i386_va", "arg", Vec::new())
                    }
                    TargetFamily::AArch64 => {
                        self.dependencies.aapcs_va = true;
                        (
                            "__slate_aapcs_va",
                            "gp",
                            vec![Expr::Value(rust::RustValue::Bool(true))],
                        )
                    }
                    _ => return Err(unsupported_value(value)),
                };
                let mut args = vec![Expr::AddrOf {
                    mutable: true,
                    expr: Box::new(self.lower_place(list)?),
                }];
                args.extend(extra);
                unsafe_op(Expr::Call {
                    func: Box::new(Expr::GenericPath {
                        path: rust::Path::new([module, function].map(rust::Ident::from)),
                        type_args: vec![rust::Type::Custom("_".into()), read_ty],
                    }),
                    args,
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                })
            }
            ValueKind::VaArg { list, .. }
                if self.tables.target.family == TargetFamily::X86
                    && self.tables.is_long_double(&value.ty) =>
            {
                self.dependencies.long_double = true;
                self.dependencies.i386_va = true;
                unsafe_op(Expr::Call {
                    func: Box::new(Expr::GenericPath {
                        path: rust::Path::new(["__slate_i386_va", "arg"].map(rust::Ident::from)),
                        type_args: vec![
                            rust::Type::Custom("_".into()),
                            self.lower_type(&value.ty)?,
                        ],
                    }),
                    args: vec![Expr::AddrOf {
                        mutable: true,
                        expr: Box::new(self.lower_place(list)?),
                    }],
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                })
            }
            ValueKind::VaArg { list, .. }
                if self.tables.target.family == TargetFamily::Arm32
                    && matches!(
                        self.tables.resolve_type(&value.ty),
                        ir::Type::Numeric(ir::NumericType::Float(ir::FloatType::F16))
                    ) =>
            {
                self.dependencies.arm_va = true;
                unsafe_op(Expr::Call {
                    func: Box::new(Expr::GenericPath {
                        path: rust::Path::new(["__slate_arm_va", "arg"].map(rust::Ident::from)),
                        type_args: vec![
                            rust::Type::Custom("_".into()),
                            self.lower_type(&value.ty)?,
                        ],
                    }),
                    args: vec![Expr::AddrOf {
                        mutable: true,
                        expr: Box::new(self.lower_place(list)?),
                    }],
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                })
            }
            ValueKind::VaArg { list, .. } if self.tables.is_long_double(&value.ty) => {
                self.dependencies.long_double = true;
                unsafe_op(Expr::Call {
                    func: Box::new(Expr::var("__slate_f80_va_arg".into())),
                    args: vec![Expr::AddrOf {
                        mutable: true,
                        expr: Box::new(self.lower_place(list)?),
                    }],
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                })
            }
            ValueKind::VaArg { list, .. }
                if self.tables.target.family == TargetFamily::AArch64
                    && matches!(
                        self.tables.resolve_type(&value.ty),
                        ir::Type::Numeric(ir::NumericType::Float(ir::FloatType::F128))
                    ) =>
            {
                self.dependencies.aapcs_va = true;
                unsafe_op(Expr::Call {
                    func: Box::new(Expr::GenericPath {
                        path: rust::Path::new(["__slate_aapcs_va", "hfa"].map(rust::Ident::from)),
                        type_args: vec![
                            rust::Type::Custom("_".into()),
                            self.lower_type(&value.ty)?,
                        ],
                    }),
                    args: vec![
                        Expr::AddrOf {
                            mutable: true,
                            expr: Box::new(self.lower_place(list)?),
                        },
                        Expr::Value(rust::RustValue::Usize(1)),
                        Expr::Value(rust::RustValue::Usize(16)),
                        Expr::Value(rust::RustValue::Bool(true)),
                    ],
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                })
            }
            ValueKind::VaArg { list, .. } => {
                if let ir::Type::Defined(id) = *self.tables.resolve_type(&value.ty)
                    && matches!(
                        self.tables
                            .types
                            .get(&id)
                            .map(|definition| &definition.kind),
                        Some(ir::TypeDefinitionKind::Record { .. })
                    )
                {
                    return Err(unsupported_value(value));
                }
                let ty = self.lower_type(&value.ty)?;
                let read_ty = match ty {
                    rust::Type::FnPtr { .. } => byte_pointer_type(),
                    rust::Type::Prim(Prim::F32) => rust::Type::Prim(Prim::F64),
                    rust::Type::Prim(Prim::F16)
                        if matches!(
                            self.tables.target.family,
                            TargetFamily::X86_64 | TargetFamily::AArch64
                        ) =>
                    {
                        rust::Type::Prim(Prim::F64)
                    }
                    rust::Type::Prim(Prim::F16 | Prim::F128)
                        if self.tables.target.family == TargetFamily::X86 =>
                    {
                        ty.clone()
                    }
                    rust::Type::Prim(Prim::F16 | Prim::F128) => {
                        return Err(unsupported_value(value));
                    }
                    rust::Type::Prim(Prim::I8 | Prim::I16) => rust::Type::Prim(Prim::I32),
                    rust::Type::Prim(Prim::U8 | Prim::U16) => rust::Type::Prim(Prim::U32),
                    _ => ty.clone(),
                };
                let read = if matches!(self.tables.resolve_type(&list.ty), ir::Type::Pointer { .. })
                {
                    if self.tables.target.family != TargetFamily::X86 {
                        return Err(unsupported_value(value));
                    }
                    self.dependencies.i386_va = true;
                    Expr::Call {
                        func: Box::new(Expr::GenericPath {
                            path: rust::Path::new(
                                ["__slate_i386_va", "arg"].map(rust::Ident::from),
                            ),
                            type_args: vec![rust::Type::Custom("_".into()), read_ty.clone()],
                        }),
                        args: vec![Expr::AddrOf {
                            mutable: true,
                            expr: Box::new(self.lower_place(list)?),
                        }],
                        binding: CallBinding::Generated,
                        unsafe_: rust::Unsafe(true),
                    }
                } else {
                    let recv = if self.place_is_unsafe(list) {
                        through_raw_pointer(self.lower_place(list)?)
                    } else {
                        self.lower_place(list)?
                    };
                    Expr::MethodCallGeneric {
                        recv: Box::new(recv),
                        method: "next_arg".into(),
                        type_args: vec![read_ty.clone()],
                        args: Vec::new(),
                        unsafe_: rust::Unsafe(true),
                    }
                };
                if read_ty == ty {
                    read
                } else if ty == rust::Type::Prim(Prim::F16) {
                    Expr::Call {
                        func: Box::new(Expr::var("f16::from_bits".into())),
                        args: vec![Expr::cast(
                            Expr::MethodCall {
                                recv: Box::new(read),
                                method: "to_bits".into(),
                                args: Vec::new(),
                                unsafe_: rust::Unsafe(false),
                            },
                            rust::Type::Prim(Prim::U16),
                        )],
                        binding: CallBinding::Generated,
                        unsafe_: rust::Unsafe(false),
                    }
                } else if matches!(ty, rust::Type::Prim(_)) {
                    self.narrow_integer(read, &value.ty)?
                } else {
                    convert_function_pointer(read_ty, ty, Box::new(read))
                }
            }
            ValueKind::Fence { ordering, scope } => self
                .lower_fence(*scope, ordering)?
                .ok_or_else(|| unsupported_value(value))?,
            ValueKind::OldValue => self
                .old_value
                .clone()
                .ok_or_else(|| unsupported_value(value))?,
            ValueKind::Update {
                ordering: Some(_), ..
            }
            | ValueKind::CompareExchange { .. } => self
                .lower_atomic_rmw(value)?
                .ok_or_else(|| unsupported_value(value))?,
            ValueKind::Read {
                place:
                    ir::Place {
                        kind: PlaceKind::Deref(_) | PlaceKind::Index { .. },
                        ..
                    },
                ordering: None,
            } if self.in_static_initializer
                && let Some(element) = self.tables.fold_integer(value) =>
            {
                self.lower_number(&ir::Number::SignedInteger(element.into()), &value.ty)?
            }
            ValueKind::Read {
                place:
                    ir::Place {
                        kind: PlaceKind::Binding(id),
                        ..
                    },
                ordering: None,
            } if let Some(initializer) = self.tables.constant_globals.get(id)
                && self.in_static_initializer =>
            {
                self.dependencies.long_const_eval = true;
                self.lower_value(initializer)?
            }
            ValueKind::Read {
                place:
                    ir::Place {
                        kind:
                            PlaceKind::CompoundLiteral {
                                storage:
                                    ir::StorageDuration::Static | ir::StorageDuration::Automatic,
                                initializer,
                                ..
                            },
                        ..
                    },
                ordering: None,
            } if self.in_static_initializer => self.lower_value(initializer)?,
            ValueKind::Compare { .. }
                if self.in_static_initializer
                    && let Some(result) = self.tables.fold_pointer_compare(value) =>
            {
                Expr::Value(rust::RustValue::Bool(result))
            }
            ValueKind::Read {
                place,
                ordering: Some(ordering),
            } => self.lower_atomic_access(place, ordering, None)?,
            ValueKind::Read {
                place:
                    ir::Place {
                        kind: PlaceKind::Binding(id),
                        ..
                    },
                ordering: None,
            } if let Some(register) = self.tables.register_globals.get(id) => {
                self.lower_register_read(*register, value)?
            }
            ValueKind::Read {
                place,
                ordering: None,
            } if place.access.volatile => {
                let read = match self.bit_field_accessor(place, "get")? {
                    Some((storage, getter)) => Expr::MethodCall {
                        recv: Box::new(places::volatile_read(Expr::AddrOf {
                            mutable: false,
                            expr: Box::new(storage),
                        })),
                        method: getter,
                        args: Vec::new(),
                        unsafe_: rust::Unsafe(false),
                    },
                    None => {
                        self.reject_unaligned_volatile(place)?;
                        places::volatile_read(self.lower_address(place, false)?)
                    }
                };
                unsafe_op(read)
            }
            ValueKind::Read {
                place,
                ordering: None,
            } => {
                if let Some(swizzle) = self.lower_swizzle_read(place)? {
                    return Ok(swizzle);
                }
                if let Some(lane) = self.lower_lane_read(place)? {
                    return Ok(lane);
                }
                if let Some(erased) = self.erased_ancestor(place)? {
                    let address = self.lower_address(erased, false)?;
                    let (copy, read) =
                        self.with_erased_copy(erased, |lowerer| lowerer.lower_value(value))?;
                    return Ok(Expr::Block(Box::new(rust::Block {
                        stmts: vec![Stmt::local(
                            rust::LocalOrigin::Synthetic,
                            copy,
                            false,
                            None,
                            Some(Expr::MethodCall {
                                recv: Box::new(address),
                                method: "read_unaligned".into(),
                                args: Vec::new(),
                                unsafe_: rust::Unsafe(true),
                            }),
                        )],
                        tail: Some(Box::new(read)),
                    })));
                }
                if let Some(address) = self.erased_field_address(place, false)? {
                    return Ok(unsafe_op(Expr::MethodCall {
                        recv: Box::new(address),
                        method: "read_unaligned".into(),
                        args: Vec::new(),
                        unsafe_: rust::Unsafe(true),
                    }));
                }
                if let Some(unaligned) = self.lower_unaligned_read(place)? {
                    return Ok(unaligned);
                }
                let in_packed = self.bit_unit_in_packed(place);
                let lowered = match self.bit_field_accessor(place, "get")? {
                    Some((storage, getter)) => Expr::MethodCall {
                        recv: Box::new(if in_packed {
                            Self::unaligned_bit_unit_read(storage)
                        } else {
                            storage
                        }),
                        method: getter,
                        args: Vec::new(),
                        unsafe_: rust::Unsafe(false),
                    },
                    None if self.support_scalar_field(place) => {
                        Expr::cast(self.lower_place(place)?, self.lower_type(&place.ty)?)
                    }
                    None => self.lower_place(place)?,
                };
                let lowered = if matches!(value.ty, ir::Type::VaList) {
                    clone_va_list(if self.place_is_unsafe(place) {
                        through_raw_pointer(lowered)
                    } else {
                        lowered
                    })
                } else {
                    lowered
                };
                if self.place_is_unsafe(place) {
                    unsafe_op(lowered)
                } else {
                    lowered
                }
            }
            ValueKind::Copy { operand, .. } => self.lower_value(operand)?,
            ValueKind::AddressOf(ir::Place {
                kind: PlaceKind::Binding(id),
                ..
            }) if self.tables.names.contains_key(id) => self.lower_function_address(value, *id)?,
            ValueKind::AddressOf(place) | ValueKind::ArrayDecay { place, .. }
                if let Some(address) = self.vla_address(place)? =>
            {
                Expr::cast(address, self.lower_value_type(value)?)
            }
            ValueKind::AddressOf(place) | ValueKind::ArrayDecay { place, .. }
                if let Some(address) = self.erased_address(place, true)? =>
            {
                unsafe_op(Expr::cast(address, self.lower_value_type(value)?))
            }
            ValueKind::AddressOf(place) | ValueKind::ArrayDecay { place, .. }
                if let PlaceKind::Field { bits: None, .. } = place.kind
                    && let Some(offset) = self.tables.null_place_offset(place) =>
            {
                Expr::cast(
                    Expr::Value(rust::RustValue::Usize(offset as usize)),
                    self.lower_value_type(value)?,
                )
            }
            ValueKind::AddressOf(place) => match place.kind {
                PlaceKind::Deref(ref pointer) if self.pending_macro_wraps(place.id).is_empty() => {
                    self.lower_value(pointer)?
                }
                _ if self.shared_root(place) => Expr::cast(
                    Expr::AddrOf {
                        mutable: false,
                        expr: Box::new(self.lower_place(place)?),
                    },
                    self.lower_value_type(value)?,
                ),
                _ => {
                    let address = Expr::AddrOf {
                        mutable: !matches!(
                            self.tables.resolve_type(&value.ty),
                            ir::Type::Pointer {
                                is_const: true,
                                space: _,
                                ..
                            }
                        ),
                        expr: Box::new(self.lower_place(place)?),
                    };
                    if self.place_is_unsafe(place) {
                        unsafe_op(address)
                    } else {
                        address
                    }
                }
            },
            ValueKind::Convert {
                kind: ir::ConversionKind::VectorSplat,
                operand,
                ..
            } => {
                let ty = self.lower_type(&value.ty)?;
                Expr::Call {
                    func: Box::new(vectors::vector_constructor(&ty, "splat")),
                    args: vec![self.lower_value(operand)?],
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                }
            }
            ValueKind::Convert {
                kind: ir::ConversionKind::VectorBitCast,
                operand,
                ..
            } if [&operand.ty, &value.ty]
                .into_iter()
                .any(|ty| matches!(self.tables.resolve_type(ty), ir::Type::Sizeless(_))) =>
            {
                self.lower_sve_bit_cast(value, operand)?
            }
            ValueKind::Convert {
                kind: ir::ConversionKind::VectorBitCast,
                operand,
                ..
            } => Expr::Transmute {
                from: self.lower_type(&operand.ty)?,
                to: self.lower_type(&value.ty)?,
                expr: Box::new(self.lower_value(operand)?),
            },
            ValueKind::Convert {
                kind: ir::ConversionKind::BitCast,
                operand,
                ..
            } if matches!(
                self.tables.resolve_type(&operand.ty),
                ir::Type::Vector { .. }
            ) || matches!(self.tables.resolve_type(&value.ty), ir::Type::Vector { .. }) =>
            {
                Expr::Transmute {
                    from: self.lower_type(&operand.ty)?,
                    to: self.lower_type(&value.ty)?,
                    expr: Box::new(self.lower_value(operand)?),
                }
            }
            ValueKind::Convert {
                kind: ir::ConversionKind::BitCast,
                operand,
                ..
            } if matches!(
                (
                    self.tables.resolve_type(&operand.ty),
                    self.tables.resolve_type(&value.ty)
                ),
                (
                    ir::Type::Numeric(ir::NumericType::Integer { .. }),
                    ir::Type::Numeric(ir::NumericType::Float(
                        ir::FloatType::F16 | ir::FloatType::F32 | ir::FloatType::F64
                    ))
                ) | (
                    ir::Type::Numeric(ir::NumericType::Float(
                        ir::FloatType::F16 | ir::FloatType::F32 | ir::FloatType::F64
                    )),
                    ir::Type::Numeric(ir::NumericType::Integer { .. })
                )
            ) =>
            {
                Expr::Transmute {
                    from: self.lower_type(&operand.ty)?,
                    to: self.lower_type(&value.ty)?,
                    expr: Box::new(self.lower_value(operand)?),
                }
            }
            ValueKind::Convert {
                kind: ir::ConversionKind::BitCast,
                operand,
                ..
            } if [&operand.ty, &value.ty].into_iter().any(|ty| {
                matches!(
                    self.tables.resolve_type(ty),
                    ir::Type::Complex(
                        ir::NumericType::Integer { .. }
                            | ir::NumericType::Float(
                                ir::FloatType::F16 | ir::FloatType::F32 | ir::FloatType::F64
                            )
                    )
                )
            }) && [&operand.ty, &value.ty].into_iter().all(|ty| {
                matches!(
                    self.tables.resolve_type(ty),
                    ir::Type::Complex(
                        ir::NumericType::Integer { .. }
                            | ir::NumericType::Float(
                                ir::FloatType::F16 | ir::FloatType::F32 | ir::FloatType::F64
                            )
                    ) | ir::Type::Numeric(
                        ir::NumericType::Integer { .. }
                            | ir::NumericType::Float(
                                ir::FloatType::F16 | ir::FloatType::F32 | ir::FloatType::F64
                            )
                    )
                )
            }) =>
            {
                Expr::Transmute {
                    from: self.lower_type(&operand.ty)?,
                    to: self.lower_type(&value.ty)?,
                    expr: Box::new(self.lower_value(operand)?),
                }
            }
            ValueKind::Lane { vector, index } => Expr::Index {
                base: Box::new(self.lower_value(vector)?),
                index: Box::new(self.lower_index(index)?),
            },
            ValueKind::Convert { .. }
                if self.in_static_initializer
                    && let Some(bits) = self.tables.fold_long_double(value) =>
            {
                self.lower_type(&value.ty)?;
                long_double_literal(bits)
            }
            ValueKind::Convert { operand, .. }
                if self.in_static_initializer
                    && self.tables.is_long_double(&operand.ty)
                    && let Some(bits) = self.tables.fold_narrowed_long_double(value) =>
            {
                self.lower_number(&ir::Number::FloatBits(bits), &value.ty)?
            }
            ValueKind::Convert { operand, .. }
                if self.in_static_initializer
                    && self.tables.is_long_double(&operand.ty)
                    && let Some(integer) = self.tables.fold_integer(value) =>
            {
                Expr::cast(
                    Expr::Value(rust::RustValue::U128(integer as u128)),
                    self.lower_value_type(value)?,
                )
            }
            ValueKind::Convert {
                kind: ir::ConversionKind::PtrToInt,
                operand,
                ..
            } if self.tables.wide_int(&value.ty).is_none()
                && let Some(offset) = self.tables.null_address_offset(operand) =>
            {
                Expr::cast(
                    Expr::Value(rust::RustValue::Usize(offset as usize)),
                    self.lower_value_type(value)?,
                )
            }
            ValueKind::Convert { .. }
                if self.in_static_initializer
                    && let Some(root) = self.tables.pointer_int_round_trip_root(value) =>
            {
                self.lower_value(&ir::Value {
                    ty: value.ty.clone(),
                    node: Span {
                        value: ValueKind::Convert {
                            kind: ir::ConversionKind::PointerCast,
                            operand: Box::new(root.clone()),
                            reason: ir::ConversionReason::Explicit,
                            semantics: ir::ConversionSema::Exact,
                        },
                        id: value.node.id,
                        spelling: value.node.spelling,
                        expansion: value.node.expansion,
                        provenance: value.node.provenance,
                        macro_origin: value.node.macro_origin.clone(),
                        macro_nesting: value.node.macro_nesting.clone(),
                        sequencing: None,
                        leading_space: value.node.leading_space,
                        digraph: value.node.digraph,
                    },
                })?
            }
            ValueKind::Convert { operand, .. }
                if self.tables.wide_int(&operand.ty).is_some()
                    || self.tables.wide_int(&value.ty).is_some() =>
            {
                self.lower_wide_int_conversion(value, operand)?
            }
            ValueKind::Convert { operand, .. }
                if self.tables.is_long_double(&operand.ty)
                    || self.tables.is_long_double(&value.ty) =>
            {
                self.lower_long_double_conversion(operand, &value.ty)?
            }
            ValueKind::Convert { kind, operand, .. }
                if matches!(
                    self.tables.resolve_type(&operand.ty),
                    ir::Type::Vector { .. }
                ) || matches!(self.tables.resolve_type(&value.ty), ir::Type::Vector { .. }) =>
            {
                self.lower_vector_convert(value, *kind, operand)?
            }
            ValueKind::Convert {
                kind: ir::ConversionKind::IntToFloat,
                operand,
                semantics:
                    ir::ConversionSema::IntToFloat {
                        exact: false,
                        floating:
                            ir::FloatingSemantics {
                                rounding: ir::Rounding::Environment,
                                ..
                            },
                    },
                ..
            } if let Some(lowered) = self.lower_environment_int_to_float(operand, &value.ty)? => {
                lowered
            }
            ValueKind::Convert {
                kind: ir::ConversionKind::FloatNarrow,
                operand,
                semantics:
                    ir::ConversionSema::Floating(ir::FloatingSemantics {
                        rounding: ir::Rounding::Environment,
                        ..
                    }),
                ..
            } if self.environment_float_suffix(&operand.ty) == Some("f64")
                && self.environment_float_suffix(&value.ty) == Some("f32") =>
            {
                let args = vec![self.lower_value(operand)?];
                self.call_c_bridge(
                    "__slate_fenv_f64_to_f32".into(),
                    vec![rust::Type::Prim(Prim::F64)],
                    rust::Type::Prim(Prim::F32),
                    args,
                    FunctionIdentity::Unknown,
                )
            }
            ValueKind::Shuffle { left, right, mask } => {
                self.lower_shuffle(value, left, right.as_deref(), mask)?
            }
            ValueKind::Unary { op, operand, .. }
                if matches!(self.tables.resolve_type(&value.ty), ir::Type::Vector { .. }) =>
            {
                self.lower_vector_unary(value, *op, operand)?
            }
            ValueKind::Convert {
                kind: ir::ConversionKind::Reinterpret,
                operand,
                reason,
                ..
            } if *reason != ir::ConversionReason::Explicit
                && operand.ty == value.ty
                && self.lower_value_type(operand)? == self.lower_value_type(value)? =>
            {
                self.lower_value(operand)?
            }
            ValueKind::Convert {
                kind: ir::ConversionKind::EnumToInt | ir::ConversionKind::IntToEnum,
                operand,
                reason,
                ..
            } if *reason != ir::ConversionReason::Explicit
                && self.lower_value_type(operand)? == self.lower_value_type(value)? =>
            {
                self.lower_value(operand)?
            }
            ValueKind::Convert {
                kind:
                    ir::ConversionKind::Widen
                    | ir::ConversionKind::Truncate
                    | ir::ConversionKind::Reinterpret
                    | ir::ConversionKind::EnumToInt
                    | ir::ConversionKind::IntToEnum,
                operand,
                ..
            } if !self.tables.macro_values.contains_key(&operand.node.id)
                && let Some(converted) = self.converted_enumerator(operand, value)? =>
            {
                converted
            }
            ValueKind::Convert {
                kind,
                operand,
                reason,
                ..
            } => {
                let operand = if odd_width(self.tables.resolve_type(&value.ty)).is_none() {
                    let target = self.lower_value_type(value)?;
                    let operand = if *kind == ir::ConversionKind::Reinterpret {
                        self.peel_resize(operand, value)
                    } else {
                        operand
                    };
                    self.peel_widening_to_named(operand, &target)
                } else {
                    operand
                };
                let from = match odd_width(self.tables.resolve_type(&operand.ty)) {
                    Some((_, _, container)) => rust::Type::Prim(container),
                    None => self.lower_type(&operand.ty)?,
                };
                if *kind == ir::ConversionKind::PointerCast
                    && let ValueKind::ArrayDecay { place, .. } = &operand.node.value
                    && let PlaceKind::Binding(id) = place.kind
                    && let Some(bytes) = self.tables.strings.get(&id)
                    && !self.tables.macro_values.contains_key(&operand.node.id)
                {
                    let target = self.lower_value_type(value)?;
                    if thin_pointer(&target) {
                        return Ok(self.string_literal_pointer(bytes, target));
                    }
                }
                let mut expr = self.lower_value(operand)?;
                if *kind == ir::ConversionKind::PointerCast
                    && matches!(operand.node.value, ValueKind::ArrayDecay { .. })
                    && !self.tables.macro_values.contains_key(&operand.node.id)
                    && let Expr::Cast { ty: decayed, .. } = &mut expr
                    && thin_pointer(decayed)
                {
                    let target = self.lower_value_type(value)?;
                    if thin_pointer(&target) {
                        *decayed = target;
                        return Ok(expr);
                    }
                }
                if matches!(
                    kind,
                    ir::ConversionKind::Widen
                        | ir::ConversionKind::Truncate
                        | ir::ConversionKind::Reinterpret
                ) && matches!(operand.node.value, ValueKind::LayoutQuery { .. })
                    && !self.tables.macro_values.contains_key(&operand.node.id)
                    && odd_width(self.tables.resolve_type(&value.ty)).is_none()
                    && let Expr::Cast {
                        expr: query,
                        ty: queried,
                        ..
                    } = &mut expr
                    && matches!(**query, Expr::LayoutQuery { .. } | Expr::ConstBlock(_))
                {
                    let target = self.lower_value_type(value)?;
                    if integer_prim(queried) && integer_prim(&target) {
                        *queried = target;
                        return Ok(expr);
                    }
                }
                let implicit = *reason != ir::ConversionReason::Explicit
                    && !self.tables.macro_values.contains_key(&operand.node.id);
                let added = implicit && integer_prim(&from);
                let Some((_, _, container)) = odd_width(self.tables.resolve_type(&value.ty)) else {
                    let target = self.lower_value_type(value)?;
                    if added && integer_prim(&target) {
                        return Ok(match self.implicit_integer(operand, value) {
                            Some(conversion) => Expr::implicit_cast(
                                expr,
                                target,
                                self.lower_value_type(operand)?,
                                conversion,
                            ),
                            None => cast_integer(expr, target),
                        });
                    }
                    if implicit
                        && *kind == ir::ConversionKind::PointerCast
                        && thin_pointer(&from)
                        && thin_pointer(&target)
                    {
                        return Ok(Expr::implicit_cast(
                            expr,
                            target,
                            self.lower_value_type(operand)?,
                            rust::ImplicitConversion::DataPointer,
                        ));
                    }
                    if *kind == ir::ConversionKind::IntToPtr
                        && matches!(from, rust::Type::Prim(rust::Prim::Bool))
                    {
                        expr = Expr::cast(expr, rust::Type::Prim(rust::Prim::Usize));
                    }
                    return Ok(convert_function_pointer(from, target, Box::new(expr)));
                };
                if added {
                    expr = untyped_literal(expr, &rust::Type::Prim(container));
                }
                self.narrow_integer(expr, &value.ty)?
            }
            ValueKind::ArrayDecay { place, .. }
                if let PlaceKind::Binding(id) = place.kind
                    && let Some(string) = self.string_global(id) =>
            {
                if matches!(string, LocalString::Str(_)) {
                    return Err(Invariant::UnprovenBorrow(value.to_string()).into());
                }
                let pointer = Expr::MethodCall {
                    recv: Box::new(Expr::var(self.binding_name(id).as_str().into())),
                    method: "as_ptr".into(),
                    args: Vec::new(),
                    unsafe_: rust::Unsafe(false),
                };
                let ty = self.lower_value_type(value)?;
                if is_c_char_const_ptr(&ty, self.tables.rust_layout.char_signed) {
                    pointer
                } else {
                    Expr::cast(pointer, ty)
                }
            }
            ValueKind::ArrayDecay { place, .. } => {
                let bytes = match place.kind {
                    PlaceKind::Binding(id) => self.tables.strings.get(&id),
                    _ => None,
                };
                let Some(bytes) = bytes else {
                    let array = self.lower_place(place)?;
                    let ty = self.lower_value_type(value)?;
                    let decayed = if self.tables.place_is_static(place)
                        || self.place_in_packed(place)
                        || self.in_erased_field(place)
                        || matches!(
                            self.tables.resolve_type(&place.ty),
                            ir::Type::Array { length: None, .. }
                        ) {
                        Expr::cast(
                            Expr::AddrOf {
                                mutable: !matches!(
                                    self.tables.resolve_type(&value.ty),
                                    ir::Type::Pointer {
                                        is_const: true,
                                        space: _,
                                        ..
                                    }
                                ),
                                expr: Box::new(array),
                            },
                            ty,
                        )
                    } else {
                        let mutable = !self.shared_root(place)
                            && !matches!(
                                value.ty,
                                ir::Type::Pointer {
                                    is_const: true,
                                    space: _,
                                    ..
                                }
                            );
                        let element = match self.tables.resolve_type(&place.ty) {
                            ir::Type::Array { element, .. } => self.lower_type(element).ok(),
                            _ => None,
                        };
                        let pointer = Expr::MethodCall {
                            recv: Box::new(array),
                            method: if mutable { "as_mut_ptr" } else { "as_ptr" }.into(),
                            args: Vec::new(),
                            unsafe_: rust::Unsafe(false),
                        };
                        let atomic_array = self
                            .tables
                            .atomic_array_align(&place.ty, place.access.atomic)
                            .is_some();
                        if !atomic_array
                            && element.is_some_and(|element| {
                                ty == rust::Type::Ptr {
                                    mutable,
                                    inner: Box::new(element),
                                }
                            })
                        {
                            pointer
                        } else {
                            Expr::cast(pointer, ty)
                        }
                    };
                    return Ok(if self.place_is_unsafe(place) {
                        unsafe_op(decayed)
                    } else {
                        decayed
                    });
                };
                let ty = self.lower_value_type(value)?;
                self.string_literal_pointer(bytes, ty)
            }
            ValueKind::Arith { .. } | ValueKind::Unary { .. }
                if let Some(bits) = self.tables.fold_long_double(value) =>
            {
                self.lower_type(&value.ty)?;
                long_double_literal(bits)
            }
            ValueKind::Arith {
                op,
                left,
                right,
                semantics:
                    ir::ArithSema::Integer {
                        overflow: ir::Overflow::Trap,
                    },
            } if let Some(method) = overflow_method(*op)
                && !matches!(self.tables.resolve_type(&value.ty), ir::Type::Vector { .. }) =>
            {
                let exact = Expr::MethodCall {
                    recv: Box::new(self.lower_value(left)?),
                    method: format!("strict_{method}"),
                    args: vec![self.lower_value(right)?],
                    unsafe_: rust::Unsafe(false),
                };
                self.lower_small_bitint_trap(exact, &value.ty)?
            }
            ValueKind::Arith {
                op, left, right, ..
            } if self.tables.wide_int(&value.ty).is_some()
                && let Some(lowered) = self.lower_wide_int_arith(*op, left, right)? =>
            {
                lowered
            }
            ValueKind::Arith {
                op, left, right, ..
            } if is_small_bit_precise(self.tables.resolve_type(&value.ty))
                && let Some(lowered) =
                    self.lower_small_bitint_arith(value, *op, left, right)? =>
            {
                lowered
            }
            ValueKind::Compare {
                op, left, right, ..
            } if self.tables.wide_int(&left.ty).is_some() => {
                self.lower_wide_int_compare(*op, left, right)?
            }
            ValueKind::Arith {
                op: op @ (ir::ArithOp::Add | ir::ArithOp::Sub | ir::ArithOp::Mul),
                left,
                right,
                semantics:
                    ir::ArithSema::Integer {
                        overflow: ir::Overflow::Wrap,
                    },
            } if !matches!(self.tables.resolve_type(&value.ty), ir::Type::Vector { .. }) => {
                Expr::MethodCall {
                    recv: Box::new(self.lower_value(left)?),
                    method: format!(
                        "wrapping_{}",
                        overflow_method(*op).ok_or_else(|| unsupported_value(value))?
                    ),
                    args: vec![self.lower_value(right)?],
                    unsafe_: rust::Unsafe(false),
                }
            }
            ValueKind::Arith {
                op,
                left,
                right,
                semantics:
                    ir::ArithSema::Floating {
                        floating:
                            ir::FloatingSemantics {
                                rounding: ir::Rounding::Environment,
                                ..
                            },
                        ..
                    },
            } if let Some(lowered) =
                self.lower_environment_arith(*op, left, right, &value.ty)? =>
            {
                lowered
            }
            ValueKind::Arith {
                op: op @ (ir::ArithOp::Add | ir::ArithOp::Sub),
                left,
                right,
                semantics:
                    ir::ArithSema::Floating {
                        floating:
                            ir::FloatingSemantics {
                                rounding: ir::Rounding::NearestEven,
                                ..
                            },
                        contract: ir::Contraction::On | ir::Contraction::Fast,
                    },
            } if let Some(lowered) =
                self.lower_contracted_arith(*op, left, right, &value.ty)? =>
            {
                lowered
            }
            ValueKind::Overflow {
                op,
                left,
                right,
                result,
            } => self.lower_overflow(value, *op, left, right, result)?,
            ValueKind::Arith {
                op, left, right, ..
            } => {
                if self.tables.may_trip_known_panics(*op, value, right) {
                    self.dependencies.known_panics = true;
                }
                Expr::Binary {
                    op: match op {
                        ir::ArithOp::Add => BinOp::Add,
                        ir::ArithOp::Sub => BinOp::Sub,
                        ir::ArithOp::Mul => BinOp::Mul,
                        ir::ArithOp::Div => BinOp::Div,
                        ir::ArithOp::Rem => BinOp::Rem,
                        ir::ArithOp::And => BinOp::BitAnd,
                        ir::ArithOp::Or => BinOp::BitOr,
                        ir::ArithOp::Xor => BinOp::BitXor,
                        ir::ArithOp::Shl => BinOp::Shl,
                        ir::ArithOp::Shr => BinOp::Shr,
                        _ => return Err(unsupported_value(value)),
                    },
                    lhs: Box::new(self.lower_value(left)?),
                    rhs: Box::new(self.lower_value(right)?),
                }
            }
            ValueKind::Unary {
                op: ir::UnaryArithOp::Neg,
                operand,
                ..
            } if let ValueKind::Constant(ir::Number::FloatBits(bits)) = operand.node.value
                && self.tables.is_long_double(&value.ty) =>
            {
                self.lower_type(&value.ty)?;
                long_double_literal(bits ^ (1 << 79))
            }
            ValueKind::Unary {
                op: ir::UnaryArithOp::Neg,
                operand,
                ..
            } if matches!(
                value.ty,
                ir::Type::Numeric(ir::NumericType::Float(
                    ir::FloatType::F16
                        | ir::FloatType::F32
                        | ir::FloatType::F64
                        | ir::FloatType::F80
                        | ir::FloatType::F128
                ))
            ) =>
            {
                Expr::Unary {
                    op: rust::UnaryOp::Neg,
                    expr: Box::new(self.lower_value(operand)?),
                }
            }
            ValueKind::Unary {
                op: ir::UnaryArithOp::Neg,
                operand,
                semantics:
                    ir::ArithSema::Integer {
                        overflow: ir::Overflow::Trap,
                    },
            } if !matches!(self.tables.resolve_type(&value.ty), ir::Type::Vector { .. }) => {
                let exact = method_call(self.lower_value(operand)?, "strict_neg", Vec::new());
                self.lower_small_bitint_trap(exact, &value.ty)?
            }
            ValueKind::Unary { op, operand, .. } if self.tables.wide_int(&value.ty).is_some() => {
                let method = match op {
                    ir::UnaryArithOp::Neg => "wrapping_neg",
                    ir::UnaryArithOp::Not => "bitnot",
                    ir::UnaryArithOp::ByteSwap => return Err(unsupported_value(value)),
                };
                method_call(self.lower_value(operand)?, method, Vec::new())
            }
            ValueKind::Unary { op, operand, .. }
                if is_small_bit_precise(self.tables.resolve_type(&value.ty)) =>
            {
                let operand = self.lower_value(operand)?;
                let unary = match op {
                    ir::UnaryArithOp::Neg => method_call(operand, "wrapping_neg", Vec::new()),
                    ir::UnaryArithOp::Not => Expr::Unary {
                        op: rust::UnaryOp::Not,
                        expr: Box::new(operand),
                    },
                    ir::UnaryArithOp::ByteSwap => return Err(unsupported_value(value)),
                };
                self.narrow_integer(unary, &value.ty)?
            }
            ValueKind::Unary {
                op: ir::UnaryArithOp::Not,
                operand,
                ..
            } if matches!(value.ty, ir::Type::Bool)
                && !self.tables.macro_values.contains_key(&operand.node.id)
                && let ValueKind::Compare {
                    op: op @ (ir::CompareOp::Eq | ir::CompareOp::Ne),
                    left,
                    right,
                    ..
                } = &operand.node.value
                && let Some(pointer) = self.raw_null_operand(left, right) =>
            {
                self.lower_null_check(*op == ir::CompareOp::Ne, pointer)?
            }
            ValueKind::Unary {
                op,
                operand,
                semantics,
            } if value.ty.integer_bits().is_some() => {
                let operand = self.lower_value(operand)?;
                match (op, semantics) {
                    (ir::UnaryArithOp::Not, _) => Expr::Unary {
                        op: rust::UnaryOp::Not,
                        expr: Box::new(operand),
                    },
                    (
                        ir::UnaryArithOp::Neg,
                        ir::ArithSema::Integer {
                            overflow: ir::Overflow::Undefined,
                        },
                    ) => Expr::Unary {
                        op: rust::UnaryOp::Neg,
                        expr: Box::new(operand),
                    },
                    (
                        ir::UnaryArithOp::Neg,
                        ir::ArithSema::Integer {
                            overflow: ir::Overflow::Wrap,
                        },
                    ) => method_call(operand, "wrapping_neg", Vec::new()),
                    _ => {
                        return Err(unsupported_value(value));
                    }
                }
            }
            ValueKind::Logical { op, left, right } if matches!(value.ty, ir::Type::Bool) => {
                Expr::Binary {
                    op: match op {
                        ir::LogicalOp::And => BinOp::And,
                        ir::LogicalOp::Or => BinOp::Or,
                    },
                    lhs: Box::new(self.lower_condition(left)?),
                    rhs: Box::new(self.lower_condition(right)?),
                }
            }
            ValueKind::StatementExpression(evaluation) => {
                self.lower_evaluation(evaluation, Self::lower_value)?
            }
            ValueKind::Conditional {
                condition,
                then_value,
                else_value,
            } => {
                let select = match self.lower_if_let_value(
                    condition,
                    then_value,
                    else_value,
                    Self::lower_value,
                )? {
                    Some(select) => select,
                    None => Expr::If {
                        cond: Box::new(self.lower_condition(condition)?),
                        then_expr: Box::new(self.lower_value(then_value)?),
                        else_expr: Box::new(self.lower_value(else_value)?),
                    },
                };
                match self.lower_type(&value.ty)? {
                    ty @ rust::Type::FnPtr { .. } => {
                        let temp = self.next_temp();
                        Expr::Block(Box::new(rust::Block {
                            stmts: vec![Stmt::local(
                                rust::LocalOrigin::Synthetic,
                                temp.clone(),
                                false,
                                Some(ty),
                                Some(select),
                            )],
                            tail: Some(Box::new(Expr::var(temp.into()))),
                        }))
                    }
                    _ => select,
                }
            }
            ValueKind::Compare {
                op, left, right, ..
            } if matches!(self.tables.resolve_type(&left.ty), ir::Type::Vector { .. }) => {
                return self.lower_vector_compare(value, *op, left, right);
            }
            ValueKind::Compare {
                op: op @ (ir::CompareOp::Eq | ir::CompareOp::Ne),
                left,
                right,
                ..
            } if let Some(check) = self.null_check(*op == ir::CompareOp::Eq, left, right) => check,
            ValueKind::Compare {
                op: op @ (ir::CompareOp::Eq | ir::CompareOp::Ne),
                left,
                right,
                ..
            } if let Some(pointer) = self.opaque_null_operand(left, right) => {
                let is_null = Expr::Call {
                    func: Box::new(Expr::var("::slate_support::opaque_is_null".into())),
                    args: vec![self.lower_value(pointer)?],
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                };
                match op {
                    ir::CompareOp::Eq => is_null,
                    _ => Expr::Unary {
                        op: rust::UnaryOp::Not,
                        expr: Box::new(is_null),
                    },
                }
            }
            ValueKind::Compare {
                op: op @ (ir::CompareOp::Eq | ir::CompareOp::Ne),
                left,
                right,
                ..
            } if let Some(pointer) = self.raw_null_operand(left, right) => {
                self.lower_null_check(*op == ir::CompareOp::Eq, pointer)?
            }
            ValueKind::Compare {
                op, left, right, ..
            } if let Some(fused) = self.string_comparison(*op, left, right).transpose() => fused?,
            ValueKind::Compare {
                op, left, right, ..
            } => {
                let is_decay = |operand: &ir::Value| {
                    matches!(operand.node.value, ValueKind::FunctionDecay { .. })
                };
                let is_null = |operand: &ir::Value| matches!(operand.node.value, ValueKind::Null);
                let pin_left = is_decay(left) && (is_decay(right) || is_null(right));
                let pin_right = is_decay(right) && is_null(left);
                Expr::Binary {
                    op: match op {
                        ir::CompareOp::Eq => BinOp::Eq,
                        ir::CompareOp::Ne => BinOp::Ne,
                        ir::CompareOp::Lt => BinOp::Lt,
                        ir::CompareOp::Le => BinOp::Le,
                        ir::CompareOp::Gt => BinOp::Gt,
                        ir::CompareOp::Ge => BinOp::Ge,
                    },
                    lhs: Box::new(if pin_left {
                        self.lower_typed_function_address(left)?
                    } else {
                        self.lower_value(left)?
                    }),
                    rhs: Box::new(if pin_right {
                        self.lower_typed_function_address(right)?
                    } else {
                        self.lower_value(right)?
                    }),
                }
            }
            ValueKind::PointerOffset {
                pointer,
                amount,
                subtract,
                element,
                overflow,
            } => self.lower_pointer_offset(
                value,
                pointer,
                amount,
                *subtract,
                element,
                matches!(overflow, ir::Overflow::Wrap),
            )?,
            ValueKind::PointerDifference { left, right, .. }
                if let (ValueKind::LabelAddress(left), ValueKind::LabelAddress(right)) =
                    (&left.node.value, &right.node.value) =>
            {
                Expr::cast(
                    Expr::Value(rust::RustValue::I64(
                        control_flow::label_code(*left) as i64
                            - control_flow::label_code(*right) as i64,
                    )),
                    self.lower_value_type(value)?,
                )
            }
            ValueKind::PointerDifference {
                left,
                right,
                element,
            } => self.lower_pointer_difference(value, left, right, element)?,
            ValueKind::FunctionDecay {
                place:
                    ir::Place {
                        kind: PlaceKind::Binding(id),
                        ..
                    },
            } => self.lower_function_address(value, *id)?,
            ValueKind::FloatClass { operand, test } if self.tables.is_long_double(&operand.ty) => {
                let lowered = self.lower_value(operand)?;
                let mask = match test {
                    ir::FloatClassTest::SignBit => {
                        return Ok(long_double_shim("__slate_f80_signbit", lowered));
                    }
                    ir::FloatClassTest::Signaling => 0x1,
                    ir::FloatClassTest::Nan => 0x3,
                    ir::FloatClassTest::Infinite => 0x204,
                    ir::FloatClassTest::Finite => 0x1f8,
                    ir::FloatClassTest::Normal => 0x108,
                    ir::FloatClassTest::Subnormal => 0x90,
                    ir::FloatClassTest::Zero => 0x60,
                };
                Expr::Call {
                    func: Box::new(Expr::var("__slate_f80_is_fp_class".into())),
                    args: vec![lowered, Expr::Value(rust::RustValue::I64(mask))],
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                }
            }
            ValueKind::FloatClass { operand, test }
                if matches!(
                    self.tables.resolve_type(&operand.ty),
                    ir::Type::Numeric(ir::NumericType::Float(
                        ir::FloatType::F16
                            | ir::FloatType::F32
                            | ir::FloatType::F64
                            | ir::FloatType::F128
                    ))
                ) =>
            {
                let lowered = self.lower_value(operand)?;
                let method = match test {
                    ir::FloatClassTest::Nan => "is_nan",
                    ir::FloatClassTest::Infinite => "is_infinite",
                    ir::FloatClassTest::Finite => "is_finite",
                    ir::FloatClassTest::Normal => "is_normal",
                    ir::FloatClassTest::Subnormal => "is_subnormal",
                    ir::FloatClassTest::SignBit => "is_sign_negative",
                    ir::FloatClassTest::Zero => {
                        return Ok(Expr::Binary {
                            op: BinOp::Eq,
                            lhs: Box::new(lowered),
                            rhs: Box::new(Expr::cast(
                                Expr::Value(rust::RustValue::I64(0)),
                                self.lower_type(&operand.ty)?,
                            )),
                        });
                    }
                    ir::FloatClassTest::Signaling => {
                        let (width, mantissa) = match self.tables.resolve_type(&operand.ty) {
                            ir::Type::Numeric(ir::NumericType::Float(ir::FloatType::F16)) => {
                                (16, 10)
                            }
                            ir::Type::Numeric(ir::NumericType::Float(ir::FloatType::F32)) => {
                                (32, 23)
                            }
                            ir::Type::Numeric(ir::NumericType::Float(ir::FloatType::F64)) => {
                                (64, 52)
                            }
                            _ => (128, 112),
                        };
                        return Ok(signaling_nan_test(lowered, width, mantissa));
                    }
                };
                Expr::MethodCall {
                    recv: Box::new(lowered),
                    method: method.into(),
                    args: Vec::new(),
                    unsafe_: rust::Unsafe(false),
                }
            }
            ValueKind::Null => self.lower_null(value)?,
            ValueKind::Block(block) => self.lower_block_literal(block)?,
            ValueKind::LabelAddress(id) => Expr::cast(
                Expr::Value(rust::RustValue::Usize(control_flow::label_code(*id))),
                self.lower_value_type(value)?,
            ),
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if self.tables.builtin_name(*id).is_some_and(is_stdc_bit) => {
                let Some(builtin) = self.tables.builtin_name(*id) else {
                    return Err(unsupported_value(value));
                };
                self.lower_stdc_bit(value, builtin, arguments)?
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if let Some(method) = self.tables.builtin_name(*id).and_then(stdc_rotate_method) => {
                self.lower_stdc_rotate(value, method, arguments)?
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if let Some(method) = self.tables.builtin_name(*id).and_then(rotate_method) => {
                let [operand, count] = arguments.as_slice() else {
                    return Err(unsupported_value(value));
                };
                Expr::MethodCall {
                    recv: Box::new(self.lower_value(operand)?),
                    method: method.into(),
                    args: vec![cast_integer(
                        self.lower_value(count)?,
                        rust::Type::Prim(Prim::U32),
                    )],
                    unsafe_: rust::Unsafe(false),
                }
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if let Some(op) = self.tables.builtin_name(*id).and_then(shift64_op) => {
                let [operand, count] = arguments.as_slice() else {
                    return Err(unsupported_value(value));
                };
                let mask = match self.tables.target.family {
                    TargetFamily::X86 => 31i64,
                    TargetFamily::X86_64 => 63i64,
                    _ => return Err(unsupported_value(value)),
                };
                Expr::Binary {
                    op,
                    lhs: Box::new(self.lower_value(operand)?),
                    rhs: Box::new(Expr::Binary {
                        op: BinOp::BitAnd,
                        lhs: Box::new(self.lower_value(count)?),
                        rhs: Box::new(Expr::Value(mask.into())),
                    }),
                }
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if let Some(op) = self.tables.builtin_name(*id).and_then(shift128_op) => {
                self.lower_shift128(value, op, arguments)?
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if matches!(
                self.tables.builtin_name(*id),
                Some("_ReadWriteBarrier" | "_ReadBarrier" | "_WriteBarrier")
            ) =>
            {
                if !arguments.is_empty() {
                    return Err(unsupported_value(value));
                }
                Expr::Call {
                    func: Box::new(Expr::var("core::sync::atomic::compiler_fence".into())),
                    args: vec![Expr::var("core::sync::atomic::Ordering::SeqCst".into())],
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                }
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if matches!(
                self.tables.builtin_name(*id),
                Some("__readgsqword" | "__readfsdword")
            ) =>
            {
                let [offset] = arguments.as_slice() else {
                    return Err(unsupported_value(value));
                };
                let (segment, width) =
                    match (self.tables.builtin_name(*id), self.tables.target.family) {
                        (Some("__readgsqword"), TargetFamily::X86_64) => {
                            (", qword ptr gs:[", Prim::U64)
                        }
                        (Some("__readfsdword"), TargetFamily::X86) => {
                            (", dword ptr fs:[", Prim::U32)
                        }
                        _ => return Err(unsupported_value(value)),
                    };
                let offset = cast_integer(self.lower_value(offset)?, rust::Type::Prim(width));
                let temp = self.next_temp();
                let mut line = asm_out::Passthrough::new();
                line.text("mov ")
                    .operand(asm_out::Operand::new(0))
                    .text(segment)
                    .operand(asm_out::Operand::new(1))
                    .text("]");
                Expr::Block(Box::new(rust::Block {
                    stmts: vec![
                        Stmt::local(
                            rust::LocalOrigin::Synthetic,
                            temp.clone(),
                            false,
                            Some(rust::Type::Prim(width)),
                            None,
                        ),
                        Stmt::InlineAsm(rust::InlineAsm {
                            template: AsmTemplate::new().with(line),
                            operands: vec![
                                rust::AsmOperand::Out {
                                    reg: rust::AsmReg::Class("reg".into()),
                                    late: true,
                                    value: Expr::var(temp.as_str().into()),
                                },
                                rust::AsmOperand::In {
                                    reg: rust::AsmReg::Class("reg".into()),
                                    value: offset,
                                },
                            ],
                            options: vec![
                                rust::AsmOption::ReadOnly,
                                rust::AsmOption::NoStack,
                                rust::AsmOption::PreservesFlags,
                            ],
                            kind: rust::AsmKind::Statement,
                        }),
                    ],
                    tail: Some(Box::new(Expr::var(temp.as_str().into()))),
                }))
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if self.tables.builtin_name(*id) == Some("__debugbreak") => {
                if !arguments.is_empty() {
                    return Err(unsupported_value(value));
                }
                let instruction = match self.tables.target.family {
                    TargetFamily::X86 | TargetFamily::X86_64 => "int3",
                    TargetFamily::AArch64 => "brk #0xF000",
                    _ => return Err(unsupported_value(value)),
                };
                let mut line = asm_out::Passthrough::new();
                line.text(instruction);
                Expr::Block(Box::new(rust::Block {
                    stmts: vec![Stmt::InlineAsm(rust::InlineAsm {
                        template: AsmTemplate::new().with(line),
                        operands: Vec::new(),
                        options: vec![rust::AsmOption::NoStack, rust::AsmOption::PreservesFlags],
                        kind: rust::AsmKind::Statement,
                    })],
                    tail: None,
                }))
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if self.tables.builtin_name(*id) == Some("__fastfail") => {
                let [code] = arguments.as_slice() else {
                    return Err(unsupported_value(value));
                };
                let (instruction, register) = match self.tables.target.family {
                    TargetFamily::X86 | TargetFamily::X86_64 => ("int 0x29", "ecx"),
                    TargetFamily::AArch64 => ("brk #0xF003", "w0"),
                    _ => return Err(unsupported_value(value)),
                };
                let code = cast_integer(self.lower_value(code)?, rust::Type::Prim(Prim::U32));
                let mut line = asm_out::Passthrough::new();
                line.text(instruction);
                Expr::Block(Box::new(rust::Block {
                    stmts: vec![Stmt::InlineAsm(rust::InlineAsm {
                        template: AsmTemplate::new().with(line),
                        operands: vec![rust::AsmOperand::In {
                            reg: rust::AsmReg::Explicit(register.into()),
                            value: code,
                        }],
                        options: vec![
                            rust::AsmOption::NoReturn,
                            rust::AsmOption::NoMem,
                            rust::AsmOption::NoStack,
                        ],
                        kind: rust::AsmKind::Statement,
                    })],
                    tail: None,
                }))
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if matches!(
                self.tables.builtin_name(*id),
                Some(
                    "__builtin_alloca"
                        | "__builtin_alloca_uninitialized"
                        | "alloca"
                        | "_alloca"
                        | "__builtin_alloca_with_align"
                        | "__builtin_alloca_with_align_uninitialized"
                )
            ) =>
            {
                self.tables.require_std("alloca")?;
                let as_usize = |expr| cast_integer(expr, rust::Type::Prim(Prim::Usize));
                let layout = self.tables.alloca_layout;
                let usize_value = |value: u64| Expr::Value(rust::RustValue::Usize(value as usize));
                let (size, align) = match arguments.as_slice() {
                    [size] => {
                        let size = as_usize(self.lower_value(size)?);
                        let size = match layout.padding {
                            0 => size,
                            padding => Expr::Binary {
                                op: BinOp::Add,
                                lhs: Box::new(size),
                                rhs: Box::new(usize_value(padding)),
                            },
                        };
                        (size, usize_value(layout.alignment))
                    }
                    [size, bits] => (
                        as_usize(self.lower_value(size)?),
                        Expr::MethodCall {
                            recv: Box::new(Expr::Binary {
                                op: BinOp::Div,
                                lhs: Box::new(as_usize(self.lower_value(bits)?)),
                                rhs: Box::new(usize_value(8)),
                            }),
                            method: "max".into(),
                            args: vec![usize_value(layout.alignment)],
                            unsafe_: rust::Unsafe(false),
                        },
                    ),
                    _ => return Err(unsupported_value(value)),
                };
                self.uses_alloca = true;
                self.dependencies.alloca = true;
                Expr::cast(
                    Expr::Call {
                        func: Box::new(Expr::var("__slate_alloca::alloca".into())),
                        args: vec![size, align],
                        binding: CallBinding::Generated,
                        unsafe_: rust::Unsafe(false),
                    },
                    self.lower_value_type(value)?,
                )
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if matches!(
                self.tables.builtin_name(*id),
                Some("__builtin_extract_return_addr" | "__builtin_frob_return_addr")
            ) =>
            {
                let [address] = arguments.as_slice() else {
                    return Err(unsupported_value(value));
                };
                self.lower_value(address)?
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if self.tables.builtin_name(*id) == Some("__builtin_memcpy_inline") => {
                let [dst, src, size] = arguments.as_slice() else {
                    return Err(unsupported_value(value));
                };
                let bytes = |mutable, expr| {
                    Expr::cast(
                        expr,
                        rust::Type::Ptr {
                            mutable,
                            inner: Box::new(rust::Type::Prim(Prim::U8)),
                        },
                    )
                };
                unsafe_op(Expr::Call {
                    func: Box::new(Expr::var("core::ptr::copy_nonoverlapping".into())),
                    args: vec![
                        bytes(false, self.lower_value(src)?),
                        bytes(true, self.lower_value(dst)?),
                        cast_integer(self.lower_value(size)?, rust::Type::Prim(Prim::Usize)),
                    ],
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                })
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if matches!(
                self.tables.builtin_name(*id),
                Some("__builtin_setjmp" | "__builtin_longjmp")
            ) =>
            {
                self.dependencies.builtin_setjmp = true;
                let buffer_type = rust::Type::Custom("__slate_builtin_setjmp::Buffer".into());
                let slot = |buf| Expr::Unary {
                    op: rust::UnaryOp::Deref(rust::Pointee::Raw),
                    expr: Box::new(Expr::cast(
                        buf,
                        rust::Type::Ptr {
                            mutable: true,
                            inner: Box::new(rust::Type::Ptr {
                                mutable: true,
                                inner: Box::new(buffer_type.clone()),
                            }),
                        },
                    )),
                };
                let call = |function: &str, args| Expr::Call {
                    func: Box::new(Expr::var(
                        format!("__slate_builtin_setjmp::{function}").into(),
                    )),
                    args,
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(true),
                };
                match arguments.as_slice() {
                    [buf] => {
                        let env = self.next_temp();
                        self.hoisted.push(Stmt::local(
                            rust::LocalOrigin::Synthetic,
                            env.clone(),
                            true,
                            Some(buffer_type.clone()),
                            Some(zeroed()),
                        ));
                        let env_ptr = || Expr::AddrOf {
                            mutable: true,
                            expr: Box::new(Expr::var(env.as_str().into())),
                        };
                        Expr::Block(Box::new(rust::Block {
                            stmts: vec![Stmt::Assign {
                                target: slot(self.lower_value(buf)?),
                                value: env_ptr(),
                            }],
                            tail: Some(Box::new(Expr::cast(
                                call("_setjmp", vec![env_ptr()]),
                                self.lower_value_type(value)?,
                            ))),
                        }))
                    }
                    [buf, result] => unsafe_op(call(
                        "_longjmp",
                        vec![
                            slot(self.lower_value(buf)?),
                            Expr::cast(self.lower_value(result)?, rust::Type::Prim(Prim::I32)),
                        ],
                    )),
                    _ => return Err(unsupported_value(value)),
                }
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if self.tables.builtin_name(*id) == Some("__builtin_flt_rounds") => {
                if !arguments.is_empty() {
                    return Err(unsupported_value(value));
                }
                let returned = self.lower_type(&value.ty)?;
                self.call_c_bridge(
                    "__slate_fenv_flt_rounds".into(),
                    Vec::new(),
                    returned,
                    Vec::new(),
                    FunctionIdentity::Unknown,
                )
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if matches!(
                self.tables.builtin_name(*id),
                Some("__builtin_cpu_init" | "__builtin_cpu_supports")
            ) =>
            {
                self.lower_cpu_builtin(value, *id, arguments)?
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if self
                .tables
                .builtin_name(*id)
                .and_then(bit_count_method)
                .is_some() =>
            {
                let Some(method) = self.tables.builtin_name(*id).and_then(bit_count_method) else {
                    return Err(unsupported_value(value));
                };
                self.lower_bit_count(value, method, arguments)?
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if let Some((method, max_index)) =
                self.tables.builtin_name(*id).and_then(bit_scan_builtin) =>
            {
                self.lower_bit_scan(value, arguments, method, max_index)?
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if let Some(op) = self.tables.builtin_name(*id).and_then(carry_chain_op) => {
                self.lower_carry_chain(value, arguments, op)?
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if self.tables.builtin_name(*id).is_some_and(is_find_first_set) => {
                self.lower_find_first_set(value, arguments)?
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if let Some(function) =
                self.tables.builtin_name(*id).and_then(bitreverse_function) =>
            {
                let [operand] = arguments.as_slice() else {
                    return Err(unsupported_value(value));
                };
                Expr::Call {
                    func: Box::new(Expr::var(function.into())),
                    args: vec![self.lower_value(operand)?],
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                }
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if self.tables.builtin_name(*id) == Some("__builtin_aarch64_rbitl") => {
                let [operand] = arguments.as_slice() else {
                    return Err(unsupported_value(value));
                };
                Expr::MethodCall {
                    recv: Box::new(self.lower_value(operand)?),
                    method: "reverse_bits".into(),
                    args: Vec::new(),
                    unsafe_: rust::Unsafe(false),
                }
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if matches!(
                self.tables.builtin_name(*id),
                Some(
                    "__builtin_arm_rev16si2"
                        | "__builtin_aarch64_rev16"
                        | "__builtin_aarch64_rev16l"
                        | "__builtin_aarch64_rev16ll"
                )
            ) =>
            {
                let [operand] = arguments.as_slice() else {
                    return Err(unsupported_value(value));
                };
                let ty = self.lower_type(&value.ty)?;
                if matches!(ty, rust::Type::Prim(Prim::U64 | Prim::I64)) {
                    let mask =
                        Expr::Value(rust::RustValue::TypedUInt(0x00ff_00ff_00ff_00ff, Prim::U64));
                    let shift = Expr::Value(rust::RustValue::TypedUInt(8, Prim::U32));
                    let tmp_name = "__slate_rev16";
                    let tmp = Expr::var(tmp_name.into());
                    let bin = |op, lhs, rhs| Expr::Binary {
                        op,
                        lhs: Box::new(lhs),
                        rhs: Box::new(rhs),
                    };
                    let low = bin(
                        BinOp::Shl,
                        bin(BinOp::BitAnd, tmp.clone(), mask.clone()),
                        shift.clone(),
                    );
                    let high = bin(BinOp::BitAnd, bin(BinOp::Shr, tmp, shift), mask);
                    let combined = bin(BinOp::BitOr, low, high);
                    let tail = if ty == rust::Type::Prim(Prim::U64) {
                        combined
                    } else {
                        Expr::cast(combined, ty)
                    };
                    Expr::Block(Box::new(rust::Block {
                        stmts: vec![Stmt::local(
                            rust::LocalOrigin::Synthetic,
                            tmp_name,
                            false,
                            Some(rust::Type::Prim(Prim::U64)),
                            Some(Expr::cast(
                                self.lower_value(operand)?,
                                rust::Type::Prim(Prim::U64),
                            )),
                        )],
                        tail: Some(Box::new(tail)),
                    }))
                } else {
                    let swapped = Expr::MethodCall {
                        recv: Box::new(Expr::cast(self.lower_value(operand)?, ty)),
                        method: "swap_bytes".into(),
                        args: Vec::new(),
                        unsafe_: rust::Unsafe(false),
                    };
                    Expr::MethodCall {
                        recv: Box::new(swapped),
                        method: "rotate_right".into(),
                        args: vec![Expr::Value(rust::RustValue::TypedUInt(16, Prim::U32))],
                        unsafe_: rust::Unsafe(false),
                    }
                }
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if self.tables.builtin_name(*id).is_some_and(is_integer_abs) => {
                let [operand] = arguments.as_slice() else {
                    return Err(unsupported_value(value));
                };
                Expr::MethodCall {
                    recv: Box::new(self.lower_value(operand)?),
                    method: "wrapping_abs".into(),
                    args: Vec::new(),
                    unsafe_: rust::Unsafe(false),
                }
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if matches!(
                self.tables.builtin_name(*id),
                Some("__builtin_elementwise_add_sat" | "__builtin_elementwise_sub_sat")
            ) && (matches!(
                self.tables.resolve_type(&value.ty),
                ir::Type::Numeric(ir::NumericType::Integer { .. })
            ) || self.tables.vector_element(&value.ty).is_some()) =>
            {
                let method = match self.tables.builtin_name(*id) {
                    Some("__builtin_elementwise_add_sat") => "saturating_add",
                    _ => "saturating_sub",
                };
                self.lower_elementwise_saturating(value, method, arguments)?
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if self.tables.builtin_name(*id) == Some("__builtin_elementwise_abs") => {
                self.lower_elementwise_abs(value, arguments)?
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if self.tables.builtin_name(*id) == Some("__builtin_elementwise_bitreverse") => {
                self.lower_elementwise_bitreverse(value, arguments)?
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if self
                .tables
                .builtin_name(*id)
                .is_some_and(is_parity_or_clrsb) =>
            {
                let Some(builtin) = self.tables.builtin_name(*id) else {
                    return Err(unsupported_value(value));
                };
                self.lower_parity_or_clrsb(value, builtin, arguments)?
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if matches!(
                self.tables.builtin_name(*id),
                Some("__builtin_unreachable" | "__builtin_assume" | "__assume")
            ) =>
            {
                let (hint, args) = match (self.tables.builtin_name(*id), arguments.as_slice()) {
                    (Some("__builtin_unreachable"), []) => {
                        ("core::hint::unreachable_unchecked", Vec::new())
                    }
                    (_, [condition]) => (
                        "core::hint::assert_unchecked",
                        vec![self.lower_value(condition)?],
                    ),
                    _ => return Err(unsupported_value(value)),
                };
                unsafe_op(Expr::Call {
                    func: Box::new(Expr::var(hint.into())),
                    args,
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                })
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if self.tables.builtin_name(*id) == Some("__builtin_assume_aligned") => {
                let Some(pointer) = arguments.first() else {
                    return Err(unsupported_value(value));
                };
                let pointer = Expr::cast(self.lower_value(pointer)?, self.lower_value_type(value)?);
                self.then_evaluate(pointer, &arguments[1..])?
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if self.tables.builtin_name(*id) == Some("__builtin_arm_lane_check")
                && arguments.iter().all(effect_free_value) =>
            {
                Expr::Block(Box::default())
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if matches!(
                self.tables.builtin_name(*id),
                Some(
                    "__builtin_expect"
                        | "__builtin_expect_with_probability"
                        | "__builtin_unpredictable"
                        | "__builtin_prefetch"
                        | "__builtin_arm_prefetch"
                        | "__pld"
                        | "__pldir"
                        | "__pldx"
                )
            ) =>
            {
                match (self.tables.builtin_name(*id), arguments.first()) {
                    (
                        Some(
                            "__builtin_prefetch"
                            | "__builtin_arm_prefetch"
                            | "__pld"
                            | "__pldir"
                            | "__pldx",
                        ),
                        _,
                    ) => {
                        let stmts: Vec<Stmt> = arguments
                            .iter()
                            .filter(|arg| !effect_free_value(arg))
                            .map(|arg| {
                                Ok(Stmt::local(
                                    rust::LocalOrigin::Synthetic,
                                    "_",
                                    false,
                                    None,
                                    Some(self.lower_value(arg)?),
                                ))
                            })
                            .collect::<Result<Vec<_>>>()?;
                        Expr::Block(Box::new(rust::Block { stmts, tail: None }))
                    }
                    (_, Some(operand)) => {
                        let operand = self.lower_value(operand)?;
                        self.then_evaluate(operand, &arguments[1..])?
                    }
                    (_, None) => return Err(unsupported_value(value)),
                }
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if self.tables.intrinsics.contains_key(id) => {
                let label = self.tables.names[id].rust.clone();
                self.require_builtin_features(*id)?;
                self.lower_intrinsic(&label, self.tables.intrinsics[id], arguments, &value.ty)?
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if let Some(&intrinsic) = self.tables.sve_intrinsics.get(id) => {
                let label = self.tables.names[id].rust.clone();
                self.lower_sve_call(&label, intrinsic, arguments)?
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if let Some(&intrinsic) = self.tables.stdarch.get(id) => {
                let label = self.tables.names[id].rust.clone();
                let raw = self.take_arch_request(value.node.id);
                self.lower_stdarch_call(&label, intrinsic, arguments, &value.ty, raw)?
            }
            ValueKind::Intrinsic { name, arguments } if name == "slate.clear_padding" => {
                let [pointer] = arguments.as_slice() else {
                    return Err(unsupported_value(value));
                };
                self.lower_clear_padding(value, pointer)?
            }
            ValueKind::Intrinsic { name, arguments }
                if matches!(name.as_str(), "llvm.fshl" | "llvm.fshr")
                    && matches!(
                        self.tables.resolve_type(&value.ty),
                        ir::Type::Numeric(ir::NumericType::Integer {
                            bit_precise: true,
                            ..
                        })
                    ) =>
            {
                self.lower_bitint_funnel_shift(value, arguments, name == "llvm.fshl")?
            }
            ValueKind::Intrinsic { name, arguments }
                if let [left, right] = arguments.as_slice()
                    && let Some(wide) = self.tables.wide_int(&value.ty)
                    && let Some((signed, method)) = match name.as_str() {
                        "llvm.smax" => Some((true, "max")),
                        "llvm.smin" => Some((true, "min")),
                        "llvm.umax" => Some((false, "max")),
                        "llvm.umin" => Some((false, "min")),
                        _ => None,
                    }
                    && signed == wide.signed =>
            {
                Expr::MethodCall {
                    recv: Box::new(self.lower_value(left)?),
                    method: method.into(),
                    args: vec![self.lower_value(right)?],
                    unsafe_: rust::Unsafe(false),
                }
            }
            ValueKind::Intrinsic { name, arguments }
                if let [left, right] = arguments.as_slice()
                    && let Some(ir::NumericType::Integer {
                        signed: element_signed,
                        ..
                    }) = self.tables.vector_element(&value.ty)
                    && let Some((signed, helper)) = match name.as_str() {
                        "llvm.smax" => Some((true, "lanes_max")),
                        "llvm.smin" => Some((true, "lanes_min")),
                        "llvm.umax" => Some((false, "lanes_max")),
                        "llvm.umin" => Some((false, "lanes_min")),
                        _ => None,
                    }
                    && signed == element_signed
                    && vectors::is_slate_vector(&self.lower_type(&value.ty)?) =>
            {
                self.dependencies.slate_vector_ops = true;
                Expr::Call {
                    func: Box::new(Expr::var(format!("__slate_vector_ops::{helper}").into())),
                    args: vec![self.lower_value(left)?, self.lower_value(right)?],
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                }
            }
            ValueKind::Intrinsic { name, arguments } => {
                let intrinsic = intrinsics::named_intrinsic(self.tables.target.family, name)
                    .ok_or_else(|| unsupported_value(value))?;
                self.lower_intrinsic(name, intrinsic, arguments, &value.ty)?
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                signature:
                    signature @ ir::Type::Function {
                        parameters,
                        variadic: _,
                        convention: _,
                        ..
                    },
                arguments,
                ..
            } if self.tables.names.get(id).is_some_and(|name| {
                let unknown_extern = name.is_extern
                    && crate::function_identity::Known::from_symbol(
                        name.library.as_deref().unwrap_or(&name.rust),
                    )
                    .is_none();
                name.is_variadic
                    && (!name.is_extern || unknown_extern)
                    && (self.tables.function_type_passes_long_double(signature)
                        || unknown_extern
                            && arguments
                                .iter()
                                .skip(parameters.len())
                                .any(|argument| self.tables.bridges_long_double(&argument.ty)))
            }) =>
            {
                self.lower_long_double_variadic_direct_call(*id, signature, arguments, &value.ty)?
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                arguments,
                ..
            } if self.tables.names.get(id).is_some_and(|name| name.is_extern)
                && std::iter::once(&value.ty)
                    .chain(arguments.iter().map(|argument| &argument.ty))
                    .any(|ty| self.tables.bridges_long_double(ty)) =>
            {
                self.lower_long_double_bridge(&self.tables.names[id], arguments, &value.ty)?
            }
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                signature:
                    ir::Type::Function {
                        parameters,
                        variadic: _,
                        convention: _,
                        ..
                    },
                arguments,
                ..
            } if self
                .tables
                .names
                .get(id)
                .is_some_and(|name| name.is_variadic)
                && arguments
                    .iter()
                    .skip(parameters.len())
                    .any(|argument| self.tables.holds_long_double(&argument.ty)) =>
            {
                self.lower_long_double_variadic_trampoline(
                    &self.tables.names[id],
                    arguments,
                    parameters.len(),
                    &value.ty,
                )?
            }
            ValueKind::Call {
                callee: ir::Callee::Indirect(_),
                abi,
                ..
            } if abi.sse_regparm => {
                return Err(Construct::Value {
                    kind: "indirect call".into(),
                    ir: format!(
                        "-msseregparm float or double in XMM registers rustc cannot pass: {abi}"
                    ),
                }
                .into());
            }
            ValueKind::Call {
                callee: ir::Callee::Indirect(pointer),
                arguments,
                ..
            } if self.tables.function_type_passes_long_double(&pointer.ty)
                || (self.tables.is_variadic_function_pointer(&pointer.ty)
                    && arguments
                        .iter()
                        .any(|argument| self.tables.holds_long_double(&argument.ty))) =>
            {
                self.lower_long_double_indirect_call(pointer, arguments, &value.ty)?
            }
            ValueKind::Call {
                callee,
                arguments,
                signature,
                abi,
                ..
            } => {
                let discarded = self.discarded_call == Some(value.node.id);
                self.lower_call(callee, arguments, signature, abi, discarded)?
            }
            ValueKind::Aggregate { members, zero_fill } => {
                self.lower_aggregate(&value.ty, members, *zero_fill)?
            }
            _ => {
                return Err(unsupported_value(value));
            }
        })
    }

    pub(super) fn fill_aggregate(
        &mut self,
        ty: &ir::Type,
        members: &[ir::AggregateMember],
        base: &Expr,
        in_place: bool,
        stmts: &mut Vec<Stmt>,
    ) -> Result<()> {
        let unsupported = || {
            Failure::from(Construct::Value {
                kind: "Aggregate".into(),
                ir: ty.to_string(),
            })
        };
        let fields = self.tables.record_fields(ty);
        let resolved = self.tables.resolve_type(ty);
        let field_name = |index: usize| {
            fields
                .and_then(|fields| fields.get(index))
                .map(|field| field_name(field, index))
                .ok_or_else(unsupported)
        };
        let erased: BTreeSet<usize> = match resolved {
            ir::Type::Defined(id) => self
                .dependencies
                .erased_fields
                .range((id.0, 0)..=(id.0, usize::MAX))
                .map(|&(_, index)| index)
                .collect(),
            _ => BTreeSet::new(),
        };
        for member in members {
            let address_leaf =
                self.address_image_fill && self.tables.is_address_integer(&member.value);
            if address_leaf
                && (matches!(member.target, ir::AggregateTarget::Range { .. })
                    || matches!(member.target, ir::AggregateTarget::Field(index)
                        if self.tables.bit_unit_of(ty, index).is_some() || erased.contains(&index)))
            {
                return Err(unsupported());
            }
            if let ir::AggregateTarget::Field(index) = member.target
                && let Some(unit) = self.tables.bit_unit_of(ty, index)
            {
                let setter = Stmt::Expr(Expr::MethodCall {
                    recv: Box::new(Expr::Field {
                        base: Box::new(base.clone()),
                        field: bit_unit_name(unit),
                        union: rust::UnsafeCmp(self.tables.is_union(ty)),
                    }),
                    method: format!("__set_{}", field_name(index)?),
                    args: vec![self.lower_value(&member.value)?],
                    unsafe_: rust::Unsafe(false),
                });
                stmts.push(setter);
                continue;
            }
            if let ir::AggregateTarget::Field(index) = member.target
                && erased.contains(&index)
            {
                let member_ty = self.lower_type(&member.value.ty)?;
                stmts.push(Stmt::Expr(Expr::MethodCall {
                    recv: Box::new(Expr::cast(
                        Expr::AddrOf {
                            mutable: true,
                            expr: Box::new(Expr::Field {
                                base: Box::new(base.clone()),
                                field: field_name(index)?,
                                union: rust::UnsafeCmp(false),
                            }),
                        },
                        rust::Type::Ptr {
                            mutable: true,
                            inner: Box::new(member_ty),
                        },
                    )),
                    method: "write_unaligned".into(),
                    args: vec![self.lower_value(&member.value)?],
                    unsafe_: rust::Unsafe(true),
                }));
                continue;
            }
            let place = match member.target {
                ir::AggregateTarget::Field(index) => Expr::Field {
                    base: Box::new(base.clone()),
                    field: field_name(index)?,
                    union: rust::UnsafeCmp(false),
                },
                ir::AggregateTarget::Index(index) => Expr::Index {
                    base: Box::new(base.clone()),
                    index: Box::new(Expr::Value(rust::RustValue::U128(index.into()))),
                },
                ir::AggregateTarget::Range { start, end } => {
                    let element = self.next_temp();
                    let index = self.next_temp();
                    let position = || Expr::var(index.as_str().into());
                    let element_type = self.lower_type(&member.value.ty)?;
                    stmts.extend([
                        Stmt::local(
                            rust::LocalOrigin::Synthetic,
                            element.clone(),
                            false,
                            Some(element_type),
                            Some(self.lower_value(&member.value)?),
                        ),
                        Stmt::local(
                            rust::LocalOrigin::Synthetic,
                            index.clone(),
                            true,
                            Some(rust::Type::Prim(Prim::Usize)),
                            Some(Expr::Value(rust::RustValue::U128(start.into()))),
                        ),
                        Stmt::While {
                            label: None,
                            cond: Expr::Binary {
                                op: BinOp::Le,
                                lhs: Box::new(position()),
                                rhs: Box::new(Expr::Value(rust::RustValue::U128(end.into()))),
                            },
                            body: rust::Block {
                                stmts: vec![
                                    Stmt::Assign {
                                        target: Expr::Index {
                                            base: Box::new(base.clone()),
                                            index: Box::new(position()),
                                        },
                                        value: Expr::var(element.as_str().into()),
                                    },
                                    Stmt::CompoundAssign {
                                        target: position(),
                                        op: BinOp::Add,
                                        value: Expr::Value(rust::RustValue::U128(1)),
                                    },
                                ],
                                tail: None,
                            },
                        },
                    ]);
                    continue;
                }
            };
            if in_place
                && let ValueKind::Aggregate { members: inner, .. } = &member.value.node.value
                && !matches!(
                    self.tables.resolve_type(&member.value.ty),
                    ir::Type::Vector { .. }
                )
            {
                self.fill_aggregate(&member.value.ty, inner, &place, true, stmts)?;
                continue;
            }
            if address_leaf {
                stmts.push(self.address_integer_write(place, &member.value)?);
                continue;
            }
            stmts.push(Stmt::Assign {
                target: place,
                value: self.lower_value(&member.value)?,
            });
        }
        Ok(())
    }

    fn zero_base_preserves_bytes(&self, ty: &ir::Type, members: &[ir::AggregateMember]) -> bool {
        let tables = self.tables;
        let (ir::Type::Defined(id), Some(fields)) =
            (tables.resolve_type(ty), tables.record_fields(ty))
        else {
            return false;
        };
        let initialized = |index: usize| {
            members.iter().any(
                |member| matches!(member.target, ir::AggregateTarget::Field(field) if field == index),
            )
        };
        !members.is_empty()
            && members.len() < fields.len()
            && !tables.stdio.file_records.contains(id)
            && self.support_record_path(*id).is_none()
            && !tables.is_union(ty)
            && !tables.has_bit_fields(ty)
            && !tables.has_padding(ty)
            && (!tables.named_c_types || tables.padding_is_portable(ty))
            && fields
                .iter()
                .enumerate()
                .all(|(index, field)| initialized(index) || !tables.contains_padding(&field.ty))
    }

    fn zero_padded_array(
        &mut self,
        ty: &ir::Type,
        members: &[ir::AggregateMember],
    ) -> Result<Option<Expr>> {
        let ir::Type::Array {
            element,
            length: Some(length @ 1..),
        } = ty
        else {
            return Ok(None);
        };
        let all_zero = members.iter().all(|member| {
            slate_analysis::nonnegative_integer_constant(&member.value) == Some(0)
                && !self.tables.macro_values.contains_key(&member.value.node.id)
        });
        if members.is_empty()
            || !members
                .iter()
                .all(|member| matches!(member.target, ir::AggregateTarget::Index(_)))
            || !(all_zero || *length <= MAX_ZERO_PADDED_ELEMENTS)
        {
            return Ok(None);
        }
        let zero = match self.lower_type(element)? {
            rust::Type::Prim(Prim::Bool) => Expr::Value(rust::RustValue::Bool(false)),
            rust::Type::Prim(Prim::F32) => Expr::HexFloat("0.0f32".into()),
            rust::Type::Prim(Prim::F64) => Expr::HexFloat("0.0f64".into()),
            ty @ rust::Type::Prim(_) => Expr::cast(Expr::Value(rust::RustValue::I64(0)), ty),
            ty @ rust::Type::Ptr { .. } => optional::null_pointer(&ty),
            _ => return Ok(None),
        };
        if all_zero {
            return Ok(Some(Expr::ArrayRepeat {
                elem: Box::new(zero),
                len: *length as usize,
            }));
        }
        let mut members = members.iter().peekable();
        (0..*length)
            .map(|index| {
                match members.next_if(|member| member.target == ir::AggregateTarget::Index(index)) {
                    Some(member) => self.lower_value(&member.value),
                    None => Ok(zero.clone()),
                }
            })
            .collect::<Result<_>>()
            .map(|elements| Some(Expr::ArrayLit(elements)))
    }

    pub(super) fn lower_aggregate(
        &mut self,
        ty: &ir::Type,
        members: &[ir::AggregateMember],
        zero_fill: bool,
    ) -> Result<Expr> {
        self.lower_aggregate_into(ty, members, zero_fill, None)
    }

    fn lower_member(&mut self, value: &ir::Value, unobserved: bool) -> Result<Expr> {
        self.padding_unobserved =
            unobserved && matches!(value.node.value, ValueKind::Aggregate { .. });
        let lowered = self.lower_value(value);
        self.padding_unobserved = false;
        lowered
    }

    pub(super) fn lower_aggregate_into(
        &mut self,
        ty: &ir::Type,
        members: &[ir::AggregateMember],
        zero_fill: bool,
        storage: Option<rust::Type>,
    ) -> Result<Expr> {
        let unobserved = std::mem::take(&mut self.padding_unobserved);
        let unsupported = || {
            Failure::from(Construct::Value {
                kind: "Aggregate".into(),
                ir: ty.to_string(),
            })
        };
        if let ir::Type::Vector {
            element,
            lanes,
            scalable: _,
            ..
        } = self.tables.resolve_type(ty)
        {
            let vector = self.lower_type(ty)?;
            let array = ir::Type::Array {
                element: Box::new(ir::Type::Numeric(*element)),
                length: Some((*lanes).into()),
            };
            return Ok(Expr::Call {
                func: Box::new(vectors::vector_constructor(&vector, "from_array")),
                args: vec![self.lower_aggregate(&array, members, zero_fill)?],
                binding: CallBinding::Generated,
                unsafe_: rust::Unsafe(false),
            });
        }
        let lowered_ty = self.lower_type(ty)?;
        let forced_storage = storage.is_some();
        let lowered_ty = storage.unwrap_or(lowered_ty);
        let fields = self.tables.record_fields(ty);
        let resolved = self.tables.resolve_type(ty);
        if fields.is_none()
            && !matches!(resolved, ir::Type::Array { .. })
            && !(zero_fill && members.is_empty())
        {
            return Err(unsupported());
        }
        let field_name = |index: usize| {
            fields
                .and_then(|fields| fields.get(index))
                .map(|field| field_name(field, index))
                .ok_or_else(unsupported)
        };
        let erased: BTreeSet<usize> = match resolved {
            ir::Type::Defined(id) => self
                .dependencies
                .erased_fields
                .range((id.0, 0)..=(id.0, usize::MAX))
                .map(|&(_, index)| index)
                .collect(),
            _ => BTreeSet::new(),
        };
        let complete = erased.is_empty() && !forced_storage && !zero_fill && (unobserved || !self.tables.has_padding(ty)) && fields.is_none_or(|fields| fields.len() == members.len()) && !self.tables.is_union(ty) && !self.tables.has_bit_fields(ty) && members.iter().enumerate().all(|(position, member)| {
            matches!(
                (&member.target, fields),
                (ir::AggregateTarget::Field(index), Some(_)) if *index == position
            ) || matches!(
                (&member.target, resolved),
                (ir::AggregateTarget::Index(index), ir::Type::Array { .. }) if *index == position as u64
            )
        });
        if complete {
            let values = members
                .iter()
                .map(|member| self.lower_member(&member.value, unobserved))
                .collect::<Result<Vec<_>>>()?;
            return Ok(match (&lowered_ty, fields) {
                (rust::Type::Custom(name), Some(_)) => {
                    let mut fields: Vec<(String, Expr)> = (0..values.len())
                        .map(field_name)
                        .collect::<Result<Vec<_>>>()?
                        .into_iter()
                        .zip(values)
                        .collect();
                    if let ir::Type::Defined(id) = resolved
                        && let Some(Record::Built(record)) = self.dependencies.records.get(&id.0)
                    {
                        let padding = record
                            .fields
                            .iter()
                            .filter(|field| {
                                !fields.iter().any(|(name, _)| name == field.name.as_str())
                            })
                            .map(|field| {
                                Ok((
                                    field.name.as_str().to_string(),
                                    field.zero.clone().ok_or_else(unsupported)?,
                                ))
                            })
                            .collect::<Result<Vec<_>>>()?;
                        fields.extend(padding);
                    }
                    Expr::StructLit {
                        name: name.clone(),
                        fields,
                        base: None,
                    }
                }
                _ => Expr::ArrayLit(values),
            });
        }
        if zero_fill && erased.is_empty() && !forced_storage {
            if let rust::Type::Custom(name) = &lowered_ty
                && !self.tables.is_union(ty)
                && (unobserved || self.zero_base_preserves_bytes(ty, members))
                && members
                    .iter()
                    .all(|member| matches!(member.target, ir::AggregateTarget::Field(_)))
                && let Some(base) = self.zero_of(ty, &lowered_ty)
            {
                let complete = fields.is_some_and(|fields| fields.len() == members.len());
                let fields = members
                    .iter()
                    .map(|member| match member.target {
                        ir::AggregateTarget::Field(index) => Ok((
                            field_name(index)?,
                            self.lower_member(&member.value, unobserved)?,
                        )),
                        ir::AggregateTarget::Index(_) | ir::AggregateTarget::Range { .. } => {
                            Err(unsupported())
                        }
                    })
                    .collect::<Result<_>>()?;
                return Ok(Expr::StructLit {
                    name: name.clone(),
                    fields,
                    base: (!complete).then(|| Box::new(base)),
                });
            }
            if let rust::Type::Custom(name) = &lowered_ty
                && self.zero_base_preserves_bytes(ty, members)
            {
                let fields = members
                    .iter()
                    .map(|member| match member.target {
                        ir::AggregateTarget::Field(index) => {
                            Ok((field_name(index)?, self.lower_value(&member.value)?))
                        }
                        ir::AggregateTarget::Index(_) | ir::AggregateTarget::Range { .. } => {
                            Err(unsupported())
                        }
                    })
                    .collect::<Result<_>>()?;
                return Ok(Expr::StructLit {
                    name: name.clone(),
                    fields,
                    base: Some(Box::new(zeroed())),
                });
            }
            if let Some(literal) = self.zero_padded_array(resolved, members)? {
                return Ok(literal);
            }
        }
        if erased.is_empty()
            && !forced_storage
            && let (rust::Type::Custom(name), [member]) = (&lowered_ty, members)
            && let ir::AggregateTarget::Field(index) = member.target
            && self.tables.union_field_fills_every_byte(ty, index)
        {
            return Ok(Expr::StructLit {
                name: name.clone(),
                fields: vec![(field_name(index)?, self.lower_value(&member.value)?)],
                base: None,
            });
        }
        let target = self.next_temp();
        let mut stmts = vec![Stmt::local(
            rust::LocalOrigin::Synthetic,
            target.clone(),
            true,
            Some(lowered_ty),
            Some(zeroed()),
        )];
        self.fill_aggregate(
            ty,
            members,
            &Expr::var(target.as_str().into()),
            false,
            &mut stmts,
        )?;
        Ok(Expr::Block(Box::new(rust::Block {
            stmts,
            tail: Some(Box::new(Expr::var(target.as_str().into()))),
        })))
    }

    fn environment_float_suffix(&self, ty: &ir::Type) -> Option<&'static str> {
        match self.tables.resolve_type(ty) {
            ir::Type::Numeric(ir::NumericType::Float(ir::FloatType::F32)) => Some("f32"),
            ir::Type::Numeric(ir::NumericType::Float(ir::FloatType::F64)) => Some("f64"),
            _ => None,
        }
    }

    fn has_hardware_fma(&self) -> bool {
        match self.tables.target.family {
            TargetFamily::AArch64 => true,
            TargetFamily::X86 | TargetFamily::X86_64 => {
                self.target_features.contains(&"fma") || self.target_features.contains(&"avx512f")
            }
            TargetFamily::Arm32 => self.target_features.contains(&"vfp4"),
        }
    }

    fn contractible_fma_kind(&mut self, ty: &ir::Type) -> Result<Option<bool>> {
        if !self.tables.runtime.has_std() || !self.has_hardware_fma() {
            return Ok(None);
        }
        let rust_ty = self.lower_type(ty)?;
        let fp16 = self.target_features.contains(&"fp16");
        let supported_prim =
            |prim: Prim| matches!(prim, Prim::F32 | Prim::F64) || (prim == Prim::F16 && fp16);
        if let rust::Type::Prim(prim) = rust_ty {
            return Ok(supported_prim(prim).then_some(false));
        }
        if !vectors::is_slate_vector(&rust_ty)
            && let Some((rust::Type::Prim(prim), _)) = intrinsics::simd_parts(&rust_ty)
        {
            return Ok(supported_prim(*prim).then_some(true));
        }
        Ok(None)
    }

    fn lower_contracted_arith(
        &mut self,
        op: ir::ArithOp,
        left: &ir::Value,
        right: &ir::Value,
        ty: &ir::Type,
    ) -> Result<Option<Expr>> {
        let Some(is_simd) = self.contractible_fma_kind(ty)? else {
            return Ok(None);
        };
        let (a_val, b_val, c_val, negate_a, negate_c, c_first) =
            if let Some((a, b, neg_mul)) = peel_contractible_mul(left) {
                (a, b, right, neg_mul, op == ir::ArithOp::Sub, false)
            } else if let Some((a, b, neg_mul)) = peel_contractible_mul(right) {
                (a, b, left, (op == ir::ArithOp::Sub) ^ neg_mul, false, true)
            } else {
                return Ok(None);
            };
        let pure = is_trivially_pure(a_val) && is_trivially_pure(b_val) && is_trivially_pure(c_val);
        let mut stmts = Vec::new();
        let (mut a, b, mut c) = if pure {
            (
                self.lower_value(a_val)?,
                self.lower_value(b_val)?,
                self.lower_value(c_val)?,
            )
        } else if c_first {
            let c_expr = self.lower_value(c_val)?;
            let c_var = self.bind_temp(&mut stmts, c_expr);
            let a_expr = self.lower_value(a_val)?;
            let a_var = self.bind_temp(&mut stmts, a_expr);
            let b_expr = self.lower_value(b_val)?;
            let b_var = self.bind_temp(&mut stmts, b_expr);
            (a_var, b_var, c_var)
        } else {
            let a_expr = self.lower_value(a_val)?;
            let a_var = self.bind_temp(&mut stmts, a_expr);
            let b_expr = self.lower_value(b_val)?;
            let b_var = self.bind_temp(&mut stmts, b_expr);
            let c_expr = self.lower_value(c_val)?;
            let c_var = self.bind_temp(&mut stmts, c_expr);
            (a_var, b_var, c_var)
        };
        if negate_a {
            a = Expr::Unary {
                op: rust::UnaryOp::Neg,
                expr: Box::new(a),
            };
        }
        if negate_c {
            c = Expr::Unary {
                op: rust::UnaryOp::Neg,
                expr: Box::new(c),
            };
        }
        let call = if is_simd {
            Expr::Call {
                func: Box::new(Expr::var("std::simd::StdFloat::mul_add".into())),
                args: vec![a, b, c],
                binding: CallBinding::Generated,
                unsafe_: rust::Unsafe(false),
            }
        } else {
            Expr::MethodCall {
                recv: Box::new(a),
                method: "mul_add".into(),
                args: vec![b, c],
                unsafe_: rust::Unsafe(false),
            }
        };
        Ok(Some(if stmts.is_empty() {
            call
        } else {
            with_temps(stmts, call)
        }))
    }

    fn lower_environment_arith(
        &mut self,
        op: ir::ArithOp,
        left: &ir::Value,
        right: &ir::Value,
        ty: &ir::Type,
    ) -> Result<Option<Expr>> {
        let Some(suffix) = self.environment_float_suffix(ty) else {
            return Ok(None);
        };
        let name = match op {
            ir::ArithOp::Add => "add",
            ir::ArithOp::Sub => "sub",
            ir::ArithOp::Mul => "mul",
            ir::ArithOp::Div => "div",
            _ => return Ok(None),
        };
        let float = self.lower_type(ty)?;
        let args = vec![self.lower_value(left)?, self.lower_value(right)?];
        Ok(Some(self.call_c_bridge(
            format!("__slate_fenv_{name}_{suffix}"),
            vec![float.clone(), float.clone()],
            float,
            args,
            FunctionIdentity::Unknown,
        )))
    }

    fn lower_environment_int_to_float(
        &mut self,
        operand: &ir::Value,
        to: &ir::Type,
    ) -> Result<Option<Expr>> {
        let ir::Type::Numeric(ir::NumericType::Integer {
            width,
            signed,
            bit_precise: false,
        }) = *self.tables.resolve_type(&operand.ty)
        else {
            return Ok(None);
        };
        let Some(suffix) = self.environment_float_suffix(to) else {
            return Ok(None);
        };
        let (source, prim) = if signed || width == 128 {
            ("i64", Prim::I64)
        } else {
            ("u64", Prim::U64)
        };
        let shim = format!("__slate_fenv_{source}_to_{suffix}");
        let float = self.lower_type(to)?;
        let lowered = self.lower_value(operand)?;
        if width == 128 {
            self.declare_c_bridge(
                shim.clone(),
                vec![rust::Type::Prim(prim)],
                float,
                FunctionIdentity::Unknown,
            );
            self.dependencies.rounding = true;
            let sign = if signed { "i" } else { "u" };
            return Ok(Some(Expr::Call {
                func: Box::new(Expr::var(
                    format!("__slate_rounding::{sign}128_to_{suffix}").into(),
                )),
                args: vec![lowered, Expr::var(shim.into())],
                binding: CallBinding::Generated,
                unsafe_: rust::Unsafe(false),
            }));
        }
        let args = vec![Expr::cast(lowered, rust::Type::Prim(prim))];
        Ok(Some(self.call_c_bridge(
            shim,
            vec![rust::Type::Prim(prim)],
            float,
            args,
            FunctionIdentity::Unknown,
        )))
    }

    fn peel_resize<'v>(&self, operand: &'v ir::Value, value: &ir::Value) -> &'v ir::Value {
        let plain = |ty: &ir::Type| {
            matches!(
                self.tables.resolve_type(ty),
                ir::Type::Numeric(ir::NumericType::Integer { .. })
            ) && odd_width(self.tables.resolve_type(ty)).is_none()
                && self.tables.wide_int(ty).is_none()
        };
        match &operand.node.value {
            ValueKind::Convert {
                kind: ir::ConversionKind::Widen | ir::ConversionKind::Truncate,
                operand: inner,
                ..
            } if plain(&inner.ty)
                && plain(&operand.ty)
                && plain(&value.ty)
                && !self.tables.macro_values.contains_key(&operand.node.id) =>
            {
                inner
            }
            _ => operand,
        }
    }

    fn peel_widening_to_named<'v>(
        &self,
        mut operand: &'v ir::Value,
        target: &rust::Type,
    ) -> &'v ir::Value {
        if !matches!(target, rust::Type::Prim(Prim::Named(_))) {
            return operand;
        }
        while let ValueKind::Convert {
            kind: ir::ConversionKind::Widen,
            operand: inner,
            ..
        } = &operand.node.value
            && matches!(
                self.tables.resolve_type(&inner.ty),
                ir::Type::Numeric(ir::NumericType::Integer { .. })
            )
            && odd_width(self.tables.resolve_type(&inner.ty)).is_none()
            && self.tables.wide_int(&inner.ty).is_none()
        {
            operand = inner;
        }
        operand
    }

    pub(super) fn narrow_integer(&mut self, expr: Expr, ty: &ir::Type) -> Result<Expr> {
        let Some((width, signed, container)) = odd_width(self.tables.resolve_type(ty)) else {
            return Ok(Expr::cast(expr, self.lower_type(ty)?));
        };
        let contained = Box::new(Expr::cast(expr, rust::Type::Prim(container)));
        Ok(if signed {
            let shift = Box::new(Expr::Value(rust::RustValue::I64(i64::from(
                prim_width(container) - width,
            ))));
            Expr::Binary {
                op: BinOp::Shr,
                lhs: Box::new(Expr::Binary {
                    op: BinOp::Shl,
                    lhs: contained,
                    rhs: shift.clone(),
                }),
                rhs: shift,
            }
        } else {
            Expr::Binary {
                op: BinOp::BitAnd,
                lhs: contained,
                rhs: Box::new(Expr::cast(
                    Expr::Value(rust::RustValue::U128((1u128 << width) - 1)),
                    rust::Type::Prim(container),
                )),
            }
        })
    }

    fn spell_literal(&self, value: &ir::Value, literal: Expr) -> Expr {
        let spellings = &self.tables.module.literal_spellings;
        let Some(spelling) = spellings.get(&value.node.id) else {
            return literal;
        };
        if let ValueKind::Constant(Number::FloatBits(bits)) = value.node.value {
            return exponent_literal(spelling, &value.ty, bits).unwrap_or(literal);
        }
        let Expr::Cast { expr, ty, .. } = &literal else {
            return literal;
        };
        let spelled = match (&**expr, literal_radix(spellings, value)) {
            (Expr::Value(rust::RustValue::U128(number)), Some(radix)) => {
                Expr::Value(rust::RustValue::Radix(*number, radix))
            }
            (Expr::Value(rust::RustValue::I128(number)), Some(radix)) if *number < 0 => {
                Expr::Unary {
                    op: rust::UnaryOp::Neg,
                    expr: Box::new(Expr::Value(rust::RustValue::Radix(
                        number.unsigned_abs(),
                        radix,
                    ))),
                }
            }
            (Expr::Value(rust::RustValue::U128(number)), None)
                if matches!(
                    spelling.kind,
                    ir::LiteralKind::Character(Encoding::Plain | Encoding::Utf8)
                ) =>
            {
                match u8::try_from(*number) {
                    Ok(byte) if byte.is_ascii() => {
                        let byte = Expr::Value(rust::RustValue::Byte(byte));
                        if *ty == rust::Type::Prim(Prim::U8) {
                            return byte;
                        }
                        byte
                    }
                    _ => return literal,
                }
            }
            _ => return literal,
        };
        Expr::cast(spelled, ty.clone())
    }

    pub(super) fn lower_number(&mut self, number: &Number, ty: &ir::Type) -> Result<Expr> {
        if let Some(wide) = self.tables.wide_int(ty) {
            return self.wide_int_constant(wide, number);
        }
        let value = match number {
            Number::Bool(value) => rust::RustValue::Bool(*value),
            Number::Integer(value) => rust::RustValue::U128(
                value
                    .to_string()
                    .parse()
                    .map_err(|_| unsupported_constant(number))?,
            ),
            Number::SignedInteger(value) => rust::RustValue::I128(
                value
                    .to_string()
                    .parse()
                    .map_err(|_| unsupported_constant(number))?,
            ),
            Number::FloatBits(bits) => {
                let (literal, finite, infinite, name) = match ty {
                    ir::Type::Numeric(ir::NumericType::Float(ir::FloatType::BF16)) => {
                        return Ok(bfloat16::bf16_from_bits(*bits as u16));
                    }
                    ir::Type::Numeric(ir::NumericType::Float(ir::FloatType::F16)) => {
                        self.lower_type(ty)?;
                        apfloat_literal::<Half>(*bits, "f16")
                    }
                    ir::Type::Numeric(ir::NumericType::Float(ir::FloatType::F128)) => {
                        self.lower_type(ty)?;
                        apfloat_literal::<Quad>(*bits, "f128")
                    }
                    ir::Type::Numeric(ir::NumericType::Float(ir::FloatType::F32)) => {
                        let value = f32::from_bits(*bits as u32);
                        (
                            format!("{value:?}"),
                            value.is_finite(),
                            value.is_infinite(),
                            "f32",
                        )
                    }
                    ir::Type::Numeric(ir::NumericType::Float(ir::FloatType::F64)) => {
                        let value = f64::from_bits(*bits as u64);
                        (
                            format!("{value:?}"),
                            value.is_finite(),
                            value.is_infinite(),
                            "f64",
                        )
                    }
                    ir::Type::Numeric(ir::NumericType::Float(ir::FloatType::F80)) => {
                        self.lower_type(ty)?;
                        return Ok(long_double_literal(*bits));
                    }
                    _ => return Err(unsupported_constant(number)),
                };
                if infinite {
                    let constant = if literal.starts_with('-') {
                        "NEG_INFINITY"
                    } else {
                        "INFINITY"
                    };
                    return Ok(Expr::var(format!("{name}::{constant}").into()));
                }
                if !finite {
                    return Ok(Expr::HexFloat(format!("{name}::from_bits({bits:#x})")));
                }
                return Ok(match literal.strip_prefix('-') {
                    Some(magnitude) => Expr::Unary {
                        op: rust::UnaryOp::Neg,
                        expr: Box::new(Expr::HexFloat(format!("{magnitude}{name}"))),
                    },
                    None => Expr::HexFloat(format!("{literal}{name}")),
                });
            }
            _ => return Err(unsupported_constant(number)),
        };
        let ty = self.lower_type(ty)?;
        if matches!(value, rust::RustValue::Bool(_)) && ty == rust::Type::Prim(rust::Prim::Bool) {
            return Ok(Expr::Value(value));
        }
        Ok(Expr::cast(Expr::Value(value), ty))
    }
}

pub(super) fn literal_radix(
    spellings: &ir::LiteralSpellings,
    value: &ir::Value,
) -> Option<rust::IntRadix> {
    let spelling = spellings.get(&value.node.id)?;
    let ir::LiteralKind::Integer { radix, .. } = spelling.kind else {
        return None;
    };
    let digits = spelling.integer_digit_count();
    match radix {
        Radix::Hex => Some(rust::IntRadix::Hex { digits }),
        Radix::Octal => Some(rust::IntRadix::Octal { digits }),
        Radix::Binary => Some(rust::IntRadix::Binary { digits }),
        Radix::Decimal => None,
    }
}

fn exponent_literal(spelling: &ir::LiteralSpelling, ty: &ir::Type, bits: u128) -> Option<Expr> {
    let digits = spelling
        .text
        .trim_end_matches(|c: char| c.is_ascii_alphabetic())
        .replace('\'', "")
        .to_ascii_lowercase();
    let (mantissa, exponent) = digits.split_once('e')?;
    let (whole, fraction) = mantissa.split_once('.').unwrap_or((mantissa, ""));
    let whole = if whole.is_empty() { "0" } else { whole };
    let mantissa = match fraction {
        "" => whole.to_owned(),
        fraction => format!("{whole}.{fraction}"),
    };
    let text = format!("{mantissa}e{}", exponent.trim_start_matches('+'));
    let (finite, parsed, name) = match ty {
        ir::Type::Numeric(ir::NumericType::Float(ir::FloatType::F32)) => {
            let value = text.parse::<f32>().ok()?;
            (value.is_finite(), u128::from(value.to_bits()), "f32")
        }
        ir::Type::Numeric(ir::NumericType::Float(ir::FloatType::F64)) => {
            let value = text.parse::<f64>().ok()?;
            (value.is_finite(), u128::from(value.to_bits()), "f64")
        }
        _ => return None,
    };
    (finite && parsed == bits).then(|| Expr::HexFloat(format!("{text}{name}")))
}

pub(super) fn unsupported_value(value: &ir::Value) -> Failure {
    Construct::Value {
        kind: variant_name(&value.node.value),
        ir: value.display(false).to_string(),
    }
    .into()
}

fn apfloat_literal<F: Float>(bits: u128, name: &'static str) -> (String, bool, bool, &'static str) {
    let value = F::from_bits(bits);
    let literal = value.to_string();
    let exact = literal
        .parse::<F>()
        .is_ok_and(|parsed| parsed.to_bits() == bits);
    (
        literal,
        value.is_finite() && exact,
        value.is_infinite(),
        name,
    )
}

pub(super) fn unsupported_constant(number: &Number) -> Failure {
    Construct::Value {
        kind: "Constant".into(),
        ir: format!("{number:?}"),
    }
    .into()
}

impl FunctionLowerer<'_, '_> {
    pub(super) fn integer_width(&self, ty: &ir::Type) -> Option<rust::IntegerWidth> {
        match *self.tables.resolve_type(ty) {
            ir::Type::Numeric(ir::NumericType::Integer {
                width: bits @ (8 | 16 | 32 | 64 | 128),
                signed,
                bit_precise: false,
            }) => Some(rust::IntegerWidth { bits, signed }),
            _ => None,
        }
    }

    fn implicit_integer(
        &self,
        operand: &ir::Value,
        value: &ir::Value,
    ) -> Option<rust::ImplicitConversion> {
        Some(rust::ImplicitConversion::Integer {
            from: self.integer_width(&operand.ty)?,
            to: self.integer_width(&value.ty)?,
            pointer_bits: self.tables.target.pointer_width,
        })
    }

    fn opaque_null_operand<'v>(
        &self,
        left: &'v ir::Value,
        right: &'v ir::Value,
    ) -> Option<&'v ir::Value> {
        if !self.tables.module.null_pointer_is_valid {
            return None;
        }
        let pointer = match (&left.node.value, &right.node.value) {
            (_, ValueKind::Null) => left,
            (ValueKind::Null, _) => right,
            _ => return None,
        };
        match self.tables.resolve_type(&pointer.ty) {
            ir::Type::Pointer {
                pointee, space: _, ..
            } if !matches!(self.tables.resolve_type(pointee), ir::Type::Function { .. }) => {
                Some(pointer)
            }
            _ => None,
        }
    }

    fn aapcs_va_align16(&self, ty: &ir::Type) -> bool {
        match self.tables.resolve_type(ty) {
            ir::Type::Numeric(ir::NumericType::Integer { width, .. }) => *width > 64,
            ir::Type::Numeric(ir::NumericType::Float(ir::FloatType::F128)) => true,
            ir::Type::Vector { element, lanes, .. } => {
                let elem_bits = match element {
                    ir::NumericType::Integer { width, .. } => *width,
                    ir::NumericType::Float(float) => match float {
                        ir::FloatType::F16 | ir::FloatType::BF16 => 16,
                        ir::FloatType::F32 | ir::FloatType::D32 => 32,
                        ir::FloatType::F64 | ir::FloatType::D64 => 64,
                        ir::FloatType::F80 => 80,
                        ir::FloatType::F128 | ir::FloatType::D128 => 128,
                    },
                };
                elem_bits * *lanes >= 128
            }
            ir::Type::Array { element, .. } => self.aapcs_va_align16(element),
            ir::Type::Defined(id) => matches!(
                self.tables.types.get(id).map(|def| &def.kind),
                Some(ir::TypeDefinitionKind::Record {
                    fields: Some(fields),
                    ..
                }) if fields.iter().any(|field| self.aapcs_field_align16(&field.value.ty))
            ),
            _ => false,
        }
    }

    fn aapcs_field_align16(&self, ty: &ir::Type) -> bool {
        if let ir::Type::Defined(id) = self.tables.resolve_type(ty)
            && let Some(ir::TypeDefinitionKind::Record {
                layout: Some(layout),
                ..
            }) = self.tables.types.get(id).map(|def| &def.kind)
            && layout.align >= 16
        {
            return true;
        }
        self.aapcs_va_align16(ty)
    }
}

fn signaling_nan_test(operand: Expr, width: u32, mantissa: u32) -> Expr {
    let magnitude = (1u128 << (width - 1)) - 1;
    let infinity = magnitude & !((1u128 << mantissa) - 1);
    let quiet = 1u128 << (mantissa - 1);
    let hex = |bits: u128| {
        Expr::Value(rust::RustValue::Radix(
            bits,
            rust::IntRadix::Hex { digits: 0 },
        ))
    };
    let payload = Expr::Binary {
        op: BinOp::BitAnd,
        lhs: Box::new(Expr::MethodCall {
            recv: Box::new(operand),
            method: "to_bits".into(),
            args: Vec::new(),
            unsafe_: rust::Unsafe(false),
        }),
        rhs: Box::new(hex(magnitude)),
    };
    Expr::Binary {
        op: BinOp::Lt,
        lhs: Box::new(Expr::MethodCall {
            recv: Box::new(payload),
            method: "wrapping_sub".into(),
            args: vec![hex(infinity + 1)],
            unsafe_: rust::Unsafe(false),
        }),
        rhs: Box::new(hex(quiet - 1)),
    }
}
