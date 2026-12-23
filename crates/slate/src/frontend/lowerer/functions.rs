use super::borrows::c_string_type;
use super::*;
use slate_ir::ctype::{CTypeKind, QualType};
use slate_ir::target_info::{TargetEnvironment, TargetFamily, TargetOs};

pub(super) fn codegen_builtin(metadata: &[(String, String)]) -> bool {
    let entry = |name: &str| {
        metadata
            .iter()
            .find_map(|(key, value)| (key == name).then_some(value.as_str()))
    };
    entry("c_builtin_kind").is_some_and(|kind| kind != "library")
        || entry("c_builtin_header").is_some_and(|header| header.ends_with("intrin.h"))
}

#[derive(Clone, Copy)]
pub(super) enum RuntimeType {
    MutVoid,
    ConstVoid,
    ConstChar,
    Int,
    Size,
    SignedSize,
}

impl RuntimeType {
    fn rust(self) -> rust::Type {
        let pointer = |mutable, inner| rust::Type::Ptr {
            mutable,
            inner: Box::new(rust::Type::CLib(inner)),
        };
        match self {
            RuntimeType::MutVoid => pointer(true, rust::CLibType::VOID),
            RuntimeType::ConstVoid => pointer(false, rust::CLibType::VOID),
            RuntimeType::ConstChar => pointer(false, rust::CLibType::CHAR),
            RuntimeType::Int => rust::Type::Custom("core::ffi::c_int".into()),
            RuntimeType::Size => rust::Type::Prim(rust::Prim::Usize),
            RuntimeType::SignedSize => rust::Type::Prim(rust::Prim::Isize),
        }
    }
}

pub(super) struct RuntimeSymbol {
    pub params: &'static [RuntimeType],
    pub ret: Option<RuntimeType>,
}

pub(super) fn runtime_symbol(name: &str, os: TargetOs) -> Option<RuntimeSymbol> {
    use RuntimeType::*;
    let (params, ret): (&'static [RuntimeType], _) = match name {
        "memcpy" | "memmove" => (&[MutVoid, ConstVoid, Size], Some(MutVoid)),
        "memset" => (&[MutVoid, Int, Size], Some(MutVoid)),
        "memcmp" | "bcmp" => (&[ConstVoid, ConstVoid, Size], Some(Int)),
        "strlen" => (&[ConstChar], Some(Size)),
        _ if os == TargetOs::Windows => return None,
        "malloc" => (&[Size], Some(MutVoid)),
        "realloc" => (&[MutVoid, Size], Some(MutVoid)),
        "free" => (&[MutVoid], None),
        "exit" => (&[Int], None),
        "open" => (&[ConstChar, Int], Some(Int)),
        "read" => (&[Int, MutVoid, Size], Some(SignedSize)),
        "write" => (&[Int, ConstVoid, Size], Some(SignedSize)),
        "close" => (&[Int], Some(Int)),
        _ => return None,
    };
    Some(RuntimeSymbol { params, ret })
}

pub(super) fn runtime_export(
    definition: &FnDef,
    symbol: &str,
    runtime: &RuntimeSymbol,
    identity: FunctionIdentity,
) -> Option<FnDef> {
    let castable = |ty: &rust::Type| matches!(ty, rust::Type::Prim(_) | rust::Type::Ptr { .. });
    let returns = definition
        .ret
        .as_ref()
        .filter(|ty| !matches!(ty, rust::Type::Unit));
    if definition.params.len() != runtime.params.len()
        || !definition.params.iter().all(|param| castable(&param.ty))
        || returns.is_some() != runtime.ret.is_some()
        || returns.is_some_and(|ty| !castable(ty))
    {
        return None;
    }
    let params = definition
        .params
        .iter()
        .zip(runtime.params)
        .map(|(param, ty)| FnParam {
            comments: Vec::new(),
            name: param.name.clone(),
            mutable: false,
            ty: ty.rust(),
            spelling: Default::default(),
        })
        .collect::<Vec<_>>();
    let call = Expr::Call {
        func: Box::new(Expr::var(definition.name.as_str().into())),
        args: definition
            .params
            .iter()
            .map(|param| Expr::cast(Expr::var(param.name.as_str().into()), param.ty.clone()))
            .collect(),
        binding: CallBinding::Direct {
            identity,
            canonical_type: None,
            trusted_declaration: None,
            trusted_headers: Default::default(),
        },
        unsafe_: rust::Unsafe(false),
    };
    let call = if definition.unsafe_ {
        unsafe_op(call)
    } else {
        call
    };
    let ret = runtime.ret.map(RuntimeType::rust);
    let body = match &ret {
        Some(ty) => vec![Stmt::Return(Some(Expr::cast(call, ty.clone())))],
        None => vec![Stmt::Expr(call)],
    };
    Some(FnDef {
        comments: Vec::new(),
        attrs: vec![Attr::ExportName(symbol.to_string())],
        vis: rust::Visibility::Private,
        unsafe_: true,
        abi: Some(rust::Abi::C),
        name: format!("__slate_export_{}", definition.name),
        params,
        ret,
        noreturn: false,
        body,
        ret_spelling: Default::default(),
    })
}

