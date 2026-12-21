use super::*;

pub(super) struct AbiBoundary {
    pub(super) arguments: Vec<Option<rust::Type>>,
    pub(super) result: Option<rust::Type>,
}

impl AbiBoundary {
    pub(super) fn argument(&self, index: usize) -> Option<&rust::Type> {
        self.arguments.get(index).and_then(Option::as_ref)
    }

    pub(super) fn retype(&self, ty: rust::Type) -> rust::Type {
        match ty {
            rust::Type::Option(inner) => rust::Type::Option(Box::new(self.retype(*inner))),
            rust::Type::FnPtr { abi, params, ret } => rust::Type::FnPtr {
                abi,
                params: params
                    .into_iter()
                    .enumerate()
                    .map(|(index, param)| self.argument(index).cloned().unwrap_or(param))
                    .collect(),
                ret: self.result.clone().map_or(ret, Box::new),
            },
            ty => ty,
        }
    }
}

impl Tables<'_> {
    pub(super) fn abi_boundary<'t>(
        &self,
        subject: &str,
        signature: &ir::AbiSignature,
        arguments: impl IntoIterator<Item = &'t ir::Type>,
        result: Option<&ir::Type>,
        reject: bool,
    ) -> Result<Option<AbiBoundary>> {
        let stand_in = |ty: &ir::Type, pass: &ir::AbiPass| match signature.convention {
            ir::AbiConvention::SysV64 => self.sysv_stand_in(subject, ty, pass, reject),
            ir::AbiConvention::Aapcs32HardFloat
            | ir::AbiConvention::Aapcs64
            | ir::AbiConvention::WinArm64 => Ok(self.arm_stand_in(ty, pass)),
            _ => Ok(None),
        };
        let mut stand_ins = Vec::new();
        for (index, (ty, pass)) in arguments.into_iter().zip(&signature.arguments).enumerate() {
            if let Some(ty) = stand_in(ty, pass)? {
                stand_ins.resize(index, None);
                stand_ins.push(Some(ty));
            }
        }
        let result = match result {
            Some(ty) => stand_in(ty, &signature.result)?,
            None => None,
        };
        Ok(
            (result.is_some() || !stand_ins.is_empty()).then_some(AbiBoundary {
                arguments: stand_ins,
                result,
            }),
        )
    }

    pub(super) fn function_abi_boundary(
        &self,
        id: BindingId,
        reject: bool,
    ) -> Result<Option<AbiBoundary>> {
        let Some(function) = self.abi_functions.get(&id) else {
            return Ok(None);
        };
        let Some(signature) = &function.abi else {
            return Ok(None);
        };
        self.abi_boundary(
            &function.name,
            signature,
            types::fixed_parameters(&function.parameters)
                .iter()
                .map(|parameter| &parameter.ty),
            function.return_type.as_ref(),
            reject,
        )
    }

    fn arm_stand_in(&self, ty: &ir::Type, pass: &ir::AbiPass) -> Option<rust::Type> {
        match pass {
            ir::AbiPass::Coerce(chunks)
                if chunks
                    .iter()
                    .all(|chunk| matches!(chunk, ir::AbiChunk::Integer(_))) => {}
            ir::AbiPass::ByReference { .. } | ir::AbiPass::SRet { .. } => {}
            _ => return None,
        }
        self.record_fields(ty)?;
        let (size, align) = self.storage_of(ty)?;
        // keep the aggregate layout while preventing rustc from choosing floating-point registers.
        let prim = match align {
            1 => Prim::U8,
            2 => Prim::U16,
            4 => Prim::U32,
            8 => Prim::U64,
            16 => Prim::U128,
            _ => return None,
        };
        Some(rust::Type::Generic {
            name: "slate_support::ArmRecord".into(),
            args: vec![rust::Type::Array {
                elem: Box::new(rust::Type::Prim(prim)),
                len: size / align,
            }],
        })
    }

    fn sysv_stand_in(
        &self,
        subject: &str,
        ty: &ir::Type,
        pass: &ir::AbiPass,
        reject: bool,
    ) -> Result<Option<rust::Type>> {
        if !matches!(self.resolve_type(ty), ir::Type::Defined(_)) || self.holds_long_double(ty) {
            return Ok(None);
        }
        let unspellable = |detail: String| -> Result<Option<rust::Type>> {
            if reject {
                Err(Construct::Function {
                    name: subject.to_owned(),
                    detail,
                }
                .into())
            } else {
                Ok(None)
            }
        };
        match pass {
            ir::AbiPass::ByValue { .. } | ir::AbiPass::SRet { .. } => {}
            ir::AbiPass::Coerce(_) | ir::AbiPass::ByReference { .. } => {
                return unspellable(format!(
                    "sysv64 record passed as {pass}, which rustc passes differently"
                ));
            }
            _ => return Ok(None),
        }
        let Some((size, align)) = self.storage_of(ty) else {
            return Ok(None);
        };
        if size < 3 {
            return unspellable(format!(
                "sysv64 {size}-byte record passed as {pass}, which no repr(C) Rust type of that size spells"
            ));
        }
        Ok(Some(rust::Type::Generic {
            name: format!("slate_support::SysvMemory{align}"),
            args: vec![rust::Type::Array {
                elem: Box::new(rust::Type::Prim(Prim::U8)),
                len: size - 3,
            }],
        }))
    }
}
