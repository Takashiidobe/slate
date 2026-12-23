use super::expression::Lowerer;
use super::numeric::ResolveError;
use super::types::TypeResolver;
use crate::ast::Span;
use crate::compiler_args::CompilerFlavor;
use crate::ir::{
    AbiChunk, AbiConvention, AbiPass, AbiSignature, CallConv, Field, FloatType, NumericType,
    RecordKind, RecordLayout, SkippedRegisters, TargetFeature, Type, TypeDefinitionKind, VaClass,
    VaPassing, Value,
};
use crate::target_info::{StructReturn, TargetInfo, TargetOs};

impl Lowerer {
    pub(super) fn abi_signature(
        &self,
        signature: &Type,
        actual_arguments: Option<&[Value]>,
    ) -> Result<AbiSignature, ResolveError> {
        AbiClassifier::new(&self.types, &self.context.target).signature(
            signature,
            None,
            actual_arguments,
        )
    }

    pub(super) fn va_passing(&self, ty: &Type) -> Result<VaPassing, ResolveError> {
        AbiClassifier::new(&self.types, &self.context.target).va_passing(ty)
    }

    pub(super) fn c_abi_signature(
        &self,
        signature: crate::sema::ctype::QualType,
        ir: &Type,
        actual_arguments: Option<&[Value]>,
        features: &[TargetFeature],
    ) -> Result<AbiSignature, ResolveError> {
        AbiClassifier::with_features(&self.types, &self.context.target, features).signature(
            ir,
            Some(signature),
            actual_arguments,
        )
    }

    pub(super) fn declaration_abi(
        &self,
        signature: crate::sema::ctype::QualType,
        ir: &Type,
        features: &[TargetFeature],
    ) -> Result<Option<AbiSignature>, ResolveError> {
        let classifier = AbiClassifier::with_features(&self.types, &self.context.target, features);
        let Type::Function {
            return_type,
            parameters,
            variadic: _,
            convention: _,
            ..
        } = ir
        else {
            return Err(ResolveError::Internal("ABI of non-function type"));
        };
        if return_type
            .iter()
            .map(|ty| &**ty)
            .chain(parameters)
            .any(|ty| classifier.is_incomplete(ty))
        {
            return Ok(None);
        }
        classifier.signature(ir, Some(signature), None).map(Some)
    }
}

#[derive(Debug, Clone)]
pub(super) struct AbiOperand {
    pub ty: Type,
    pub atomic: bool,
}

pub(super) struct AbiClassifier<'a> {
    types: &'a TypeResolver,
    target: &'a TargetInfo,
    features: &'a [TargetFeature],
}

impl<'a> AbiClassifier<'a> {
    pub(super) fn new(types: &'a TypeResolver, target: &'a TargetInfo) -> Self {
        Self::with_features(types, target, &[])
    }

    pub(super) fn with_features(
        types: &'a TypeResolver,
        target: &'a TargetInfo,
        features: &'a [TargetFeature],
    ) -> Self {
        Self {
            types,
            target,
            features,
        }
    }

    fn va_passing(&self, ty: &Type) -> Result<VaPassing, ResolveError> {
        let operand = AbiOperand {
            ty: ty.clone(),
            atomic: false,
        };
        let convention = self.abi_convention(true, CallConv::C);
        if !matches!(
            convention,
            AbiConvention::SysV64
                | AbiConvention::X86Cdecl
                | AbiConvention::Aapcs64
                | AbiConvention::Aapcs32
                | AbiConvention::Aapcs32HardFloat
        ) || !self.is_record_or_complex(ty)
            || matches!(self.types.unaliased(ty), Type::Complex(_))
            || (convention != AbiConvention::SysV64 && self.contains_vector(ty))
        {
            return Ok(VaPassing::Scalar);
        }
        let layout = self.layout(&operand)?;
        if matches!(
            convention,
            AbiConvention::X86Cdecl | AbiConvention::Aapcs32 | AbiConvention::Aapcs32HardFloat
        ) {
            return Ok(VaPassing::Memory);
        }
        if convention == AbiConvention::Aapcs64 {
            let homogeneous = self
                .homogeneous_type(
                    ty,
                    HfaView::c_compiler(convention, self.types.flavor().is_gcc()),
                )
                .and_then(|members| Some((members.format?, members.count)));
            return Ok(match homogeneous {
                Some((format, count)) => VaPassing::Homogeneous {
                    count: u8::try_from(count).map_err(|_| {
                        ResolveError::Internal("homogeneous aggregate has more than 4 members")
                    })?,
                    width: u8::try_from(
                        self.types
                            .qualified_storage(Type::Numeric(NumericType::Float(format)), false)?
                            .size_bytes,
                    )
                    .map_err(|_| {
                        ResolveError::Internal("homogeneous aggregate member wider than 255 bytes")
                    })?,
                },
                None if layout.size_bytes > 16 => VaPassing::Indirect,
                None => VaPassing::Registers(vec![
                    VaClass::Integer;
                    layout.size_bytes.div_ceil(8) as usize
                ]),
            });
        }
        let mut leaves = Vec::new();
        if layout.size_bytes > 16 || !self.sysv_leaves(ty, 0, LeafView::C, &mut leaves)? {
            return Ok(VaPassing::Memory);
        }
        Ok(match sysv_classify(&leaves, layout.size_bytes, false) {
            Some(SysvShape::Chunks(chunks)) => {
                let classes = chunks
                    .into_iter()
                    .map(|chunk| match chunk {
                        AbiChunk::Integer(_) => Some(VaClass::Integer),
                        AbiChunk::Float(FloatType::F128) => Some(VaClass::SseWide),
                        AbiChunk::Float(_)
                        | AbiChunk::FloatPair(_)
                        | AbiChunk::FloatQuad(_)
                        | AbiChunk::Vector { .. } => Some(VaClass::Sse),
                    })
                    .collect::<Option<Vec<_>>>();
                classes.map_or(VaPassing::Memory, VaPassing::Registers)
            }
            _ => VaPassing::Memory,
        })
    }

    fn signature(
        &self,
        signature: &Type,
        c_signature: Option<crate::sema::ctype::QualType>,
        actual_arguments: Option<&[Value]>,
    ) -> Result<AbiSignature, ResolveError> {
        let Type::Function {
            return_type,
            parameters,
            variadic,
            convention,
            ..
        } = signature
        else {
            return Err(ResolveError::Internal("ABI of non-function type"));
        };
        let c_parts = c_signature.and_then(|q| self.types.ctypes.function_parts(q));
        let atomic_result = c_parts.is_some_and(|(ret, ..)| self.types.ctypes.quals(ret).is_atomic);
        let atomic_arguments = |index: usize| {
            c_parts.is_some_and(|(_, params, ..)| {
                params
                    .get(index)
                    .is_some_and(|param| self.types.ctypes.quals(*param).is_atomic)
            })
        };
        let argument_types: Vec<_> = actual_arguments
            .map_or_else(
                || parameters.clone(),
                |values| values.iter().map(|value| value.ty.clone()).collect(),
            )
            .into_iter()
            .enumerate()
            .map(|(index, ty)| AbiOperand {
                ty,
                atomic: atomic_arguments(index),
            })
            .collect();
        let result = return_type.as_deref().map(|ty| AbiOperand {
            ty: ty.clone(),
            atomic: atomic_result,
        });
        self.classify_signature(
            result.as_ref(),
            &argument_types,
            *variadic,
            parameters.len(),
            *convention,
        )
    }

    // gcc and clang pass a transparent union as its first member
    fn transparent_first_member(&self, ty: &Type) -> Option<AbiOperand> {
        let Type::Defined(id) = self.types.unaliased(ty) else {
            return None;
        };
        if !self.types.transparent_unions.contains(&id) {
            return None;
        }
        let TypeDefinitionKind::Record {
            fields: Some(fields),
            ..
        } = &self.types.definitions[id.0 as usize].kind
        else {
            return None;
        };
        fields.first().map(|field| AbiOperand {
            ty: field.ty.clone(),
            atomic: false,
        })
    }

    pub(super) fn is_incomplete(&self, ty: &Type) -> bool {
        let Type::Defined(id) = ty else {
            return false;
        };
        match &self.types.definitions[id.0 as usize].kind {
            TypeDefinitionKind::Alias(inner) => self.is_incomplete(inner),
            TypeDefinitionKind::Record { fields, .. } => fields.is_none(),
            TypeDefinitionKind::Enum { .. } => false,
        }
    }

    pub(super) fn declaration_parts(
        &self,
        return_type: Option<&AbiOperand>,
        parameters: &[AbiOperand],
        variadic: bool,
        calling: CallConv,
    ) -> Result<Option<AbiSignature>, ResolveError> {
        if return_type
            .into_iter()
            .chain(parameters)
            .any(|operand| self.is_incomplete(&operand.ty))
        {
            return Ok(None);
        }
        self.classify_signature(return_type, parameters, variadic, parameters.len(), calling)
            .map(Some)
    }