pub(super) fn main_wrapper(
    arity: usize,
    huge_stack: bool,
    returns_void: bool,
    module_entry: bool,
) -> Item {
    let c_strings = || rust::Type::Ptr {
        mutable: true,
        inner: Box::new(rust::Type::Ptr {
            mutable: true,
            inner: Box::new(rust::Type::Custom("core::ffi::c_char".into())),
        }),
    };
    let params = [
        ("argc", rust::Type::Prim(rust::Prim::I32)),
        ("argv", c_strings()),
        ("envp", c_strings()),
    ]
    .into_iter()
    .map(|(name, ty)| FnParam {
        comments: Vec::new(),
        name: name.into(),
        mutable: false,
        ty,
        spelling: Default::default(),
    })
    .collect::<Vec<_>>();
    let args = params[..arity]
        .iter()
        .map(|param| {
            Expr::cast(
                Expr::var(param.name.as_str().into()),
                rust::Type::Custom("_".into()),
            )
        })
        .collect();
    let call = unsafe_op(Expr::Call {
        func: Box::new(Expr::var("__slate_main".into())),
        args,
        binding: CallBinding::Generated,
        unsafe_: rust::Unsafe(false),
    });
    let mut body = Vec::new();
    let call = if huge_stack {
        for name in &params[1..arity.max(1)] {
            body.push(Stmt::local(
                rust::LocalOrigin::Synthetic,
                name.name.clone(),
                false,
                None,
                Some(Expr::cast(
                    Expr::var(name.name.as_str().into()),
                    rust::Type::Prim(rust::Prim::Usize),
                )),
            ));
        }
        let method = |recv: Expr, method: &str, args: Vec<Expr>| Expr::MethodCall {
            recv: Box::new(recv),
            method: method.into(),
            args,
            unsafe_: rust::Unsafe(false),
        };
        let builder = method(
            Expr::Call {
                func: Box::new(Expr::var("std::thread::Builder::new".into())),
                args: Vec::new(),
                binding: CallBinding::Generated,
                unsafe_: rust::Unsafe(false),
            },
            "stack_size",
            vec![Expr::Value(rust::RustValue::Usize(1 << 30))],
        );
        let spawned = method(
            builder,
            "spawn_scoped",
            vec![
                Expr::var("s".into()),
                Expr::Closure {
                    params: Vec::new(),
                    body: Box::new(call),
                },
            ],
        );
        Expr::Call {
            func: Box::new(Expr::var("std::thread::scope".into())),
            args: vec![Expr::Closure {
                params: vec!["s".into()],
                body: Box::new(method(
                    method(method(spawned, "unwrap", Vec::new()), "join", Vec::new()),
                    "unwrap",
                    Vec::new(),
                )),
            }],
            binding: CallBinding::Generated,
            unsafe_: rust::Unsafe(false),
        }
    } else {
        call
    };
    if returns_void {
        body.push(Stmt::Expr(call));
        body.push(Stmt::Return(Some(Expr::Value(rust::RustValue::TypedInt(
            0,
            rust::Prim::I32,
        )))));
    } else {
        body.push(Stmt::Return(Some(call)));
    }
    Item::Fn(FnDef {
        comments: Vec::new(),
        attrs: if module_entry {
            Vec::new()
        } else {
            vec![Attr::NoMangle]
        },
        vis: if module_entry {
            rust::Visibility::Pub
        } else {
            rust::Visibility::Private
        },
        unsafe_: true,
        abi: Some(rust::Abi::CUnwind),
        name: "main".into(),
        params,
        ret: Some(rust::Type::Prim(rust::Prim::I32)),
        noreturn: false,
        body,
        ret_spelling: Default::default(),
    })
}

