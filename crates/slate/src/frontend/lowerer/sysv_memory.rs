use super::*;

pub(super) struct MemoryBoundary {
    pub(super) arguments: Vec<Option<rust::Type>>,
    pub(super) result: Option<rust::Type>,
}

impl MemoryBoundary {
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
    pub(super) fn memory_boundary<'t>(
        &self,
        subject: &str,
        signature: &ir::AbiSignature,
        arguments: impl IntoIterator<Item = &'t ir::Type>,
        result: Option<&ir::Type>,
        reject: bool,
    ) -> Result<Option<MemoryBoundary>> {
        if signature.convention != ir::AbiConvention::SysV64 {
            return Ok(None);
        }
        let arguments = arguments
            .into_iter()
            .zip(&signature.arguments)
            .map(|(ty, pass)| self.memory_stand_in(subject, ty, pass, reject))
            .collect::<Result<Vec<_>>>()?;
        let result = match result {
            Some(ty) => self.memory_stand_in(subject, ty, &signature.result, reject)?,
            None => None,
        };
        Ok((result.is_some() || arguments.iter().any(Option::is_some))
            .then_some(MemoryBoundary { arguments, result }))
    }

    pub(super) fn function_memory_boundary(
        &self,
        id: BindingId,
        reject: bool,
    ) -> Result<Option<MemoryBoundary>> {
        let Some(function) = self.abi_functions.get(&id) else {
            return Ok(None);
        };
        let Some(signature) = &function.abi else {
            return Ok(None);
        };
        self.memory_boundary(
            &function.name,
            signature,
            types::fixed_parameters(&function.parameters)
                .iter()
                .map(|parameter| &parameter.ty),
            function.return_type.as_ref(),
            reject,
        )
    }

    fn memory_stand_in(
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