    pub(super) fn classify_signature(
        &self,
        return_type: Option<&AbiOperand>,
        parameters: &[AbiOperand],
        variadic: bool,
        fixed_count: usize,
        calling: CallConv,
    ) -> Result<AbiSignature, ResolveError> {
        let (calling, sse_attribute) = calling.split_sse_regparm();
        let convention = self.abi_convention(variadic, calling);
        let operands: Vec<AbiOperand> = parameters
            .iter()
            .enumerate()
            .map(|(index, operand)| {
                (index < fixed_count)
                    .then(|| self.transparent_first_member(&operand.ty))
                    .flatten()
                    .unwrap_or_else(|| operand.clone())
            })
            .collect();
        if calling == CallConv::X86Vectorcall {
            let (arguments, result) = match convention {
                AbiConvention::SysV64 | AbiConvention::Win64 => {
                    self.x64_vectorcall_parts(return_type, &operands, convention)?
                }
                _ => self.x86_vectorcall_parts(return_type, &operands, convention)?,
            };
            let register_order = match convention {
                AbiConvention::X86Cdecl | AbiConvention::X86Win32 => {
                    self.fastcall_registers(convention, calling, false, &operands, &arguments)?
                }
                _ => Vec::new(),
            };
            return Ok(AbiSignature {
                convention,
                calling,
                regparm: 0,
                sse_regparm: false,
                result_register: false,
                skipped_registers: Vec::new(),
                stack_padding: Vec::new(),
                register_order,
                arguments,
                result,
            });
        }
        let mut arm_vfp = ArmVfpRegisters::default();
        let mut free_vector_registers = WIN32_VECTOR_REGISTERS;
        let mut arguments = operands
            .iter()
            .enumerate()
            .map(|(index, operand)| -> Result<AbiPass, ResolveError> {
                let pass = self.abi_pass(operand, false, convention)?;
                if index < fixed_count
                    && pass == AbiPass::NativeC
                    && let Some(chunks) = self.x86_expanded_record(operand, convention, calling)?
                {
                    return Ok(AbiPass::Coerce(chunks));
                }
                if convention == AbiConvention::Aapcs32HardFloat && self.types.flavor().is_gcc() {
                    self.arm_vfp_argument(index, operand, pass, &mut arm_vfp)
                } else if convention == AbiConvention::X86Win32 {
                    self.win32_argument(
                        operand,
                        pass,
                        index < fixed_count,
                        &mut free_vector_registers,
                    )
                } else if convention == AbiConvention::WinArm64
                    && variadic
                    && index >= fixed_count
                    && (operand.atomic && matches!(pass, AbiPass::Coerce(_))
                        || self.rust_passes_in_float_registers(&operand.ty))
                {
                    let layout = self.layout(operand)?;
                    Ok(if layout.size_bytes <= 16 {
                        integer_chunks(layout.size_bytes, 64)
                    } else {
                        AbiPass::ByReference {
                            align: layout.alignment_bytes,
                        }
                    })
                } else {
                    Ok(pass)
                }
            })
            .collect::<Result<Vec<_>, _>>()?;
        let result = match return_type {
            Some(operand) => self.abi_pass(operand, true, convention)?,
            None => AbiPass::Void,
        };
        let regparm = match (convention, calling) {
            (_, CallConv::X86Regparm { count, .. }) => count,
            (
                AbiConvention::X86Cdecl | AbiConvention::X86Win32,
                CallConv::C | CallConv::X86Stdcall,
            ) if !variadic => self.target.abi.default_regparm,
            #[expect(
                slate::sensitive_wildcard,
                reason = "-mregparm reaches only non-variadic cdecl and stdcall signatures on i686; every other convention passes none"
            )]
            _ => 0,
        };
        let crate_regparm = match calling {
            CallConv::C | CallConv::X86Stdcall | CallConv::X86Regparm { .. } if !variadic => {
                self.target.abi.default_regparm
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "rustc's -Zregparm reaches only its non-variadic C and stdcall ABIs"
            )]
            _ => 0,
        };
        let (result_register, skipped_registers) = if self.types.flavor().is_gcc()
            && matches!(
                convention,
                AbiConvention::Aapcs32 | AbiConvention::Aapcs32HardFloat
            ) {
            let core = u64::from(self.arm_result_in_memory(return_type, &result, convention)?);
            let skipped = self.arm_core_skips(core, &operands, &mut arguments, &arm_vfp)?;
            (false, skipped)
        } else if convention != AbiConvention::X86Cdecl {
            (false, Vec::new())
        } else if calling == CallConv::X86Fastcall {
            let gcc = self.types.flavor().is_gcc();
            (
                gcc && self.x86_result_in_memory(return_type, &result)?,
                Vec::new(),
            )
        } else if calling == CallConv::X86Thiscall && self.types.flavor().is_gcc() {
            self.gcc_this_register(return_type, &result, &operands, &mut arguments)?
        } else {
            self.regparm_registers(
                (regparm, crate_regparm),
                return_type,
                &result,
                &operands,
                &mut arguments,
            )?
        };
        let register_order = if calling == CallConv::X86Fastcall {
            self.fastcall_registers(convention, calling, result_register, &operands, &arguments)?
        } else {
            arm_vfp.order()
        };
        let mut stack_padding = Vec::new();
        if convention == AbiConvention::X86Cdecl
            && self.types.flavor().is_gcc()
            && calling != CallConv::X86Fastcall
            && operands
                .iter()
                .any(|operand| self.gcc_x86_stack_align(&operand.ty) > 4)
        {
            let stacked = self.gcc_x86_stacked(
                calling,
                regparm,
                variadic,
                (result_register, !skipped_registers.is_empty()),
                &operands,
                &arguments,
            )?;
            let hidden = self.x86_result_in_memory(return_type, &result)? && !result_register;
            let mut offset = if hidden { 4 } else { 0 };
            for (index, operand) in operands.iter().enumerate() {
                if !stacked[index] {
                    continue;
                }
                let align = self.gcc_x86_stack_align(&operand.ty);
                let padding = u64::next_multiple_of(offset, align) - offset;
                let quad = matches!(
                    self.types.unaliased(&operand.ty),
                    Type::Numeric(NumericType::Float(FloatType::F128))
                );
                // llvm callers miscount what a callee pops when an argument is 16-byte aligned
                let split = quad && !variadic && calling != CallConv::C;
                if split {
                    arguments[index] = AbiPass::Coerce(vec![AbiChunk::Float(FloatType::F32); 4]);
                }
                if padding > 0 && (split || self.is_record_or_complex(&operand.ty)) {
                    stack_padding.push(SkippedRegisters {
                        argument: index as u32,
                        count: (padding / 4) as u8,
                    });
                }
                offset += padding + self.layout(operand)?.size_bytes.next_multiple_of(4);
            }
        }
        let sse_float = |operand: &AbiOperand| {
            matches!(
                self.types.unaliased(&operand.ty),
                Type::Numeric(NumericType::Float(FloatType::F32 | FloatType::F64))
            )
        };
        let sse_regparm = (sse_attribute || self.target.abi.sse_regparm)
            && (return_type.is_some_and(sse_float)
                || !variadic && operands.iter().take(fixed_count).any(sse_float));
        Ok(AbiSignature {
            convention,
            calling,
            regparm,
            sse_regparm,
            result_register,
            skipped_registers,
            stack_padding,
            register_order,
            arguments,
            result,
        })
    }

    fn abi_convention(&self, variadic: bool, calling: CallConv) -> AbiConvention {
        match (calling, self.target.profile.convention) {
            (CallConv::Win64, AbiConvention::Aapcs64) => return AbiConvention::WinArm64,
            (CallConv::Win64, _) => return AbiConvention::Win64,
            (CallConv::SysV64, _) => return AbiConvention::SysV64,
            (CallConv::Aapcs, _) => return AbiConvention::Aapcs32,
            (CallConv::AapcsVfp, _) if variadic => return AbiConvention::Aapcs32,
            (CallConv::AapcsVfp, _) => return AbiConvention::Aapcs32HardFloat,
            #[expect(
                slate::sensitive_wildcard,
                reason = "only ms_abi, sysv_abi and pcs switch the platform argument classification; the rest use the target's"
            )]
            _ => {}
        }
        match self.target.profile.convention {
            AbiConvention::Aapcs32 if !variadic && self.target.isa.arm_hard_float() => {
                AbiConvention::Aapcs32HardFloat
            }
            convention => convention,
        }
    }

    fn x64_vectorcall_parts(
        &self,
        return_type: Option<&AbiOperand>,
        arguments: &[AbiOperand],
        convention: AbiConvention,
    ) -> Result<(Vec<AbiPass>, AbiPass), ResolveError> {
        if convention == AbiConvention::SysV64 {
            let arguments = arguments
                .iter()
                .map(|operand| self.sysv_vectorcall_pass(operand, false))
                .collect::<Result<_, _>>()?;
            let result = match return_type {
                Some(operand) => self.sysv_vectorcall_pass(operand, true)?,
                None => AbiPass::Void,
            };
            return Ok((arguments, result));
        }
        let result = match return_type {
            Some(operand) => match self.vectorcall_hva(operand)? {
                Some(chunks) => AbiPass::Coerce(chunks),
                None => self.abi_pass(operand, true, convention)?,
            },
            None => AbiPass::Void,
        };
        let hvas = arguments
            .iter()
            .map(|operand| self.vectorcall_hva(operand))
            .collect::<Result<Vec<_>, _>>()?;
        let mut free_vector_registers = VECTORCALL_VECTOR_REGISTERS;
        for (operand, hva) in arguments
            .iter()
            .zip(&hvas)
            .take(VECTORCALL_VECTOR_REGISTERS)
        {
            if hva.is_none()
                && free_vector_registers > 0
                && self.vectorcall_register_type(&operand.ty)?.is_some()
            {
                free_vector_registers -= 1;
            }
        }
        let arguments = arguments
            .iter()
            .zip(hvas)
            .map(|(operand, hva)| -> Result<AbiPass, ResolveError> {
                let Some(chunks) = hva else {
                    return self.abi_pass(operand, false, convention);
                };
                if free_vector_registers >= chunks.len() {
                    free_vector_registers -= chunks.len();
                    return Ok(AbiPass::Coerce(chunks));
                }
                let pass = AbiPass::ByReference {
                    align: self.layout(operand)?.alignment_bytes,
                };
                Ok(if pass == self.rust_win64_pass(operand, false)? {
                    AbiPass::NativeC
                } else {
                    pass
                })
            })
            .collect::<Result<_, _>>()?;
        Ok((arguments, result))
    }

    fn x86_vectorcall_parts(
        &self,
        return_type: Option<&AbiOperand>,
        arguments: &[AbiOperand],
        convention: AbiConvention,
    ) -> Result<(Vec<AbiPass>, AbiPass), ResolveError> {
        let result = match return_type {
            Some(operand) => match self.vectorcall_hva(operand)? {
                Some(chunks) => AbiPass::Coerce(chunks),
                None => self.abi_pass(operand, true, convention)?,
            },
            None => AbiPass::Void,
        };
        let mut free_vector_registers = VECTORCALL_VECTOR_REGISTERS;
        let mut preassigned = Vec::with_capacity(arguments.len());
        for operand in arguments {
            let takes_register = free_vector_registers > 0
                && !operand.atomic
                && self.vectorcall_register_type(&operand.ty)?.is_some();
            free_vector_registers -= usize::from(takes_register);
            preassigned.push(takes_register);
        }
        let arguments = arguments
            .iter()
            .zip(preassigned)
            .map(|(operand, preassigned)| -> Result<AbiPass, ResolveError> {
                let by_reference = || -> Result<AbiPass, ResolveError> {
                    Ok(AbiPass::ByReference {
                        align: self.layout(operand)?.alignment_bytes,
                    })
                };
                if preassigned {
                    return self.abi_pass(operand, false, convention);
                }
                if let Some(chunks) = self.vectorcall_hva(operand)? {
                    if free_vector_registers < chunks.len() {
                        return by_reference();
                    }
                    free_vector_registers -= chunks.len();
                    return Ok(AbiPass::Coerce(chunks));
                }
                if !operand.atomic
                    && self.is_vector(&operand.ty)
                    && self.vectorcall_register_type(&operand.ty)?.is_some()
                {
                    return by_reference();
                }
                let pass = self.abi_pass(operand, false, convention)?;
                if convention == AbiConvention::X86Win32 {
                    if pass == AbiPass::NativeC
                        && self
                            .types
                            .required_alignment(&operand.ty)
                            .is_some_and(|align| align > 4)
                    {
                        return by_reference();
                    }
                    self.win32_argument(operand, pass, true, &mut free_vector_registers)
                } else {
                    Ok(pass)
                }
            })
            .collect::<Result<_, _>>()?;
        Ok((arguments, result))
    }

    fn sysv_vectorcall_pass(
        &self,
        operand: &AbiOperand,
        result: bool,
    ) -> Result<AbiPass, ResolveError> {
        match self.types.unaliased(&operand.ty) {
            Type::Numeric(NumericType::Integer {
                width: 128,
                bit_precise: false,
                ..
            }) => return Ok(AbiPass::Coerce(vec![AbiChunk::Integer(64); 2])),
            Type::Numeric(NumericType::Float(FloatType::F128)) => {
                return Ok(AbiPass::Coerce(vec![AbiChunk::Float(FloatType::F128)]));
            }
            _ => {}
        }
        let c = match self.abi_pass(operand, result, AbiConvention::SysV64)? {
            AbiPass::NativeC => {
                let layout = self.layout(operand)?;
                let shape = if layout.size_bytes > 16 {
                    Some(SysvShape::Memory)
                } else {
                    self.sysv_c_shape(
                        &operand.ty,
                        layout.size_bytes,
                        self.flexible_in_memory(&operand.ty),
                        result,
                    )?
                };
                let Some(shape) = shape else {
                    return Ok(AbiPass::NativeC);
                };
                sysv_pass(shape, layout.alignment_bytes, result)
            }
            pass if self.is_record_or_complex(&operand.ty) => pass,
            pass => return Ok(pass),
        };
        Ok(if c == self.rust_win64_pass(operand, result)? {
            AbiPass::NativeC
        } else {
            c
        })
    }

    fn rust_win64_pass(&self, operand: &AbiOperand, result: bool) -> Result<AbiPass, ResolveError> {
        let layout = self.layout(operand)?;
        let align = layout.alignment_bytes;
        Ok(match layout.size_bytes {
            0 if result => AbiPass::Void,
            size @ (1 | 2 | 4 | 8) => AbiPass::Coerce(vec![AbiChunk::Integer((size * 8) as u32)]),
            _ if result => AbiPass::SRet { align },
            _ => AbiPass::ByReference { align },
        })
    }

    fn vectorcall_hva(&self, operand: &AbiOperand) -> Result<Option<Vec<AbiChunk>>, ResolveError> {
        if operand.atomic || !self.is_record_or_complex(&operand.ty) {
            return Ok(None);
        }
        let mut base = None;
        let Some(count) = self.hva_members(&operand.ty, &mut base)? else {
            return Ok(None);
        };
        Ok(base.map(|(chunk, _)| vec![chunk; count]))
    }

    fn hva_members(
        &self,
        ty: &Type,
        base: &mut Option<(AbiChunk, u64)>,
    ) -> Result<Option<usize>, ResolveError> {
        let count = match self.types.unaliased(ty) {
            Type::Array {
                element,
                length: Some(length),
            } if length > 0 => self
                .hva_members(&element, base)?
                .zip(usize::try_from(length).ok())
                .and_then(|(count, length)| count.checked_mul(length)),
            Type::Defined(id) => {
                let TypeDefinitionKind::Record {
                    kind,
                    fields: Some(fields),
                    ..
                } = &self.types.definitions[id.0 as usize].kind
                else {
                    return Ok(None);
                };
                let mut members = 0;
                for field in fields {
                    if field.bit_width.is_some() {
                        return Ok(None);
                    }
                    let mut element = self.types.unaliased(&field.ty);
                    while let Type::Array {
                        element: inner,
                        length: Some(length),
                    } = &element
                    {
                        if *length == 0 {
                            return Ok(None);
                        }
                        element = self.types.unaliased(inner);
                    }
                    if self.is_empty_record(&element) {
                        continue;
                    }
                    let Some(field_members) = self.hva_members(&field.ty, base)? else {
                        return Ok(None);
                    };
                    members = match kind {
                        RecordKind::Struct => members + field_members,
                        RecordKind::Union => members.max(field_members),
                    };
                }
                let Some((_, base_size)) = *base else {
                    return Ok(None);
                };
                let size = self.types.qualified_storage(ty.clone(), false)?.size_bytes;
                (base_size * members as u64 == size).then_some(members)
            }
            Type::Complex(component) => {
                self.hva_base(&Type::Numeric(component), base)?.then_some(2)
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "every type that aggregates members is listed; any other type is one member, and vectorcall_register_type decides whether it is a register type"
            )]
            other => self.hva_base(&other, base)?.then_some(1),
        };
        Ok(count.filter(|count| (1..=4).contains(count)))
    }

    fn hva_base(
        &self,
        ty: &Type,
        base: &mut Option<(AbiChunk, u64)>,
    ) -> Result<bool, ResolveError> {
        let Some((chunk, size)) = self.vectorcall_register_type(ty)? else {
            return Ok(false);
        };
        let is_vector = |chunk: &AbiChunk| matches!(chunk, AbiChunk::Vector { .. });
        Ok(match base {
            Some((existing, existing_size)) => {
                *existing_size == size && is_vector(existing) == is_vector(&chunk)
            }
            None => {
                *base = Some((chunk, size));
                true
            }
        })
    }

    fn vectorcall_register_type(&self, ty: &Type) -> Result<Option<(AbiChunk, u64)>, ResolveError> {
        let chunk = match self.types.unaliased(ty) {
            Type::Numeric(NumericType::Float(format))
                if !format.is_decimal() && format != FloatType::F80 =>
            {
                AbiChunk::Float(format)
            }
            Type::Vector {
                element,
                lanes,
                scalable: _,
                ..
            } => AbiChunk::Vector { element, lanes },
            Type::Numeric(_)
            | Type::Void
            | Type::Bool
            | Type::Complex(_)
            | Type::Imaginary(_)
            | Type::FixedPoint(_)
            | Type::VaList
            | Type::Sizeless(_)
            | Type::Defined(_)
            | Type::Pointer { .. }
            | Type::BlockPointer { .. }
            | Type::Array { .. }
            | Type::VariableArray { .. }
            | Type::Function { .. } => return Ok(None),
        };
        let size = self.types.qualified_storage(ty.clone(), false)?.size_bytes;
        Ok(
            (matches!(chunk, AbiChunk::Float(_)) || matches!(size, 16 | 32 | 64))
                .then_some((chunk, size)),
        )
    }

    fn flexible_in_memory(&self, ty: &Type) -> bool {
        !self.types.flavor().is_gcc() && self.has_flexible_record(ty)
    }

    fn has_flexible_record(&self, ty: &Type) -> bool {
        matches!(
            self.types.unaliased(ty),
            Type::Defined(id) if matches!(
                &self.types.definitions[id.0 as usize].kind,
                TypeDefinitionKind::Record { fields: Some(fields), .. } if self.has_flexible_array(fields)
            )
        )
    }

    fn has_flexible_array(&self, fields: &[Span<Field>]) -> bool {
        fields.iter().any(|field| {
            matches!(
                self.types.unaliased(&field.ty),
                Type::Array { length: None, .. }
            ) || self.has_flexible_record(&field.ty)
        })
    }

    fn arm_vfp_shape(&self, operand: &AbiOperand) -> Result<Option<VfpShape>, ResolveError> {
        let ty = &operand.ty;
        let shape = |width, count| VfpShape {
            width,
            count,
            half_record: false,
        };
        Ok(match self.types.unaliased(ty) {
            Type::Complex(NumericType::Float(format)) => {
                Some(shape(if format == FloatType::F64 { 2 } else { 1 }, 2))
            }
            Type::Vector { .. } => match self.layout(operand)?.size_bytes {
                8 => Some(shape(2, 1)),
                16 => Some(shape(4, 1)),
                _ => None,
            },
            _ => {
                let view = HfaView::c_compiler(AbiConvention::Aapcs32HardFloat, true);
                let size = self.layout(operand)?.size_bytes;
                match self.homogeneous_type(ty, view) {
                    Some(HfaMembers {
                        format: Some(format),
                        count,
                    }) if count > 0 && self.unpadded_members(format, count, size) => {
                        Some(VfpShape {
                            half_record: format == FloatType::F16 && count > 1,
                            ..shape(if format == FloatType::F64 { 2 } else { 1 }, count)
                        })
                    }
                    _ => None,
                }
            }
        })
    }

    fn arm_vfp_argument(
        &self,
        index: usize,
        operand: &AbiOperand,
        pass: AbiPass,
        registers: &mut ArmVfpRegisters,
    ) -> Result<AbiPass, ResolveError> {
        let Some(VfpShape {
            width,
            count,
            half_record,
        }) = self.arm_vfp_shape(operand)?
        else {
            return Ok(pass);
        };
        let slots = width * count;
        for start in (0..=16 - slots).step_by(width) {
            let mask = ((1u16 << slots) - 1) << start;
            if registers.used & mask == 0 {
                let below = (1u16 << start) - 1;
                registers.backfilled |= half_record && !registers.used & below != 0;
                registers.used |= mask;
                registers.placed.push((start, slots, index as u32));
                return Ok(pass);
            }
        }
        let unused = registers.unused();
        registers.used = u16::MAX;
        registers.stacked.push(index);
        let underaligned_double = width == 2
            && self
                .types
                .member_alignment(&operand.ty)
                .is_some_and(|align| align < 8);
        if half_record || underaligned_double {
            return Ok(AbiPass::ArmVfpStack { unused });
        }
        Ok(pass)
    }

    fn arm_result_in_memory(
        &self,
        return_type: Option<&AbiOperand>,
        result: &AbiPass,
        convention: AbiConvention,
    ) -> Result<bool, ResolveError> {
        let Some(operand) = return_type else {
            return Ok(false);
        };
        if matches!(result, AbiPass::SRet { .. }) {
            return Ok(true);
        }
        let size = self.layout(operand)?.size_bytes;
        let limit = if self.is_vector(&operand.ty) {
            16
        } else if self.is_record_or_complex(&self.types.unaliased(&operand.ty)) {
            4
        } else {
            return Ok(false);
        };
        Ok(size > limit
            && !(convention == AbiConvention::Aapcs32HardFloat
                && self.arm_vfp_shape(operand)?.is_some()))
    }

    // gcc aligns an odd number of words to a register pair, which no rust type spells
    fn arm_core_skips(
        &self,
        mut core: u64,
        operands: &[AbiOperand],
        arguments: &mut [AbiPass],
        vfp: &ArmVfpRegisters,
    ) -> Result<Vec<SkippedRegisters>, ResolveError> {
        let mut stack = 0u64;
        let mut skips = Vec::new();
        for (index, (operand, pass)) in operands.iter().zip(arguments).enumerate() {
            if vfp
                .placed
                .iter()
                .any(|&(_, _, placed)| placed as usize == index)
            {
                continue;
            }
            let (words, align) = self.arm_core_words(operand, pass)?;
            if vfp.stacked.contains(&index) {
                stack = stack.next_multiple_of(align) + words;
                continue;
            }
            if words == 0 {
                let position = if core < 4 { &mut core } else { &mut stack };
                let skipped = position.next_multiple_of(align) - *position;
                *position += skipped;
                if skipped > 0 {
                    skips.push(SkippedRegisters {
                        argument: index as u32,
                        count: skipped as u8,
                    });
                }
                continue;
            }
            let start = core.next_multiple_of(align);
            let skipped = if start + words <= 4 || start < 4 && stack == 0 {
                let skipped = start - core;
                stack += (start + words).saturating_sub(4);
                core = (start + words).min(4);
                skipped
            } else {
                let misaligned = stack.next_multiple_of(align) - stack;
                let skipped = if misaligned == 0 {
                    start - core
                } else {
                    4 - core + misaligned
                };
                stack += misaligned + words;
                core = 4;
                skipped
            };
            if align == 2 && !words.is_multiple_of(2) {
                *pass = AbiPass::Coerce(vec![AbiChunk::Integer(32); words as usize]);
                if skipped > 0 {
                    skips.push(SkippedRegisters {
                        argument: index as u32,
                        count: skipped as u8,
                    });
                }
            }
        }
        Ok(skips)
    }

    fn arm_core_words(
        &self,
        operand: &AbiOperand,
        pass: &AbiPass,
    ) -> Result<(u64, u64), ResolveError> {
        if matches!(pass, AbiPass::ByReference { .. }) {
            return Ok((1, 1));
        }
        let layout = self.layout(operand)?;
        let align = self
            .types
            .member_alignment(&operand.ty)
            .unwrap_or(layout.alignment_bytes.into());
        Ok((
            layout.size_bytes.div_ceil(4),
            if align >= 8 { 2 } else { 1 },
        ))
    }

    fn x86_result_in_memory(
        &self,
        return_type: Option<&AbiOperand>,
        result: &AbiPass,
    ) -> Result<bool, ResolveError> {
        let Some(operand) = return_type else {
            return Ok(false);
        };
        Ok(match result {
            AbiPass::SRet { .. } => true,
            AbiPass::Void => false,
            _ => match self.types.unaliased(&operand.ty) {
                Type::Complex(_) => self.layout(operand)?.size_bytes > 8,
                Type::Numeric(NumericType::Float(FloatType::F128 | FloatType::D128)) => true,
                Type::Numeric(NumericType::Integer {
                    width: 65..,
                    bit_precise: true,
                    ..
                }) => true,
                ty => {
                    self.is_record_or_complex(&ty)
                        && !(self.target.abi.struct_return == Some(StructReturn::Registers)
                            && matches!(self.layout(operand)?.size_bytes, 0 | 1 | 2 | 4 | 8))
                }
            },
        })
    }

    fn fastcall_registers(
        &self,
        convention: AbiConvention,
        calling: CallConv,
        result_register: bool,
        operands: &[AbiOperand],
        arguments: &[AbiPass],
    ) -> Result<Vec<Option<u32>>, ResolveError> {
        let gcc = self.types.flavor().is_gcc();
        let available = FASTCALL_REGISTERS - usize::from(result_register);
        let mut free = available;
        let mut assigned: Vec<Option<u32>> = Vec::new();
        let mut rust_free = available;
        let mut rust_assigned = Vec::new();
        let mut integers = Vec::new();
        for (index, (operand, pass)) in operands.iter().zip(arguments).enumerate() {
            let index = index as u32;
            let by_reference = matches!(pass, AbiPass::ByReference { .. });
            let words = if by_reference {
                1
            } else {
                self.layout(operand)?.size_bytes.div_ceil(4) as usize
            };
            let aggregate = !by_reference && self.is_record_or_complex(&operand.ty);
            if words == 0
                || matches!(pass, AbiPass::Coerce(_))
                || !aggregate && !by_reference && self.gcc_float_mode(&operand.ty)?
            {
                continue;
            }
            if !aggregate {
                integers.push((index, words));
                if words <= rust_free {
                    rust_free -= words;
                    if words == 1 {
                        rust_assigned.push(Some(index));
                    }
                } else {
                    rust_free = 0;
                }
                if words == 1 {
                    if free > 0 {
                        free -= 1;
                        assigned.push(Some(index));
                    }
                    continue;
                }
                if !gcc {
                    continue;
                }
            } else if convention == AbiConvention::X86Win32
                || self.regparm_words(operand, &AbiPass::NativeC)? == 0
            {
                continue;
            }
            if words > free {
                free = 0;
                continue;
            }
            free -= words;
            let burned = if gcc {
                words
            } else {
                usize::from(words == 1 && free > 0 && self.x86_expands(operand)?)
            };
            assigned.resize(assigned.len() + burned, None);
        }
        // clang's padding counts toward the size in a vectorcall symbol
        while calling != CallConv::X86Vectorcall && assigned.last() == Some(&None) {
            assigned.pop();
        }
        if assigned == rust_assigned {
            return Ok(Vec::new());
        }
        let next = integers
            .iter()
            .find(|(index, _)| !assigned.contains(&Some(*index)));
        if matches!(next, Some((_, 1))) {
            assigned.resize(available, None);
        }
        Ok(assigned)
    }

    fn x86_expands(&self, operand: &AbiOperand) -> Result<bool, ResolveError> {
        let Some((_, fields)) = self.complete_record(&operand.ty) else {
            return Ok(false);
        };
        let size = self.layout(operand)?.size_bytes;
        Ok(!operand.atomic && self.x86_expanded_members(fields, size)?.is_some())
    }

    fn regparm_registers(
        &self,
        (count, crate_count): (u8, u8),
        return_type: Option<&AbiOperand>,
        result: &AbiPass,
        operands: &[AbiOperand],
        arguments: &mut [AbiPass],
    ) -> Result<(bool, Vec<SkippedRegisters>), ResolveError> {
        if count == 0 && crate_count == 0 {
            return Ok((false, Vec::new()));
        }
        let result_register = count != 0 && self.x86_result_in_memory(return_type, result)?;
        let mut free = u64::from(count) - u64::from(result_register);
        // clang's count can run ahead of the registers it fills, which are the ones rustc counts
        let mut unfilled = u64::from(count.max(crate_count)) - u64::from(result_register);
        let mut skipped = Vec::new();
        for (index, (operand, pass)) in operands.iter().zip(arguments).enumerate() {
            let words = self.regparm_words(operand, pass)?;
            if words == 0 {
                continue;
            }
            // clang counts the value of a wide `_BitInt` but passes its pointer on the stack
            if words > free || matches!(pass, AbiPass::ByReference { .. }) {
                if unfilled > 0 {
                    skipped.push(SkippedRegisters {
                        argument: index as u32,
                        count: unfilled as u8,
                    });
                }
                break;
            }
            free -= words;
            let ty = self.types.unaliased(&operand.ty);
            if let Type::Numeric(NumericType::Float(format)) = ty {
                // llvm passes an `inreg` half in xmm0-xmm2
                if format == FloatType::F16 {
                    *pass = AbiPass::Coerce(vec![AbiChunk::Vector {
                        element: NumericType::Float(FloatType::F16),
                        lanes: 8,
                    }]);
                }
                continue;
            }
            unfilled -= words;
            if words > 1 || self.is_record_or_complex(&ty) {
                *pass = AbiPass::Coerce(vec![AbiChunk::Integer(32); words as usize]);
            }
        }
        Ok((result_register, skipped))
    }

    fn regparm_words(&self, operand: &AbiOperand, pass: &AbiPass) -> Result<u64, ResolveError> {
        match pass {
            AbiPass::Void => return Ok(0),
            AbiPass::ByReference { .. } => return Ok(1),
            _ => {}
        }
        let size = self.layout(operand)?.size_bytes;
        let stack = if self.types.flavor().is_gcc() {
            self.gcc_float_mode(&operand.ty)?
        } else {
            self.is_vector(&operand.ty)
                || self.has_flexible_record(&operand.ty)
                || matches!(
                    (self.single_float_element(&operand.ty), size),
                    (Some(FloatType::F32), 4) | (Some(FloatType::F64), 8)
                )
        };
        Ok(if stack { 0 } else { size.div_ceil(4) })
    }

    fn gcc_x86_stacked(
        &self,
        calling: CallConv,
        regparm: u8,
        variadic: bool,
        (result_register, skips): (bool, bool),
        operands: &[AbiOperand],
        arguments: &[AbiPass],
    ) -> Result<Vec<bool>, ResolveError> {
        let mut free = u64::from(regparm).saturating_sub(result_register.into());
        let mut this_register = calling == CallConv::X86Thiscall && !result_register && !skips;
        let (mut sse, mut mmx) = if variadic { (0, 0) } else { (3, 3) };
        operands
            .iter()
            .zip(arguments)
            .map(|(operand, pass)| {
                let size = self.layout(operand)?.size_bytes;
                if self.is_vector(&operand.ty) {
                    let registers = match size {
                        16 => &mut sse,
                        8 => &mut mmx,
                        _ => return Ok(true),
                    };
                    let stacked = *registers == 0;
                    *registers -= u8::from(!stacked);
                    return Ok(stacked);
                }
                if size == 0 || self.gcc_float_mode(&operand.ty)? {
                    return Ok(true);
                }
                if std::mem::take(&mut this_register) {
                    return Ok(false);
                }
                let words = self.regparm_words(operand, pass)?;
                if words > free {
                    free = 0;
                    return Ok(true);
                }
                free -= words;
                Ok(words == 0)
            })
            .collect()
    }

    // clang and rustc align every record on the stack to 4
    fn gcc_x86_stack_align(&self, ty: &Type) -> u64 {
        let align = self.natural_align(ty).unwrap_or(1);
        if align >= 16 && self.holds_sse_value(ty) {
            align
        } else {
            4
        }
    }

    fn holds_sse_value(&self, ty: &Type) -> bool {
        if self.natural_align(ty).is_none_or(|align| align < 16) {
            return false;
        }
        match self.types.unaliased(ty) {
            Type::Vector { .. } => true,
            Type::Numeric(NumericType::Float(format))
            | Type::Complex(NumericType::Float(format)) => {
                matches!(format, FloatType::F128 | FloatType::D128)
            }
            Type::Array { element, .. } => self.holds_sse_value(&element),
            Type::Defined(id) => match &self.types.definitions[id.0 as usize].kind {
                TypeDefinitionKind::Record {
                    fields: Some(fields),
                    ..
                } => fields.iter().any(|field| self.holds_sse_value(&field.ty)),
                _ => false,
            },
            #[expect(
                slate::sensitive_wildcard,
                reason = "gcc raises stack alignment only for 16-byte floats, vectors and the arrays and records holding them"
            )]
            _ => false,
        }
    }

    fn gcc_this_register(
        &self,
        return_type: Option<&AbiOperand>,
        result: &AbiPass,
        operands: &[AbiOperand],
        arguments: &mut [AbiPass],
    ) -> Result<(bool, Vec<SkippedRegisters>), ResolveError> {
        if self.x86_result_in_memory(return_type, result)? {
            return Ok((true, Vec::new()));
        }
        let mut stacked = Vec::new();
        for (index, operand) in operands.iter().enumerate() {
            let size = self.layout(operand)?.size_bytes;
            if size == 0 {
                continue;
            }
            let aggregate = self.is_record_or_complex(&operand.ty);
            if self.gcc_float_mode(&operand.ty)? {
                if aggregate {
                    stacked.push((index, stack_chunks(size)));
                }
                continue;
            }
            if aggregate || size > 4 {
                let skipped = SkippedRegisters {
                    argument: 0,
                    count: 1,
                };
                return Ok((false, vec![skipped]));
            }
            break;
        }
        // rustc would point ecx at an aggregate, so spell the ones gcc skips as floats
        for (index, chunks) in stacked {
            arguments[index] = AbiPass::Coerce(chunks);
        }
        Ok((false, Vec::new()))
    }

    fn gcc_float_mode(&self, ty: &Type) -> Result<bool, ResolveError> {
        Ok(match self.types.unaliased(ty) {
            Type::Numeric(NumericType::Float(_))
            | Type::Complex(_)
            | Type::Imaginary(_)
            | Type::Vector { .. } => true,
            Type::Array {
                element,
                length: Some(1),
            } => self.gcc_float_mode(&element)?,
            Type::Defined(_) => {
                let Some((RecordKind::Struct, fields)) = self.complete_record(ty) else {
                    return Ok(false);
                };
                let size = self.types.qualified_storage(ty.clone(), false)?.size_bytes;
                for field in fields {
                    if field.bit_width.is_none()
                        && self
                            .types
                            .qualified_storage(field.ty.clone(), field.access.atomic)?
                            .size_bytes
                            == size
                    {
                        return self.gcc_float_mode(&field.ty);
                    }
                }
                false
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "gcc gives only floats, complex values, vectors and records wrapping one a mode that takes no integer register"
            )]
            _ => false,
        })
    }

    // clang expands these records into their members, and a union into its widest member alone
    fn x86_expanded_record(
        &self,
        operand: &AbiOperand,
        convention: AbiConvention,
        calling: CallConv,
    ) -> Result<Option<Vec<AbiChunk>>, ResolveError> {
        let expands = self.types.flavor().is_clang()
            && !operand.atomic
            && matches!(
                calling,
                CallConv::C | CallConv::X86Stdcall | CallConv::X86Thiscall
            )
            && match convention {
                AbiConvention::X86Cdecl => true,
                AbiConvention::X86Win32 => self
                    .types
                    .required_alignment(&operand.ty)
                    .is_none_or(|align| align <= 4),
                _ => false,
            };
        if !expands {
            return Ok(None);
        }
        let Some((kind, fields)) = self.complete_record(&operand.ty) else {
            return Ok(None);
        };
        let size = self.layout(operand)?.size_bytes;
        let Some(members) = self.x86_expanded_members(fields, size)? else {
            return Ok(None);
        };
        let chunks = match kind {
            RecordKind::Struct => Some(members.concat()),
            RecordKind::Union => members
                .into_iter()
                .rev()
                .max_by_key(|member| chunks_size(member)),
        };
        let registers = calling == CallConv::X86Thiscall;
        Ok(chunks.filter(|chunks| registers || chunks_size(chunks) < size))
    }

    fn complete_record(&self, ty: &Type) -> Option<(RecordKind, &[Span<Field>])> {
        let Type::Defined(id) = ty else {
            return None;
        };
        match &self.types.definitions[id.0 as usize].kind {
            TypeDefinitionKind::Alias(inner) => self.complete_record(inner),
            TypeDefinitionKind::Record {
                kind,
                fields: Some(fields),
                ..
            } => Some((*kind, fields)),
            _ => None,
        }
    }

    fn x86_expanded_members(
        &self,
        fields: &[Span<Field>],
        size: u64,
    ) -> Result<Option<Vec<Vec<AbiChunk>>>, ResolveError> {
        if !(1..=16).contains(&size) {
            return Ok(None);
        }
        let mut members = Vec::new();
        for field in fields {
            if field.bit_width.is_some() || field.access.atomic {
                return Ok(None);
            }
            let Some(chunks) = self.x86_expanded_member(&field.ty)? else {
                return Ok(None);
            };
            members.push(chunks);
        }
        let total: u64 = members.iter().map(|member| chunks_size(member)).sum();
        Ok((total == size).then_some(members))
    }

    fn x86_expanded_member(&self, ty: &Type) -> Result<Option<Vec<AbiChunk>>, ResolveError> {
        let chunk = match self.types.unaliased(ty) {
            Type::Complex(component) => {
                let chunk = self.x86_expanded_member(&Type::Numeric(component))?;
                return Ok(chunk.map(|chunk| chunk.repeat(2)));
            }
            Type::Numeric(NumericType::Float(format @ (FloatType::F32 | FloatType::F64))) => {
                AbiChunk::Float(format)
            }
            Type::Numeric(NumericType::Integer {
                width: width @ (32 | 64),
                bit_precise: false,
                ..
            }) => AbiChunk::Integer(width),
            Type::Pointer { .. } | Type::BlockPointer { .. } => AbiChunk::Integer(32),
            Type::Defined(id)
                if matches!(
                    self.types.definitions[id.0 as usize].kind,
                    TypeDefinitionKind::Enum { .. }
                ) =>
            {
                match self.types.qualified_storage(ty.clone(), false)?.size_bytes {
                    size @ (4 | 8) => AbiChunk::Integer((size * 8) as u32),
                    _ => return Ok(None),
                }
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "clang expands only records of 32 and 64-bit scalars and complex values of them"
            )]
            _ => return Ok(None),
        };
        Ok(Some(vec![chunk]))
    }

    fn win32_argument(
        &self,
        operand: &AbiOperand,
        pass: AbiPass,
        fixed: bool,
        free_vector_registers: &mut usize,
    ) -> Result<AbiPass, ResolveError> {
        let by_reference = || -> Result<AbiPass, ResolveError> {
            Ok(AbiPass::ByReference {
                align: self.layout(operand)?.alignment_bytes,
            })
        };
        if pass == AbiPass::Direct && self.is_vector(&operand.ty) {
            if *free_vector_registers == 0 {
                return by_reference();
            }
            *free_vector_registers -= 1;
            return Ok(pass);
        }
        if fixed
            && pass != AbiPass::NativeC
            && !self.atomic_is_memory(operand, AbiConvention::X86Win32)
            && self
                .types
                .required_alignment(&operand.ty)
                .is_some_and(|align| align > 4)
        {
            return by_reference();
        }
        Ok(pass)
    }

    fn win32_returns_in_register(&self, ty: &Type) -> Result<bool, ResolveError> {
        let size = self.types.qualified_storage(ty.clone(), false)?.size_bytes;
        if !matches!(size, 1 | 2 | 4 | 8) {
            return Ok(false);
        }
        Ok(match ty {
            Type::Numeric(NumericType::Integer {
                bit_precise: true, ..
            }) => false,
            Type::Bool
            | Type::Numeric(_)
            | Type::Imaginary(_)
            | Type::FixedPoint(_)
            | Type::Pointer { .. }
            | Type::BlockPointer { .. }
            | Type::VaList
            | Type::Complex(_) => true,
            Type::Vector { .. } => size != 8,
            Type::Array {
                element,
                length: Some(_),
            } => self.win32_returns_in_register(element)?,
            Type::Void
            | Type::Sizeless(_)
            | Type::Array { length: None, .. }
            | Type::VariableArray { .. }
            | Type::Function { .. } => false,
            Type::Defined(id) => match &self.types.definitions[id.0 as usize].kind {
                TypeDefinitionKind::Alias(inner) => self.win32_returns_in_register(inner)?,
                TypeDefinitionKind::Enum { .. } => true,
                TypeDefinitionKind::Record {
                    fields: Some(fields),
                    ..
                } => {
                    for field in fields {
                        if matches!(field.ty, Type::Array { length: None, .. }) {
                            return Ok(false);
                        }
                        if self.is_empty_field(field) {
                            continue;
                        }
                        if !self.win32_returns_in_register(&field.ty)? {
                            return Ok(false);
                        }
                    }
                    true
                }
                TypeDefinitionKind::Record { .. } => false,
            },
        })
    }

    fn contains_vector(&self, ty: &Type) -> bool {
        match ty {
            Type::Vector { .. } => true,
            Type::Array { element, .. } => self.contains_vector(element),
            Type::Defined(id) => match &self.types.definitions[id.0 as usize].kind {
                TypeDefinitionKind::Alias(inner) => self.contains_vector(inner),
                TypeDefinitionKind::Record {
                    fields: Some(fields),
                    ..
                } => fields.iter().any(|field| self.contains_vector(&field.ty)),
                _ => false,
            },
            #[expect(
                slate::sensitive_wildcard,
                reason = "every type that can hold a vector by value is listed: vectors, arrays, aliases and records"
            )]
            _ => false,
        }
    }

    fn is_vector(&self, ty: &Type) -> bool {
        match ty {
            Type::Vector { .. } => true,
            Type::Defined(id) => matches!(
                &self.types.definitions[id.0 as usize].kind,
                TypeDefinitionKind::Alias(inner) if self.is_vector(inner)
            ),
            #[expect(
                slate::sensitive_wildcard,
                reason = "a vector or an alias of one; Defined is listed only to look through aliases"
            )]
            _ => false,
        }
    }

    fn is_empty_field(&self, field: &Field) -> bool {
        field.name.is_none() && field.bit_width.is_some() || self.is_empty_record(&field.ty)
    }

    fn is_empty_record(&self, ty: &Type) -> bool {
        match ty {
            Type::Array {
                length: Some(0), ..
            } => true,
            Type::Array { element, .. } => self.is_empty_record(element),
            Type::Defined(id) => match &self.types.definitions[id.0 as usize].kind {
                TypeDefinitionKind::Alias(inner) => self.is_empty_record(inner),
                TypeDefinitionKind::Record {
                    fields: Some(fields),
                    ..
                } => fields.iter().all(|field| self.is_empty_field(field)),
                _ => false,
            },
            #[expect(
                slate::sensitive_wildcard,
                reason = "only arrays and records can have no data bytes; every other type has a nonzero size"
            )]
            _ => false,
        }
    }

    fn layout(
        &self,
        operand: &AbiOperand,
    ) -> Result<crate::target_info::StorageLayout, ResolveError> {
        self.types
            .qualified_storage(operand.ty.clone(), operand.atomic)
    }

    fn atomic_is_memory(&self, operand: &AbiOperand, convention: AbiConvention) -> bool {
        if !operand.atomic || !matches!(self.types.flavor(), CompilerFlavor::Clang) {
            return false;
        }
        if !matches!(
            convention,
            AbiConvention::SysV64 | AbiConvention::X86Cdecl | AbiConvention::X86Win32
        ) {
            return false;
        }
        self.is_record_or_complex(&operand.ty)
    }

    fn is_record_or_complex(&self, ty: &Type) -> bool {
        match ty {
            Type::Complex(_) => true,
            Type::Defined(id) => match &self.types.definitions[id.0 as usize].kind {
                TypeDefinitionKind::Alias(inner) => self.is_record_or_complex(inner),
                TypeDefinitionKind::Record { .. } => true,
                TypeDefinitionKind::Enum { .. } => false,
            },
            #[expect(
                slate::sensitive_wildcard,
                reason = "clang lowers atomic complex and records as aggregates; every scalar, vector and pointer type is passed as itself"
            )]
            _ => false,
        }
    }

    fn abi_pass(
        &self,
        operand: &AbiOperand,
        result: bool,
        convention: AbiConvention,
    ) -> Result<AbiPass, ResolveError> {
        if self.atomic_is_memory(operand, convention) {
            let align = self.layout(operand)?.alignment_bytes;
            return Ok(if result {
                AbiPass::SRet { align }
            } else if matches!(
                convention,
                AbiConvention::X86Cdecl | AbiConvention::X86Win32
            ) {
                AbiPass::ByValue {
                    align: align.min(4),
                }
            } else {
                AbiPass::ByValue { align }
            });
        }
        if operand.atomic
            && !self.types.flavor().is_gcc()
            && matches!(convention, AbiConvention::Aapcs64 | AbiConvention::WinArm64)
            && self.is_record_or_complex(&operand.ty)
        {
            let layout = self.layout(operand)?;
            return Ok(if layout.size_bytes <= 16 {
                AbiPass::Coerce(vec![AbiChunk::Integer((layout.size_bytes * 8) as u32)])
            } else if result {
                AbiPass::SRet {
                    align: layout.alignment_bytes,
                }
            } else {
                AbiPass::ByReference {
                    align: layout.alignment_bytes,
                }
            });
        }
        let ty = &operand.ty;
        match ty {
            Type::Void => Ok(AbiPass::Void),
            Type::Numeric(NumericType::Integer {
                width: 65..,
                bit_precise: true,
                ..
            }) if !result
                && convention == AbiConvention::X86Cdecl
                && self.types.flavor().is_clang() =>
            {
                Ok(AbiPass::ByReference {
                    align: self.layout(operand)?.alignment_bytes,
                })
            }
            Type::Bool
            | Type::Numeric(_)
            | Type::Imaginary(_)
            | Type::FixedPoint(_)
            | Type::Pointer { .. }
            | Type::BlockPointer { .. }
            | Type::VaList
            | Type::Sizeless(_) => Ok(AbiPass::Scalar),
            Type::Complex(component) => self.complex_pass(*component, result, convention),
            Type::Vector { .. } => self.vector_abi(operand, result, convention),
            Type::Defined(id) => match &self.types.definitions[id.0 as usize].kind {
                TypeDefinitionKind::Alias(inner) => self.abi_pass(
                    &AbiOperand {
                        ty: inner.clone(),
                        atomic: operand.atomic,
                    },
                    result,
                    convention,
                ),
                TypeDefinitionKind::Enum { .. } => Ok(AbiPass::Scalar),
                TypeDefinitionKind::Record {
                    kind,
                    fields: Some(fields),
                    layout: Some(_),
                    ..
                } => {
                    let layout = self.layout(operand)?;
                    let record = AbiRecord {
                        ty,
                        kind: *kind,
                        fields,
                        size: layout.size_bytes,
                        align: layout.alignment_bytes,
                        atomic: operand.atomic,
                    };
                    self.record_abi(&record, result, convention)
                }
                _ => Err(ResolveError::Rejected("incomplete ABI type")),
            },
            Type::Array { .. } | Type::VariableArray { .. } | Type::Function { .. } => {
                Err(ResolveError::Internal("unadjusted ABI parameter type"))
            }
        }
    }

    fn record_abi(
        &self,
        record: &AbiRecord<'_>,
        result: bool,
        convention: AbiConvention,
    ) -> Result<AbiPass, ResolveError> {
        let AbiRecord { size, align, .. } = *record;
        if result
            && let Some(policy) = self.target.abi.struct_return
            && let Some(pass) = self.forced_struct_return(record, policy, convention)?
        {
            return Ok(pass);
        }
        let flexible_in_memory =
            !self.types.flavor().is_gcc() && self.has_flexible_array(record.fields);
        Ok(match convention {
            AbiConvention::SysV64 => self.sysv_record(record, flexible_in_memory, result)?,
            AbiConvention::Win64 if flexible_in_memory && matches!(size, 1 | 2 | 4 | 8) => {
                if result {
                    AbiPass::SRet { align }
                } else {
                    AbiPass::ByReference { align }
                }
            }
            AbiConvention::Win64 if result && size == 0 && self.types.flavor().is_gcc() => {
                AbiPass::Void
            }
            AbiConvention::Win64 if result && size == 0 => AbiPass::SRet { align },
            AbiConvention::X86Cdecl if result && size == 0 => AbiPass::SRet {
                align: align.min(4),
            },
            AbiConvention::X86Win32
                if result && self.types.flavor().is_clang() && self.is_empty_record(record.ty) =>
            {
                AbiPass::Void
            }
            AbiConvention::X86Win32
                if result
                    && matches!(size, 1 | 2 | 4 | 8)
                    && !self.win32_returns_in_register(record.ty)? =>
            {
                AbiPass::SRet { align }
            }
            AbiConvention::Aapcs64 | AbiConvention::WinArm64 | AbiConvention::Aapcs32HardFloat => {
                let c = if record.atomic && !self.types.flavor().is_gcc() {
                    None
                } else {
                    self.homogeneous_record(
                        record.kind,
                        record.fields,
                        HfaView::c_compiler(convention, self.types.flavor().is_gcc()),
                    )
                };
                if result
                    && convention == AbiConvention::Aapcs32HardFloat
                    && self.types.flavor().is_gcc()
                    && let Some((FloatType::F16, count @ 2..=4)) = c
                    && size == 2 * count as u64
                {
                    return Ok(AbiPass::Coerce(vec![AbiChunk::Float(FloatType::F16)]));
                }
                let unpadded = |members: &(FloatType, usize)| {
                    self.unpadded_members(members.0, members.1, size)
                };
                let c = c.filter(unpadded);
                let rust = self
                    .rust_homogeneous_record(record.kind, record.fields, convention)
                    .filter(unpadded);
                if c == rust {
                    match self.aapcs32_member_chunks(record, result, convention) {
                        Some(pass) if c.is_none() => pass,
                        _ => AbiPass::NativeC,
                    }
                } else {
                    let align = self
                        .aapcs32_member_alignment(record, result, convention)
                        .map_or(align, |members| members as u32);
                    aapcs_record(size, align, c, result, convention)
                }
            }
            AbiConvention::Aapcs32 => self
                .aapcs32_member_chunks(record, result, convention)
                .unwrap_or(AbiPass::NativeC),
            _ => AbiPass::NativeC,
        })
    }

    // AAPCS aligns an argument to its members, rustc to the record's own alignment
    fn aapcs32_member_alignment(
        &self,
        record: &AbiRecord<'_>,
        result: bool,
        convention: AbiConvention,
    ) -> Option<u64> {
        let atomic = record.atomic && !self.types.flavor().is_gcc();
        if result
            || atomic
            || record.size == 0
            || !matches!(
                convention,
                AbiConvention::Aapcs32 | AbiConvention::Aapcs32HardFloat
            )
        {
            return None;
        }
        self.types.member_alignment(record.ty)
    }

    fn aapcs32_member_chunks(
        &self,
        record: &AbiRecord<'_>,
        result: bool,
        convention: AbiConvention,
    ) -> Option<AbiPass> {
        let members = self.aapcs32_member_alignment(record, result, convention)?;
        if members < 8 && record.align < 8
            || members >= 8 && record.align >= 8 && self.has_doubleword_field(record)
        {
            return None;
        }
        Some(integer_chunks(
            record.size,
            if members >= 8 { 64 } else { 32 },
        ))
    }

    fn has_doubleword_field(&self, record: &AbiRecord<'_>) -> bool {
        let Type::Defined(id) = self.types.unaliased(record.ty) else {
            return false;
        };
        let TypeDefinitionKind::Record {
            layout: Some(layout),
            ..
        } = &self.types.definitions[id.0 as usize].kind
        else {
            return false;
        };
        !layout.underaligned.contains(&true)
            && record.fields.iter().any(|field| {
                field.bit_width.is_none()
                    && self
                        .natural_align(&field.ty)
                        .is_some_and(|align| align >= 8)
            })
    }

    fn forced_struct_return(
        &self,
        record: &AbiRecord<'_>,
        policy: StructReturn,
        convention: AbiConvention,
    ) -> Result<Option<AbiPass>, ResolveError> {
        let AbiRecord { size, align, .. } = *record;
        Ok(match (policy, convention) {
            (StructReturn::Memory, AbiConvention::X86Win32) => Some(AbiPass::SRet { align }),
            (
                StructReturn::Memory,
                AbiConvention::SysV64
                | AbiConvention::Aapcs64
                | AbiConvention::Aapcs32
                | AbiConvention::Aapcs32HardFloat,
            ) if size > 0 => Some(AbiPass::SRet { align }),
            (StructReturn::Registers, AbiConvention::X86Cdecl) => {
                let c = if self.is_empty_record(record.ty) {
                    if self.types.flavor().is_gcc() {
                        AbiPass::SRet {
                            align: align.min(4),
                        }
                    } else {
                        AbiPass::Void
                    }
                } else if matches!(size, 1 | 2 | 4 | 8)
                    && self.win32_returns_in_register(record.ty)?
                {
                    register_result(size, self.single_float_element(record.ty))
                } else {
                    AbiPass::SRet { align }
                };
                let rustc = match size {
                    0 => AbiPass::Void,
                    1 | 2 | 4 | 8 => {
                        register_result(size, self.rust_single_float_element(record.ty))
                    }
                    _ => AbiPass::SRet { align },
                };
                Some(if c == rustc { AbiPass::NativeC } else { c })
            }
            _ => None,
        })
    }

    fn rust_single_float_element(&self, ty: &Type) -> Option<FloatType> {
        match ty {
            Type::Numeric(NumericType::Float(format @ (FloatType::F32 | FloatType::F64))) => {
                Some(*format)
            }
            Type::Array {
                element,
                length: Some(1),
            } => self.rust_single_float_element(element),
            Type::Defined(id) => match &self.types.definitions[id.0 as usize].kind {
                TypeDefinitionKind::Alias(inner) => self.rust_single_float_element(inner),
                TypeDefinitionKind::Record {
                    kind,
                    fields: Some(fields),
                    ..
                } => {
                    let mut members = fields.iter().filter(|field| !self.is_empty_field(field));
                    let first = self.rust_single_float_element(&members.next()?.ty)?;
                    let mut rest = members.map(|field| self.rust_single_float_element(&field.ty));
                    match kind {
                        RecordKind::Struct => rest.next().is_none().then_some(first),
                        RecordKind::Union => {
                            rest.all(|other| other == Some(first)).then_some(first)
                        }
                    }
                }
                _ => None,
            },
            #[expect(
                slate::sensitive_wildcard,
                reason = "a single float element is a float, a one-element array or a record wrapping one; every other type is returned as an integer or in memory"
            )]
            _ => None,
        }
    }

    fn single_float_element(&self, ty: &Type) -> Option<FloatType> {
        match ty {
            Type::Numeric(NumericType::Float(format @ (FloatType::F32 | FloatType::F64))) => {
                Some(*format)
            }
            Type::Array {
                element,
                length: Some(1),
            } => self.single_float_element(element),
            Type::Defined(id) => match &self.types.definitions[id.0 as usize].kind {
                TypeDefinitionKind::Alias(inner) => self.single_float_element(inner),
                // gcc gives a union an integer mode whatever its member is
                TypeDefinitionKind::Record {
                    kind: RecordKind::Union,
                    ..
                } if self.types.flavor().is_gcc() => None,
                TypeDefinitionKind::Record {
                    fields: Some(fields),
                    ..
                } => {
                    let mut members = fields.iter().filter(|field| !self.is_empty_field(field));
                    let only = members.next()?;
                    members
                        .next()
                        .is_none()
                        .then(|| self.single_float_element(&only.ty))
                        .flatten()
                }
                _ => None,
            },
            #[expect(
                slate::sensitive_wildcard,
                reason = "a single float element is a float, a one-element array or a record wrapping one; every other type is returned as an integer or in memory"
            )]
            _ => None,
        }
    }

    fn rust_homogeneous_record(
        &self,
        kind: RecordKind,
        fields: &[Span<Field>],
        convention: AbiConvention,
    ) -> Option<(FloatType, usize)> {
        if convention == AbiConvention::Aapcs32HardFloat && self.target.os == TargetOs::Windows {
            return None;
        }
        self.homogeneous_record(kind, fields, HfaView::rust(convention))
    }

    fn rust_passes_in_float_registers(&self, ty: &Type) -> bool {
        match ty {
            Type::Complex(component) => is_rust_float(*component),
            Type::Defined(id) => match &self.types.definitions[id.0 as usize].kind {
                TypeDefinitionKind::Alias(inner) => self.rust_passes_in_float_registers(inner),
                TypeDefinitionKind::Record {
                    kind,
                    fields: Some(fields),
                    ..
                } => self
                    .rust_homogeneous_record(*kind, fields, AbiConvention::WinArm64)
                    .is_some(),
                _ => false,
            },
            #[expect(
                slate::sensitive_wildcard,
                reason = "rustc passes only complex values and homogeneous float records in float registers here; scalars are classified by the caller"
            )]
            _ => false,
        }
    }

    fn homogeneous_type(&self, ty: &Type, view: HfaView) -> Option<HfaMembers> {
        match ty {
            Type::Numeric(NumericType::Float(format)) => {
                (view.base)(*format).then_some(HfaMembers {
                    format: Some(*format),
                    count: 1,
                })
            }
            Type::Complex(NumericType::Float(format)) => {
                (view.base)(*format).then_some(HfaMembers {
                    format: Some(*format),
                    count: 2,
                })
            }
            Type::Array {
                length: Some(0) | None,
                ..
            } => view.skip_zero_arrays.then_some(HfaMembers::NONE),
            Type::Array {
                element,
                length: Some(length),
            } => {
                let members = self.homogeneous_type(element, view)?;
                let count = members.count.checked_mul(usize::try_from(*length).ok()?)?;
                (count <= 4).then_some(HfaMembers { count, ..members })
            }
            Type::Defined(id) => match &self.types.definitions[id.0 as usize].kind {
                TypeDefinitionKind::Alias(inner) => self.homogeneous_type(inner, view),
                TypeDefinitionKind::Record {
                    kind,
                    fields: Some(fields),
                    ..
                } => {
                    let members = self.homogeneous_members(*kind, fields, view)?;
                    let empty = members.format.is_none()
                        && self
                            .types
                            .qualified_storage(ty.clone(), false)
                            .is_ok_and(|layout| layout.size_bytes == 0);
                    (members.format.is_some() || empty).then_some(members)
                }
                _ => None,
            },
            #[expect(
                slate::sensitive_wildcard,
                reason = "HFA bases are real and complex floats, arrays and records of them; every other type disqualifies the aggregate"
            )]
            _ => None,
        }
    }

    fn homogeneous_members(
        &self,
        kind: RecordKind,
        fields: &[Span<Field>],
        view: HfaView,
    ) -> Option<HfaMembers> {
        let mut members = HfaMembers::NONE;
        for field in fields {
            if field.bit_width.is_some() || (view.reject_atomic && field.access.atomic) {
                return None;
            }
            let member = self.homogeneous_type(&field.ty, view)?;
            let Some(format) = member.format else {
                continue;
            };
            if members.format.is_some_and(|existing| existing != format) {
                return None;
            }
            members.format = Some(format);
            members.count = match kind {
                RecordKind::Struct => members.count.checked_add(member.count)?,
                RecordKind::Union => members.count.max(member.count),
            };
            if members.count > 4 {
                return None;
            }
        }
        Some(members)
    }

    fn homogeneous_record(
        &self,
        kind: RecordKind,
        fields: &[Span<Field>],
        view: HfaView,
    ) -> Option<(FloatType, usize)> {
        let members = self.homogeneous_members(kind, fields, view)?;
        Some((members.format?, members.count))
    }

    fn unpadded_members(&self, format: FloatType, count: usize, size: u64) -> bool {
        self.types
            .qualified_storage(Type::Numeric(NumericType::Float(format)), false)
            .is_ok_and(|layout| layout.size_bytes * count as u64 == size)
    }

    fn sysv_record(
        &self,
        record: &AbiRecord<'_>,
        flexible_in_memory: bool,
        result: bool,
    ) -> Result<AbiPass, ResolveError> {
        if record.size > 16 {
            return Ok(AbiPass::NativeC);
        }
        let atomic_in_memory = self.types.flavor().is_clang() && self.has_atomic_field(record.ty);
        let Some(c) = self.sysv_c_shape(
            record.ty,
            record.size,
            flexible_in_memory || atomic_in_memory,
            result,
        )?
        else {
            return Ok(AbiPass::NativeC);
        };
        let mut rust_leaves = Vec::new();
        if !self.sysv_leaves(record.ty, 0, LeafView::Rust, &mut rust_leaves)? {
            return Ok(AbiPass::NativeC);
        }
        Ok(
            if Some(&c) == sysv_classify(&rust_leaves, record.size, result).as_ref() {
                AbiPass::NativeC
            } else {
                sysv_pass(c, record.align, result)
            },
        )
    }

    fn is_zero_length_array(&self, ty: &Type) -> bool {
        match ty {
            Type::Array {
                length: Some(0), ..
            } => true,
            Type::Array { element, .. } => self.is_zero_length_array(element),
            Type::Defined(id) => match &self.types.definitions[id.0 as usize].kind {
                TypeDefinitionKind::Alias(inner) => self.is_zero_length_array(inner),
                _ => false,
            },
            _ => false,
        }
    }

    fn has_atomic_field(&self, ty: &Type) -> bool {
        match ty {
            Type::Array {
                length: Some(0) | None,
                ..
            } => false,
            Type::Array {
                element,
                length: Some(_),
            } => self.has_atomic_field(element),
            Type::Defined(id) => match &self.types.definitions[id.0 as usize].kind {
                TypeDefinitionKind::Alias(inner) => self.has_atomic_field(inner),
                TypeDefinitionKind::Record {
                    fields: Some(fields),
                    ..
                } => fields.iter().any(|field| {
                    (field.access.atomic && !self.is_zero_length_array(&field.ty))
                        || self.has_atomic_field(&field.ty)
                }),
                _ => false,
            },
            _ => false,
        }
    }

    fn sysv_c_shape(
        &self,
        ty: &Type,
        size: u64,
        flexible_in_memory: bool,
        result: bool,
    ) -> Result<Option<SysvShape>, ResolveError> {
        let mut leaves = Vec::new();
        if !self.sysv_leaves(ty, 0, LeafView::C, &mut leaves)? {
            return Ok(None);
        }
        Ok(if flexible_in_memory {
            Some(SysvShape::Memory)
        } else {
            sysv_classify(&leaves, size, result)
        })
    }

    fn sysv_leaves(
        &self,
        ty: &Type,
        offset: u64,
        view: LeafView,
        leaves: &mut Vec<SysvLeaf>,
    ) -> Result<bool, ResolveError> {
        let size = || -> Result<u64, ResolveError> {
            Ok(self.types.qualified_storage(ty.clone(), false)?.size_bytes)
        };
        let erased = view == LeafView::RustErased;
        match ty {
            Type::Numeric(NumericType::Float(format)) | Type::Imaginary(format) => {
                let kind = if view.is_integer(*format) {
                    SysvLeafKind::Integer
                } else {
                    SysvLeafKind::Float(*format)
                };
                leaves.push(SysvLeaf {
                    offset,
                    size: size()?,
                    kind,
                    erased,
                });
            }
            Type::Bool
            | Type::Numeric(_)
            | Type::FixedPoint(_)
            | Type::Pointer { .. }
            | Type::BlockPointer { .. } => {
                leaves.push(SysvLeaf {
                    offset,
                    size: size()?,
                    kind: SysvLeafKind::Integer,
                    erased,
                });
            }
            Type::Complex(component) => {
                let part = Type::Numeric(*component);
                let part_size = self
                    .types
                    .qualified_storage(part.clone(), false)?
                    .size_bytes;
                for index in 0..2 {
                    if !self.sysv_leaves(&part, offset + index * part_size, view, leaves)? {
                        return Ok(false);
                    }
                }
            }
            Type::Array {
                element,
                length: Some(0),
            } if view == LeafView::C => {
                let Some(class) = self.sysv_unsized_class(element, offset)? else {
                    return Ok(false);
                };
                leaves.push(SysvLeaf {
                    offset,
                    size: 0,
                    kind: SysvLeafKind::Unsized(class),
                    erased,
                });
            }
            Type::Array {
                element,
                length: Some(length),
            } => {
                let element_size = self
                    .types
                    .qualified_storage((**element).clone(), false)?
                    .size_bytes;
                for index in 0..*length {
                    if !self.sysv_leaves(element, offset + index * element_size, view, leaves)? {
                        return Ok(false);
                    }
                }
            }
            Type::Array { length: None, .. } => {}
            Type::Defined(id) => match &self.types.definitions[id.0 as usize].kind {
                TypeDefinitionKind::Alias(inner) => {
                    return self.sysv_leaves(inner, offset, view, leaves);
                }
                TypeDefinitionKind::Enum { .. } => leaves.push(SysvLeaf {
                    offset,
                    size: size()?,
                    kind: SysvLeafKind::Integer,
                    erased,
                }),
                TypeDefinitionKind::Record {
                    fields: Some(fields),
                    layout: Some(layout),
                    ..
                } => {
                    let member_view = |field: &Field| match view {
                        LeafView::Rust if self.rust_erases_member(fields, layout, &field.ty) => {
                            LeafView::RustErased
                        }
                        view => view,
                    };
                    for (index, field) in fields.iter().enumerate() {
                        match (
                            field.bit_width,
                            layout.bit_offsets.get(index).copied().flatten(),
                        ) {
                            (Some(0), _) => {}
                            (Some(width), Some(bit_offset)) => leaves.push(SysvLeaf {
                                offset: offset + bit_offset / 8,
                                size: (bit_offset % 8 + u64::from(width)).div_ceil(8),
                                kind: SysvLeafKind::BitField,
                                erased,
                            }),
                            _ => {
                                let Some(field_offset) = layout.offsets.get(index) else {
                                    return Ok(false);
                                };
                                if !self.sysv_leaves(
                                    &field.ty,
                                    offset + field_offset,
                                    member_view(field),
                                    leaves,
                                )? {
                                    return Ok(false);
                                }
                            }
                        }
                    }
                }
                TypeDefinitionKind::Record { .. } => return Ok(false),
            },
            Type::Void
            | Type::Vector { .. }
            | Type::VaList
            | Type::Sizeless(_)
            | Type::VariableArray { .. }
            | Type::Function { .. } => return Ok(false),
        }
        Ok(true)
    }

    // gcc classifies the element when the array starts inside an eightbyte, clang checks its alignment
    fn sysv_unsized_class(
        &self,
        element: &Type,
        offset: u64,
    ) -> Result<Option<SysvClass>, ResolveError> {
        let layout = self.types.qualified_storage(element.clone(), false)?;
        if !self.types.flavor().is_gcc() {
            let aligned = offset.is_multiple_of(layout.alignment_bytes.into());
            return Ok(Some(if aligned {
                SysvClass::NoClass
            } else {
                SysvClass::Memory
            }));
        }
        if offset.is_multiple_of(8) {
            return Ok(Some(SysvClass::NoClass));
        }
        if offset % 8 + layout.size_bytes > 16 {
            return Ok(Some(SysvClass::Memory));
        }
        let mut leaves = Vec::new();
        if !self.sysv_leaves(element, offset, LeafView::C, &mut leaves)? {
            return Ok(None);
        }
        Ok(sysv_word_classes(&leaves, offset + layout.size_bytes)
            .map(|classes| classes[(offset / 8) as usize]))
    }

    fn natural_align(&self, ty: &Type) -> Option<u64> {
        let layout = self.types.qualified_storage(ty.clone(), false).ok()?;
        Some(layout.alignment_bytes.into())
    }

    // rust cannot combine packed with align, so lowering spells these members as byte arrays
    fn rust_erases_member(
        &self,
        fields: &[Span<Field>],
        layout: &RecordLayout,
        member: &Type,
    ) -> bool {
        layout.needs_byte_members(fields, |ty| self.natural_align(ty))
            || (layout.underaligned.contains(&true) && self.rust_raises_align(member))
    }

    fn rust_raises_align(&self, ty: &Type) -> bool {
        match ty {
            Type::Numeric(NumericType::Float(FloatType::F80)) => true,
            Type::Array { element, .. } => self.rust_raises_align(element),
            Type::Defined(id) => match &self.types.definitions[id.0 as usize].kind {
                TypeDefinitionKind::Alias(inner) => self.rust_raises_align(inner),
                TypeDefinitionKind::Record {
                    fields: Some(fields),
                    layout: Some(layout),
                    ..
                } => {
                    let members = fields
                        .iter()
                        .filter_map(|field| self.natural_align(&field.ty))
                        .max()
                        .unwrap_or(1);
                    layout.align > members
                        || layout.needs_byte_members(fields, |ty| self.natural_align(ty))
                        || fields.iter().any(|field| self.rust_raises_align(&field.ty))
                }
                _ => false,
            },
            _ => false,
        }
    }

    fn vector_abi(
        &self,
        operand: &AbiOperand,
        result: bool,
        convention: AbiConvention,
    ) -> Result<AbiPass, ResolveError> {
        let Type::Vector {
            element,
            lanes,
            scalable,
            ..
        } = &operand.ty
        else {
            return Err(ResolveError::Internal("vector ABI of non-vector type"));
        };
        let element = *element;
        if scalable.is_some() && convention == AbiConvention::Aapcs64 {
            return Ok(AbiPass::Scalable);
        }
        let layout = self.layout(operand)?;
        let size = layout.size_bytes;
        let align = layout.alignment_bytes;
        let register_bytes = self.target.isa.function_vector_register_bytes(
            self.target.family,
            self.types.flavor(),
            self.features,
        );
        let pass = match convention {
            AbiConvention::Win64 => AbiPass::Direct,
            AbiConvention::SysV64 if size < 8 => {
                AbiPass::Coerce(vec![AbiChunk::Integer((size * 8) as u32)])
            }
            // gcc passes a one-lane double vector in memory, and clang follows it
            AbiConvention::SysV64 if size == 8 && element == NumericType::Float(FloatType::F64) => {
                if result {
                    AbiPass::Direct
                } else {
                    AbiPass::ByValue { align }
                }
            }
            AbiConvention::SysV64 if size == 8 => {
                AbiPass::Coerce(vec![AbiChunk::Float(FloatType::F64)])
            }
            AbiConvention::SysV64 if size > register_bytes && !result => AbiPass::ByValue { align },
            AbiConvention::SysV64 => AbiPass::Direct,
            AbiConvention::X86Cdecl if size == 8 && self.types.flavor().is_gcc() => {
                AbiPass::Coerce(vec![if self.target.isa.function_satisfies(
                    self.target.family,
                    self.features,
                    "mmx",
                ) {
                    AbiChunk::Vector {
                        element,
                        lanes: *lanes,
                    }
                } else {
                    AbiChunk::Integer(64)
                }])
            }
            // an eight-byte vector of narrow integer lanes is an MMX type, which
            // i686 passes as an integer to keep MMX registers out of the ABI
            AbiConvention::X86Cdecl
                if size == 8
                    && !result
                    && matches!(element, NumericType::Integer { width, .. } if width < 64) =>
            {
                AbiPass::Coerce(vec![AbiChunk::Integer(64)])
            }
            AbiConvention::X86Cdecl if size > register_bytes && register_bytes >= 16 => {
                if self.types.flavor().is_gcc() {
                    if result {
                        AbiPass::SRet { align }
                    } else {
                        AbiPass::ByValue { align }
                    }
                } else {
                    let registers = size.div_ceil(register_bytes);
                    AbiPass::Coerce(vec![
                        AbiChunk::Vector {
                            element,
                            lanes: *lanes / registers as u32,
                        };
                        registers as usize
                    ])
                }
            }
            AbiConvention::X86Cdecl => AbiPass::Direct,
            AbiConvention::X86Win32 if size > 64 && !result => AbiPass::ByReference { align },
            AbiConvention::X86Win32 => AbiPass::Direct,
            AbiConvention::Aapcs64 | AbiConvention::WinArm64 => match size {
                _ if size < 8 && !result => AbiPass::Coerce(vec![AbiChunk::Integer(32)]),
                _ if size <= 16 => AbiPass::Direct,
                _ if result => AbiPass::SRet {
                    align: align.min(16),
                },
                _ => AbiPass::ByReference {
                    align: align.min(16),
                },
            },
            AbiConvention::Aapcs32 | AbiConvention::Aapcs32HardFloat => match size {
                _ if size < 8 && !result => AbiPass::Coerce(vec![AbiChunk::Integer(32)]),
                _ if size > 16 && result => AbiPass::SRet {
                    align: align.min(8),
                },
                _ => AbiPass::Direct,
            },
        };
        Ok(pass)
    }

    fn complex_pass(
        &self,
        component: NumericType,
        result: bool,
        convention: AbiConvention,
    ) -> Result<AbiPass, ResolveError> {
        let layout = self.target.storage_of(Type::Complex(component))?;
        let align = layout.alignment_bytes;
        let size = layout.size_bytes;
        let pass = match (convention, component) {
            (AbiConvention::SysV64, NumericType::Float(FloatType::F80)) => {
                if result {
                    AbiPass::Coerce(vec![AbiChunk::Float(FloatType::F80); 2])
                } else {
                    AbiPass::ByValue { align }
                }
            }
            (
                AbiConvention::SysV64,
                NumericType::Float(format @ (FloatType::F16 | FloatType::BF16)),
            ) => AbiPass::Coerce(vec![AbiChunk::FloatPair(format)]),
            (AbiConvention::SysV64, NumericType::Float(_)) if !is_rust_float(component) => {
                if result {
                    AbiPass::SRet { align }
                } else {
                    AbiPass::ByValue { align }
                }
            }
            (AbiConvention::Aapcs64 | AbiConvention::WinArm64, NumericType::Float(format))
                if !is_rust_float(component) =>
            {
                AbiPass::Coerce(vec![AbiChunk::Float(format); 2])
            }
            (AbiConvention::X86Cdecl, _) if result && size <= 8 => {
                AbiPass::Coerce(vec![AbiChunk::Integer((size * 8) as u32)])
            }
            (AbiConvention::Aapcs32HardFloat, NumericType::Float(format))
                if is_rust_float(component) && self.target.os == TargetOs::Windows =>
            {
                AbiPass::Coerce(vec![AbiChunk::Float(format); 2])
            }
            _ => AbiPass::NativeC,
        };
        Ok(pass)
    }
}