impl Tables<'_> {
    pub(super) fn builtin_name(&self, id: BindingId) -> Option<&str> {
        self.names.get(&id)?.builtin.as_deref()
    }

    pub(super) fn is_unlowered_builtin(&self, id: BindingId) -> bool {
        self.names.get(&id).is_some_and(|name| {
            name.is_extern
                && (name.codegen_builtin || name.rust.starts_with("__builtin_"))
                && name.library.is_none()
        }) && !self.support_functions.contains_key(&id)
    }

    pub(super) fn needs_noreturn_unreachable(&self, id: BindingId) -> bool {
        self.names
            .get(&id)
            .is_some_and(|name| name.noreturn && !name.codegen_builtin)
            && self
                .support_functions
                .get(&id)
                .is_none_or(|support| !support.shape.ends_with(" -> !"))
    }

    pub(super) fn builtin_library(&self, id: BindingId) -> Option<&str> {
        self.names.get(&id)?.library.as_deref()
    }

    pub(super) fn convention_abi(&self, convention: ir::CallConv) -> Option<rust::Abi> {
        match (convention.split_sse_regparm().0, self.target.family) {
            (ir::CallConv::C, _) => Some(rust::Abi::CUnwind),
            (ir::CallConv::Win64, TargetFamily::X86_64) => Some(rust::Abi::Win64Unwind),
            (ir::CallConv::SysV64, TargetFamily::X86_64) => Some(rust::Abi::SysV64Unwind),
            (ir::CallConv::X86Vectorcall, TargetFamily::X86_64 | TargetFamily::X86) => {
                Some(rust::Abi::VectorcallUnwind)
            }
            (ir::CallConv::X86Stdcall, TargetFamily::X86) => Some(rust::Abi::StdcallUnwind),
            (ir::CallConv::X86Regparm { count, stdcall }, TargetFamily::X86)
                if count < self.module.machine.regparm =>
            {
                Some(if stdcall {
                    rust::Abi::StdcallUnwind
                } else {
                    rust::Abi::CUnwind
                })
            }
            (ir::CallConv::X86Fastcall, TargetFamily::X86) => Some(rust::Abi::FastcallUnwind),
            (ir::CallConv::X86Thiscall, TargetFamily::X86) => Some(rust::Abi::ThiscallUnwind),
            (ir::CallConv::Aapcs, TargetFamily::Arm32) => Some(rust::Abi::AapcsUnwind),
            (ir::CallConv::AapcsVfp, TargetFamily::Arm32)
                if self.target.environment == TargetEnvironment::GnuEabiHf =>
            {
                Some(rust::Abi::CUnwind)
            }
            (
                ir::CallConv::Win64
                | ir::CallConv::SysV64
                | ir::CallConv::X86Vectorcall
                | ir::CallConv::X86Stdcall
                | ir::CallConv::X86Fastcall
                | ir::CallConv::X86Thiscall
                | ir::CallConv::X86SseRegparm(_)
                | ir::CallConv::X86Regparm { .. }
                | ir::CallConv::X86Regcall
                | ir::CallConv::Aarch64VectorPcs
                | ir::CallConv::Aarch64SvePcs
                | ir::CallConv::PreserveMost
                | ir::CallConv::PreserveAll
                | ir::CallConv::PreserveNone
                | ir::CallConv::Aapcs
                | ir::CallConv::AapcsVfp,
                _,
            ) => None,
        }
    }

    fn callee_saves_superset(convention: ir::CallConv) -> bool {
        match convention {
            ir::CallConv::Aarch64VectorPcs
            | ir::CallConv::Aarch64SvePcs
            | ir::CallConv::PreserveMost
            | ir::CallConv::PreserveAll => true,
            ir::CallConv::C
            | ir::CallConv::X86Stdcall
            | ir::CallConv::X86Fastcall
            | ir::CallConv::X86Vectorcall
            | ir::CallConv::X86Regparm { .. }
            | ir::CallConv::X86Regcall
            | ir::CallConv::X86Thiscall
            | ir::CallConv::X86SseRegparm(_)
            | ir::CallConv::Win64
            | ir::CallConv::SysV64
            | ir::CallConv::PreserveNone
            | ir::CallConv::Aapcs
            | ir::CallConv::AapcsVfp => false,
        }
    }

    pub(super) fn uses_fastcall_registers(&self, abi: rust::Abi) -> bool {
        abi == rust::Abi::FastcallUnwind
            || (abi == rust::Abi::VectorcallUnwind && self.target.family == TargetFamily::X86)
    }

    pub(super) fn fastcall_spells<'a>(
        &self,
        parameters: impl IntoIterator<Item = &'a ir::Type>,
    ) -> bool {
        parameters.into_iter().all(|ty| match self.resolve_type(ty) {
            ir::Type::Bool
            | ir::Type::Pointer { .. }
            | ir::Type::Complex(ir::NumericType::Float(ir::FloatType::F32 | ir::FloatType::F64))
            | ir::Type::Numeric(
                ir::NumericType::Integer {
                    width: ..=64,
                    bit_precise: false,
                    ..
                }
                | ir::NumericType::Float(ir::FloatType::F32 | ir::FloatType::F64),
            ) => true,
            ty @ ir::Type::Defined(_) => {
                self.record_fields(ty).is_some()
                    && self
                        .storage_of(ty)
                        .is_some_and(|(_, align)| align < 16 || self.target.environment == TargetEnvironment::Msvc)
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "the parameter types whose registers and stack slots sema spells out are listed; false keeps the barrier for the rest"
            )]
            _ => false,
        })
    }

    #[expect(
        slate::sensitive_wildcard,
        reason = "the scalars vectorcall passes in integer or float registers are listed; vectors and aggregates go through the HVA classification"
    )]
    pub(super) fn vectorcall_scalar(&self, ty: &ir::Type) -> bool {
        matches!(
            self.resolve_type(ty),
            ir::Type::Bool
                | ir::Type::Pointer { .. }
                | ir::Type::Numeric(
                    ir::NumericType::Integer {
                        width: ..=64,
                        bit_precise: false,
                        ..
                    } | ir::NumericType::Float(ir::FloatType::F32 | ir::FloatType::F64)
                )
        )
    }

    pub(super) fn function_abi(&self, function: &ir::Function) -> Result<rust::Abi> {
        let convention = function
            .abi
            .as_ref()
            .map_or(ir::CallConv::C, |abi| abi.calling);
        let unsupported = |detail: String| -> Result<rust::Abi> {
            Err(Construct::Function {
                name: function.name.clone(),
                detail,
            }
            .into())
        };
        if let ir::CallConv::X86Regparm { count, .. } = convention
            && (count > self.module.machine.regparm || self.passes_long_double(function))
        {
            return unsupported(format!(
                "regparm({count}) differs from translation unit -mregparm={}",
                self.module.machine.regparm
            ));
        }
        if Self::callee_saves_superset(convention) {
            return match function.body {
                None => Ok(rust::Abi::CUnwind),
                Some(_) => unsupported(format!(
                    "{convention} definition native callers expect to preserve caller-saved registers"
                )),
            };
        }
        let Some(abi) = self.convention_abi(convention) else {
            return unsupported(format!("{convention} calling convention"));
        };
        if let Some(signature) = &function.abi
            && signature.passes_scalable()
            && function.body.is_some()
            && !matches!(function.linkage, ir::Linkage::Internal)
        {
            return unsupported(format!(
                "exported definition passing a fixed-length SVE vector in Z/P registers: {signature}"
            ));
        }
        if let Some(signature) = &function.abi
            && signature.sse_regparm
        {
            return unsupported(format!(
                "sseregparm float or double in XMM registers rustc cannot pass: {signature}"
            ));
        }
        if let Some(signature) = &function.abi
            && !signature.stack_padding.is_empty()
            && self.passes_long_double(function)
        {
            return unsupported(format!(
                "long double beside a record gcc aligns on the stack: {signature}"
            ));
        }
        if abi == rust::Abi::CUnwind {
            if self.module.machine.reg_struct_return
                && let Some(signature) = &function.abi
                && matches!(function.return_type, Some(ir::Type::Defined(_)))
                && !signature.result_register
                && matches!(signature.result, ir::AbiPass::SRet { .. })
            {
                return unsupported(format!(
                    "-freg-struct-return result rustc -Zreg-struct-return returns differently: {signature}"
                ));
            }
            return Ok(abi);
        }
        if self.passes_long_double(function) {
            return unsupported(format!(
                "long double under the {convention} calling convention"
            ));
        }
        if function.body.is_some()
            && matches!(
                function.parameters,
                ir::Parameters::Prototype { variadic: true, .. }
            )
        {
            return unsupported(format!("variadic {convention} definition"));
        }
        if let Some(signature) = &function.abi
            && convention == ir::CallConv::X86Vectorcall
            && !matches!(function.linkage, ir::Linkage::Internal)
            && matches!(signature.register_order.as_slice(), [_, None])
        {
            return unsupported(format!(
                "external {convention} function whose register pads change its symbol: {signature}"
            ));
        }
        let x86_convention = matches!(
            abi,
            rust::Abi::StdcallUnwind
                | rust::Abi::FastcallUnwind
                | rust::Abi::ThiscallUnwind
                | rust::Abi::VectorcallUnwind
        );
        if self.uses_fastcall_registers(abi)
            && !self.fastcall_spells(
                types::fixed_parameters(&function.parameters)
                    .iter()
                    .map(|parameter| &parameter.ty),
            )
        {
            return unsupported(format!(
                "{convention} parameter types rustc passes differently"
            ));
        }
        if let Some(signature) = &function.abi
            && x86_convention
            && !rustc_spells_shapes(signature)
        {
            return unsupported(format!(
                "{convention} pass shapes rustc diverges on: {signature}"
            ));
        }
        Ok(abi)
    }
}