struct VfpShape {
    width: usize,
    count: usize,
    half_record: bool,
}

#[derive(Default)]
struct ArmVfpRegisters {
    used: u16,
    placed: Vec<(usize, usize, u32)>,
    stacked: Vec<usize>,
    backfilled: bool,
}

impl ArmVfpRegisters {
    fn unused(&self) -> u8 {
        if self.backfilled {
            self.used.leading_zeros() as u8
        } else {
            self.used.count_zeros() as u8
        }
    }

    // rustc splits a half record over free registers, where gcc needs a consecutive run
    fn order(mut self) -> Vec<Option<u32>> {
        if !self.backfilled {
            return Vec::new();
        }
        self.placed.sort_unstable();
        let mut order = Vec::new();
        let mut next = 0;
        for (start, slots, argument) in self.placed {
            order.extend(std::iter::repeat_n(None, start - next));
            order.push(Some(argument));
            next = start + slots;
        }
        order
    }
}

struct AbiRecord<'a> {
    ty: &'a Type,
    kind: RecordKind,
    fields: &'a [Span<Field>],
    size: u64,
    align: u32,
    atomic: bool,
}

#[derive(Clone, Copy)]
struct HfaView {
    base: fn(FloatType) -> bool,
    skip_zero_arrays: bool,
    reject_atomic: bool,
}

impl HfaView {
    fn arm_float(format: FloatType) -> bool {
        matches!(format, FloatType::F16 | FloatType::F32 | FloatType::F64)
    }

    fn rust(convention: AbiConvention) -> Self {
        Self {
            base: if convention == AbiConvention::Aapcs32HardFloat {
                Self::arm_float
            } else {
                |format| matches!(format, FloatType::F32 | FloatType::F64)
            },
            skip_zero_arrays: true,
            reject_atomic: false,
        }
    }

    fn c_compiler(convention: AbiConvention, gcc: bool) -> Self {
        Self {
            base: if convention != AbiConvention::Aapcs32HardFloat {
                |format| !format.is_decimal()
            } else if gcc {
                Self::arm_float
            } else {
                |format| matches!(format, FloatType::F32 | FloatType::F64)
            },
            skip_zero_arrays: false,
            reject_atomic: !gcc,
        }
    }
}

#[derive(Clone, Copy)]
struct HfaMembers {
    format: Option<FloatType>,
    count: usize,
}

impl HfaMembers {
    const NONE: Self = Self {
        format: None,
        count: 0,
    };
}

#[derive(Clone, Copy, PartialEq, Eq)]
enum LeafView {
    C,
    Rust,
    RustErased,
}

impl LeafView {
    fn is_integer(self, format: FloatType) -> bool {
        match self {
            Self::C => false,
            Self::Rust => !matches!(
                format,
                FloatType::F16 | FloatType::F32 | FloatType::F64 | FloatType::F128
            ),
            Self::RustErased => true,
        }
    }
}