fn rustc_spells_shapes(signature: &ir::AbiSignature) -> bool {
    let vectorcall = signature.calling == ir::CallConv::X86Vectorcall;
    let spelled = |pass: &ir::AbiPass| match pass {
        ir::AbiPass::Scalar | ir::AbiPass::NativeC => true,
        ir::AbiPass::Coerce(_) => !vectorcall,
        _ => false,
    };
    signature.arguments.iter().all(spelled)
        && match &signature.result {
            ir::AbiPass::Void => true,
            ir::AbiPass::SRet { .. } => {
                !vectorcall && signature.convention == ir::AbiConvention::X86Cdecl
            }
            result => spelled(result),
        }
}

pub(super) fn unprototyped_hard_float(function: &ir::Function) -> bool {
    matches!(function.parameters, ir::Parameters::Unprototyped)
        && function.body.is_none()
        && function
            .abi
            .as_ref()
            .is_some_and(|abi| abi.convention == ir::AbiConvention::Aapcs32HardFloat)
}

pub(super) fn lowered_variadic(function: &ir::Function) -> bool {
    match function.parameters {
        ir::Parameters::Prototype { variadic, .. } => variadic,
        ir::Parameters::Unprototyped => {
            function.body.is_none() && !unprototyped_hard_float(function)
        }
    }
}

pub(super) fn ifunc_symbol(function: &ir::Function) -> Option<String> {
    function.symbol.ifunc.as_ref()?;
    Some(match function.linkage {
        ir::Linkage::External => function.name.clone(),
        _ => format!("__slate_ifunc_{}", function.name),
    })
}

impl FunctionLowerer<'_, '_> {
    pub(super) fn lower_extern(
        &mut self,
        function: &slate_parser::ast::Span<ir::Function>,
    ) -> Result<(rust::Abi, rust::ExternDecl, Option<FnDef>)> {
        let fixed = types::fixed_parameters(&function.parameters);
        let variadic = lowered_variadic(function);
        self.tables.reject_sme_state(function)?;
        let abi = self.tables.function_abi(function)?;
        self.dependencies.vectorcall |= abi == rust::Abi::VectorcallUnwind;
        let vector_feature = self.tables.vector_abi_feature(function)?;
        let boundary = self.tables.function_abi_boundary(function.value.id, true)?;
        let ret = match boundary
            .as_ref()
            .and_then(|boundary| boundary.result.clone())
        {
            Some(stand_in) => Some(stand_in.ty),
            None => self.lower_return(function)?,
        };
        let mut attrs: Vec<Attr> = self
            .tables
            .builtin_library(function.value.id)
            .map(str::to_owned)
            .or_else(|| ifunc_symbol(function))
            .or_else(|| self.tables.odr_symbols.get(&function.name).cloned())
            .or_else(|| function.symbol.asm_name.clone())
            .or_else(|| {
                (function_rust_name(self.tables.module, function) != function.name)
                    .then(|| function.name.clone())
            })
            .map(Attr::LinkName)
            .into_iter()
            .collect();
        if function.symbol.weak {
            let mut params = fixed
                .iter()
                .enumerate()
                .map(|(index, parameter)| {
                    match boundary
                        .as_ref()
                        .and_then(|boundary| boundary.argument(index))
                    {
                        Some(stand_in) => Ok(stand_in.ty.clone()),
                        None => self.lower_type(&parameter.ty),
                    }
                })
                .collect::<Result<Vec<_>>>()?;
            if let Some(boundary) = &boundary {
                params = boundary.native_types(params);
            }
            if variadic {
                params.push(rust::Type::Variadic);
            }
            return Ok((
                abi,
                rust::ExternDecl::Static {
                    attrs: vec![Attr::ExternWeakLinkage],
                    mutable: false,
                    name: function.name.clone(),
                    ty: rust::Type::FnPtr {
                        abi,
                        params,
                        ret: Box::new(ret.unwrap_or(rust::Type::Unit)),
                    },
                },
                None,
            ));
        }
        let name = match vector_feature {
            Some(_) => {
                if attrs.is_empty() {
                    attrs.push(Attr::LinkName(function.name.clone()));
                }
                format!("__vector_abi_{}", function.name)
            }
            None => function.name.clone(),
        };
        let mut decl = rust::ExternFnDecl {
            attrs,
            name,
            identity: self
                .tables
                .names
                .get(&function.value.id)
                .map_or(FunctionIdentity::Unknown, |name| name.identity),
            declared_type: None,
            trusted_headers: Default::default(),
            params: fixed
                .iter()
                .enumerate()
                .filter(|(index, _)| {
                    self.tables
                        .length_parameter(function.value.id, *index)
                        .is_none()
                })
                .map(|(index, parameter)| {
                    let ty = match self.tables.parameter_borrow(function.value.id, index) {
                        _ if let Some(stand_in) = boundary
                            .as_ref()
                            .and_then(|boundary| boundary.argument(index)) =>
                        {
                            Ok(stand_in.ty.clone())
                        }
                        _ if self.tables.parameter_c_string(function.value.id, index) => {
                            Ok(c_string_type())
                        }
                        Some(borrow) => self.borrow_type(&parameter.ty, borrow),
                        None if let Some(arch) = self.arch_binding_type(parameter.value.id) => {
                            Ok(arch)
                        }
                        None => self.lower_c_type(
                            &parameter.ty,
                            self.tables.c_types.nodes.get(&parameter.id).copied(),
                        ),
                    };
                    Ok(FnParam {
                        comments: Vec::new(),
                        name: self.binding_name(parameter.value.id),
                        mutable: false,
                        ty: ty.map_err(|e| e.used_at(Site::of(parameter)))?,
                        spelling: Default::default(),
                    })
                })
                .collect::<Result<Vec<_>>>()?,
            variadic,
            ret,
            noreturn: function.semantics.noreturn,
            safe: false,
        };
        if let Some(boundary) = &boundary {
            let sources = (0..fixed.len()).filter(|&index| {
                self.tables
                    .length_parameter(function.value.id, index)
                    .is_none()
            });
            decl.params = boundary.native_params(decl.params, sources);
        }
        let Some(feature) = vector_feature else {
            return Ok((abi, rust::ExternDecl::Fn(decl), None));
        };
        decl.identity = FunctionIdentity::Unknown;
        let params = decl.params.clone();
        let ret = decl.ret.clone();
        let mut args = Vec::new();
        for ((param, declared), source) in params.iter().zip(&mut decl.params).zip(fixed) {
            let arg = Expr::var(param.name.as_str().into());
            args.push(match self.tables.scalable_name(&source.ty) {
                Some(sizeless) => {
                    declared.ty = self.lower_type(&ir::Type::Sizeless(sizeless.to_owned()))?;
                    sve::sve_convert(arg, &param.ty, sizeless, true)?
                }
                None => arg,
            });
        }
        let mut call = unsafe_op(Expr::Call {
            func: Box::new(Expr::var(decl.name.as_str().into())),
            args,
            binding: CallBinding::Generated,
            unsafe_: rust::Unsafe(false),
        });
        if let Some(sizeless) = function
            .return_type
            .as_ref()
            .and_then(|ty| self.tables.scalable_name(ty))
            && let Some(simd) = &ret
        {
            decl.ret = Some(self.lower_type(&ir::Type::Sizeless(sizeless.to_owned()))?);
            call = sve::sve_convert(call, simd, sizeless, false)?;
        }
        let shim = FnDef {
            comments: Vec::new(),
            attrs: vec![Attr::TargetFeature(feature.into())],
            vis: rust::Visibility::Private,
            unsafe_: true,
            abi: None,
            name: function.name.clone(),
            params,
            ret,
            noreturn: decl.noreturn,
            body: vec![Stmt::Return(Some(call))],
            ret_spelling: Default::default(),
        };
        Ok((abi, rust::ExternDecl::Fn(decl), Some(shim)))
    }