#[derive(Debug, Clone, Copy)]
struct SysvLeaf {
    offset: u64,
    size: u64,
    kind: SysvLeafKind,
    erased: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
enum SysvLeafKind {
    Integer,
    BitField,
    Float(FloatType),
    Unsized(SysvClass),
}

#[derive(Debug, PartialEq, Eq)]
enum SysvShape {
    Memory,
    Chunks(Vec<AbiChunk>),
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
enum SysvClass {
    NoClass,
    Integer,
    Sse,
    SseUp,
    X87,
    X87Up,
    Memory,
}

impl SysvClass {
    fn merge(self, other: Self) -> Self {
        match (self, other) {
            (a, b) if a == b => a,
            (Self::NoClass, class) | (class, Self::NoClass) => class,
            (Self::Memory, _) | (_, Self::Memory) => Self::Memory,
            (Self::Integer, _) | (_, Self::Integer) => Self::Integer,
            (Self::X87 | Self::X87Up, _) | (_, Self::X87 | Self::X87Up) => Self::Memory,
            _ => Self::Sse,
        }
    }
}

fn is_rust_float(component: NumericType) -> bool {
    matches!(
        component,
        NumericType::Float(FloatType::F32 | FloatType::F64)
    )
}

fn aapcs_record(
    size: u64,
    align: u32,
    homogeneous: Option<(FloatType, usize)>,
    result: bool,
    convention: AbiConvention,
) -> AbiPass {
    if let Some((format, count)) = homogeneous {
        return AbiPass::Coerce(vec![AbiChunk::Float(format); count]);
    }
    match convention {
        AbiConvention::Aapcs64 | AbiConvention::WinArm64 => {
            if size <= 16 {
                integer_chunks(size, 64)
            } else if result {
                AbiPass::SRet { align }
            } else {
                AbiPass::ByReference { align }
            }
        }
        _ if result && size <= 4 => AbiPass::Coerce(vec![AbiChunk::Integer(32)]),
        _ if result => AbiPass::SRet { align },
        _ => integer_chunks(size, if align >= 8 { 64 } else { 32 }),
    }
}

fn sysv_word_classes(leaves: &[SysvLeaf], size: u64) -> Option<Vec<SysvClass>> {
    let words = size.div_ceil(8) as usize;
    let mut classes = vec![SysvClass::NoClass; words];
    for leaf in leaves {
        let natural = match leaf.kind {
            _ if leaf.erased => 1,
            SysvLeafKind::BitField | SysvLeafKind::Unsized(_) => 1,
            SysvLeafKind::Float(FloatType::F80) => 16,
            _ => leaf.size.max(1),
        };
        if leaf.offset % natural != 0 || leaf.kind == SysvLeafKind::Unsized(SysvClass::Memory) {
            return Some(vec![SysvClass::Memory; words]);
        }
        if leaf.kind == SysvLeafKind::Unsized(SysvClass::NoClass) {
            continue;
        }
        let first = (leaf.offset / 8) as usize;
        let last = ((leaf.offset + leaf.size).div_ceil(8) as usize).max(first + 1);
        let pieces: Vec<SysvClass> = match leaf.kind {
            SysvLeafKind::Integer | SysvLeafKind::BitField => {
                vec![SysvClass::Integer; last - first]
            }
            SysvLeafKind::Float(FloatType::F80) => vec![SysvClass::X87, SysvClass::X87Up],
            SysvLeafKind::Float(_) if leaf.size == 16 => vec![SysvClass::Sse, SysvClass::SseUp],
            SysvLeafKind::Float(_) => vec![SysvClass::Sse],
            SysvLeafKind::Unsized(class) => vec![class],
        };
        for (index, class) in pieces.into_iter().enumerate() {
            let slot = classes.get_mut(first + index)?;
            *slot = slot.merge(class);
        }
    }
    Some(classes)
}

fn sysv_classify(leaves: &[SysvLeaf], size: u64, result: bool) -> Option<SysvShape> {
    let mut classes = sysv_word_classes(leaves, size)?;
    let words = classes.len();
    for index in 0..words {
        let previous = index.checked_sub(1).map(|previous| classes[previous]);
        match classes[index] {
            SysvClass::Memory => return Some(SysvShape::Memory),
            SysvClass::X87 if !result => return Some(SysvShape::Memory),
            SysvClass::X87Up if previous != Some(SysvClass::X87) => {
                return Some(SysvShape::Memory);
            }
            SysvClass::SseUp if previous != Some(SysvClass::Sse) => {
                classes[index] = SysvClass::Sse;
            }
            _ => {}
        }
    }
    let mut chunks = Vec::with_capacity(words);
    for (index, class) in classes.iter().enumerate() {
        let start = index as u64 * 8;
        let in_word: Vec<&SysvLeaf> = leaves
            .iter()
            .filter(|leaf| {
                leaf.size > 0 && leaf.offset < start + 8 && leaf.offset + leaf.size > start
            })
            .collect();
        match class {
            SysvClass::Integer => {
                chunks.push(AbiChunk::Integer(sysv_integer_bits(&in_word, start, size)))
            }
            SysvClass::Sse if in_word.is_empty() => chunks.push(AbiChunk::Float(FloatType::F64)),
            SysvClass::Sse => chunks.push(sysv_sse_chunk(&in_word)?),
            SysvClass::X87 => chunks.push(AbiChunk::Float(FloatType::F80)),
            SysvClass::NoClass | SysvClass::SseUp | SysvClass::X87Up | SysvClass::Memory => {}
        }
    }
    Some(SysvShape::Chunks(chunks))
}

// clang narrows an eightbyte to a lone leading integer when nothing follows it
fn sysv_integer_bits(in_word: &[&SysvLeaf], start: u64, size: u64) -> u32 {
    let end = in_word
        .iter()
        .map(|leaf| leaf.offset + leaf.size)
        .max()
        .unwrap_or(start);
    let leading = in_word.iter().find(|leaf| {
        leaf.offset == start && leaf.kind == SysvLeafKind::Integer && leaf.offset + leaf.size == end
    });
    match leading {
        Some(leaf) if matches!(leaf.size, 1 | 2 | 4) => (leaf.size * 8) as u32,
        _ => ((size - start).min(8) * 8) as u32,
    }
}

fn sysv_sse_chunk(in_word: &[&SysvLeaf]) -> Option<AbiChunk> {
    let mut floats: Vec<(u64, u64, FloatType)> = Vec::new();
    for leaf in in_word {
        let SysvLeafKind::Float(format) = leaf.kind else {
            return None;
        };
        match floats
            .iter_mut()
            .find(|(offset, ..)| *offset == leaf.offset)
        {
            Some(existing) if existing.1 < leaf.size => {
                *existing = (leaf.offset, leaf.size, format)
            }
            Some(_) => {}
            None => floats.push((leaf.offset, leaf.size, format)),
        }
    }
    let half = floats
        .iter()
        .map(|(.., format)| *format)
        .find(|format| matches!(format, FloatType::F16 | FloatType::BF16));
    match (floats.as_slice(), half) {
        ([(.., format)], _) => Some(AbiChunk::Float(*format)),
        ([(.., FloatType::F32), (.., FloatType::F32)], None) => {
            Some(AbiChunk::FloatPair(FloatType::F32))
        }
        ([(_, 2, first), (_, 2, second)], Some(format)) if first == second => {
            Some(AbiChunk::FloatPair(format))
        }
        (_, Some(format)) => Some(AbiChunk::FloatQuad(format)),
        _ => None,
    }
}

fn sysv_pass(shape: SysvShape, align: u32, result: bool) -> AbiPass {
    match shape {
        SysvShape::Memory if result => AbiPass::SRet { align },
        SysvShape::Memory => AbiPass::ByValue { align },
        SysvShape::Chunks(chunks) if chunks.is_empty() => AbiPass::Void,
        SysvShape::Chunks(chunks) => AbiPass::Coerce(chunks),
    }
}

const WIN32_VECTOR_REGISTERS: usize = 3;
const FASTCALL_REGISTERS: usize = 2;
const VECTORCALL_VECTOR_REGISTERS: usize = 6;

fn register_result(size: u64, single_float: Option<FloatType>) -> AbiPass {
    let fills = |format: &FloatType| size == if *format == FloatType::F32 { 4 } else { 8 };
    AbiPass::Coerce(vec![match single_float.filter(fills) {
        Some(format) => AbiChunk::Float(format),
        None => AbiChunk::Integer((size * 8) as u32),
    }])
}

fn stack_chunks(size: u64) -> Vec<AbiChunk> {
    let doubles = std::iter::repeat_n(FloatType::F64, (size / 8) as usize);
    let rest = match size % 8 {
        0 => None,
        1 | 2 => Some(FloatType::F16),
        _ => Some(FloatType::F32),
    };
    doubles.chain(rest).map(AbiChunk::Float).collect()
}

fn chunks_size(chunks: &[AbiChunk]) -> u64 {
    chunks
        .iter()
        .map(|chunk| match chunk {
            AbiChunk::Integer(bits) => u64::from(*bits) / 8,
            AbiChunk::Float(FloatType::F32) => 4,
            _ => 8,
        })
        .sum()
}

fn integer_chunks(size: u64, width: u32) -> AbiPass {
    let bytes = u64::from(width / 8);
    let count = size.div_ceil(bytes);
    AbiPass::Coerce(vec![AbiChunk::Integer(width); count as usize])
}