    pub(super) fn lower_function(
        &mut self,
        function: &slate_parser::ast::Span<ir::Function>,
        body: &[slate_parser::ast::Span<ir::Statement>],
    ) -> Result<Item> {
        if self.owner.is_empty() {
            self.owner = owner_name(&function.name);
        }
        let fixed = types::fixed_parameters(&function.parameters);
        let variadic = matches!(
            function.parameters,
            ir::Parameters::Prototype { variadic: true, .. }
        );
        let interrupt = function.semantics.interrupt;
        let abi = if interrupt {
            self.dependencies.x86_interrupt = true;
            rust::Abi::X86Interrupt
        } else {
            self.tables.function_abi(function)?
        };
        self.dependencies.vectorcall |= abi == rust::Abi::VectorcallUnwind;
        self.target_features = self.tables.enabled_target_features(function)?;
        self.function_target.clone_from(&function.semantics.target);
        let ret = self.lower_return(function)?;
        let mut params = fixed
            .iter()
            .map(|param| {
                let c = self.tables.c_types.nodes.get(&param.id).copied();
                let (ty, spelling) = match self.borrow_of(param.value.id) {
                    _ if self.c_string_of(param.value.id) => {
                        (Ok(c_string_type()), rust::Spelling::default())
                    }
                    Some(borrow) => (
                        self.borrow_type(&param.ty, borrow),
                        rust::Spelling::default(),
                    ),
                    None if let Some(arch) = self.arch_binding_type(param.value.id) => {
                        (Ok(arch), rust::Spelling::default())
                    }
                    None => {
                        let ty = self.lower_c_type(&param.ty, c);
                        let spelling = ty.as_ref().map_or_else(
                            |_| rust::Spelling::default(),
                            |ty| types::type_spelling(&self.tables.c_types.types, c, ty),
                        );
                        (ty, spelling)
                    }
                };
                Ok(FnParam {
                    comments: self.claim_comments(param.id),
                    name: self.binding_name(param.value.id),
                    mutable: self.binding_requires_mut(param.value.id),
                    ty: ty.map_err(|e| e.used_at(Site::of(param)))?,
                    spelling,
                })
            })
            .collect::<Result<Vec<_>>>()?;
        if variadic {
            params.push(FnParam {
                comments: Vec::new(),
                name: VA_ARGS.into(),
                mutable: true,
                ty: if self.tables.passes_long_double(function) {
                    rust::Type::VaList
                } else {
                    rust::Type::Variadic
                },
                spelling: Default::default(),
            });
        }
        if function.semantics.naked {
            for param in &mut params {
                param.mutable = false;
            }
            return Ok(Item::Fn(FnDef {
                comments: self.claim_comments(function.id),
                unsafe_: variadic,
                attrs: vec![rust::Attr::Naked],
                vis: rust::Visibility::Private,
                abi: Some(abi),
                name: self.tables.names[&function.value.id].rust.clone(),
                params,
                ret,
                noreturn: function.semantics.noreturn,
                body: vec![self.lower_naked_body(body)?],
                ret_spelling: Default::default(),
            }));
        }
        let boundary = self.tables.function_abi_boundary(
            function.value.id,
            !matches!(function.linkage, ir::Linkage::Internal),
        )?;
        self.return_stand_in = boundary
            .as_ref()
            .and_then(|boundary| boundary.result.clone())
            .zip(ret.clone());
        self.dispatch_params = params.clone();
        let mut statements = self.lower_statement_list(body)?;
        statements.extend(self.remaining_statement_comments(body));
        let zeroed_lets = std::mem::take(&mut self.zeroed_lets);
        super::structure::sink_zeroed_declarations(&mut statements, &zeroed_lets);
        statements.splice(0..0, std::mem::take(&mut self.hoisted));
        let rebound: Vec<Stmt> = fixed
            .iter()
            .zip(params.iter_mut())
            .filter(|(param, _)| self.reassigned_borrows.contains(&param.value.id))
            .map(|(param, lowered)| {
                lowered.mutable = false;
                let name = self.binding_name(param.value.id);
                Stmt::local(
                    rust::LocalOrigin::Synthetic,
                    name.clone(),
                    true,
                    None,
                    Some(Expr::var(name.as_str().into())),
                )
            })
            .collect();
        statements.splice(0..0, rebound);
        if let Some(boundary) = &boundary {
            let mut entry = Vec::new();
            for (index, param) in params.iter_mut().enumerate() {
                let Some(stand_in) = boundary.argument(index) else {
                    continue;
                };
                let record = std::mem::replace(&mut param.ty, stand_in.ty.clone());
                let incoming = format!("__slate_abi_{}", param.name);
                let name = std::mem::replace(&mut param.name, incoming);
                let mutable = std::mem::replace(&mut param.mutable, false);
                entry.push(Stmt::local(
                    rust::LocalOrigin::Synthetic,
                    name,
                    mutable,
                    Some(record.clone()),
                    Some(stand_in.decode(record, boundary.incoming(index, &param.name))),
                ));
            }
            statements.splice(0..0, entry);
        }
        let mut lengths = Vec::new();
        let mut dropped = Vec::new();
        for (index, param) in fixed.iter().enumerate() {
            let Some((pointer, length)) = self.tables.length_parameter(function.value.id, index)
            else {
                continue;
            };
            dropped.push(index);
            if !length.read {
                continue;
            }
            let ty = params[index].ty.clone();
            lengths.push(Stmt::local(
                rust::LocalOrigin::Source,
                self.binding_name(param.value.id),
                false,
                Some(ty.clone()),
                Some(Expr::cast(
                    Expr::MethodCall {
                        recv: Box::new(Expr::var(params[pointer].name.as_str().into())),
                        method: "len".into(),
                        args: Vec::new(),
                        unsafe_: rust::Unsafe(false),
                    },
                    ty,
                )),
            ));
        }
        let sources: Vec<usize> = (0..params.len())
            .filter(|index| !dropped.contains(index))
            .collect();
        if !dropped.is_empty() {
            let mut index = 0;
            params.retain(|_| {
                index += 1;
                !dropped.contains(&(index - 1))
            });
            statements.splice(0..0, lengths);
        }
        if let Some(boundary) = &boundary {
            params = boundary.native_params(params, sources);
        }
        if self.uses_alloca {
            statements.insert(
                0,
                Stmt::local(
                    rust::LocalOrigin::Synthetic,
                    "__slate_alloca_mark",
                    false,
                    None,
                    Some(Expr::Call {
                        func: Box::new(Expr::var("__slate_alloca::Mark::new".into())),
                        args: Vec::new(),
                        binding: CallBinding::Generated,
                        unsafe_: rust::Unsafe(false),
                    }),
                ),
            );
        }
        if interrupt
            && let Some(frame) = params.first_mut()
            && let rust::Type::Ptr { inner, .. } = &frame.ty
        {
            let pointee = (**inner).clone();
            let original = std::mem::replace(&mut frame.name, "__slate_interrupt_frame".into());
            frame.ty = pointee.clone();
            frame.mutable = true;
            statements.insert(
                0,
                Stmt::local(
                    rust::LocalOrigin::Source,
                    original,
                    false,
                    Some(rust::Type::Ptr {
                        mutable: true,
                        inner: Box::new(pointee),
                    }),
                    Some(Expr::AddrOf {
                        mutable: true,
                        expr: Box::new(Expr::var("__slate_interrupt_frame".into())),
                    }),
                ),
            );
        }
        let ends_in_return = structure::always_returns(&statements)
            || body.last().is_some_and(|last| {
                matches!(last.value, ir::Statement::MacroExpansion { .. })
                    && switch::ends_in_jump(last)
                    || control_flow::endless(last)
            });
        if matches!(function.fallthrough, Some(ir::Fallthrough::ReturnZero)) && !ends_in_return {
            statements.push(Stmt::Return(Some(Expr::Value(rust::RustValue::I64(0)))));
        }
        if matches!(function.fallthrough, Some(ir::Fallthrough::UndefinedIfUsed)) && !ends_in_return
        {
            statements.push(Stmt::Return(Some(self.zeroed_return())));
        }
        if let Some(ir::Fallthrough::Return(value)) = &function.fallthrough
            && !ends_in_return
        {
            let unreachable = self
                .tables
                .facts
                .binding(function.value.id)
                .is_some_and(|facts| facts.unreachable_end);
            statements.push(Stmt::Return(Some(if unreachable {
                self.zeroed_return()
            } else {
                self.lower_returned(value)?
            })));
        }
        let target_feature = self
            .tables
            .target_feature_attr(function, &mut self.dependencies.feature_gates)?;
        let inline = match function.semantics.inlining {
            Some(ir::Inlining::Always) => Some(rust::Attr::Inline(rust::InlineHint::Always)),
            Some(ir::Inlining::Never) => Some(rust::Attr::Inline(rust::InlineHint::Never)),
            Some(ir::Inlining::Hint) | None => None,
        };
        let cold = function.semantics.cold.then_some(rust::Attr::Cold);
        let ret = match &self.return_stand_in {
            Some((stand_in, _)) => Some(stand_in.ty.clone()),
            None => ret,
        };
        let ret_spelling = self.return_spelling(function, ret.as_ref());
        Ok(Item::Fn(FnDef {
            comments: self.claim_comments(function.id),
            unsafe_: variadic || target_feature.is_some(),
            attrs: target_feature
                .into_iter()
                .chain(inline)
                .chain(cold)
                .collect(),
            vis: rust::Visibility::Private,
            abi: (variadic || abi != rust::Abi::CUnwind).then_some(abi),
            name: self.tables.names[&function.value.id].rust.clone(),
            params,
            ret,
            noreturn: function.semantics.noreturn,
            body: statements,
            ret_spelling,
        }))
    }

    fn lower_return(
        &mut self,
        function: &slate_parser::ast::Span<ir::Function>,
    ) -> Result<Option<rust::Type>> {
        let Some(ty) = &function.return_type else {
            return Ok(None);
        };
        self.returns = self.tables.return_borrow(function.value.id);
        if let Some(borrow) = self.returns {
            return self
                .borrow_type(ty, borrow)
                .map(Some)
                .map_err(|e| e.used_at(Site::of(function)));
        }
        self.returns_arch = self.tables.representation(function.value.id);
        if let Some(arch) = self.arch_binding_type(function.value.id) {
            return Ok(Some(arch));
        }
        let returns = self.tables.metadata.get(&function.id).and_then(|entries| {
            entries
                .iter()
                .find(|(key, _)| key == "c_return")
                .map(|(_, value)| value.clone())
        });
        self.lower_c_type(ty, self.c_return(function))
            .map(Some)
            .map_err(|e| e.returned_by(Site::of(function), returns))
    }

    fn c_return(&self, function: &slate_parser::ast::Span<ir::Function>) -> Option<QualType> {
        self.tables.c_types.nodes.get(&function.id).and_then(|c| {
            let types = &self.tables.c_types.types;
            match types.kind(types.desugar(*c).ty) {
                CTypeKind::Function {
                    ret,
                    variadic: _,
                    convention: _,
                    ..
                } => Some(*ret),
                _ => None,
            }
        })
    }

    fn return_spelling(
        &self,
        function: &slate_parser::ast::Span<ir::Function>,
        ret: Option<&rust::Type>,
    ) -> rust::Spelling {
        match ret {
            Some(ret) if self.returns.is_none() => {
                types::type_spelling(&self.tables.c_types.types, self.c_return(function), ret)
            }
            _ => rust::Spelling::default(),
        }
    }
}
