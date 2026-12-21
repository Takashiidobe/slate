use super::*;
use crate::libc_catalog::{self, Kind};

pub(super) struct SupportFunction {
    pub symbol: &'static libc_catalog::Symbol,
    pub shape: String,
    pub vectors: libc_catalog::SignatureVectors,
}

fn record(name: &str, module: &ir::Module) -> Option<String> {
    let definition = module
        .types
        .iter()
        .find(|definition| definition.name.as_deref() == Some(name))?;
    libc_catalog::record_path(definition, &module.target.triple).map(str::to_string)
}

fn catalog_type(spelling: &str) -> rust::Type {
    if let Some(pointee) = spelling.strip_prefix("*const ") {
        return rust::Type::Ptr {
            mutable: false,
            inner: Box::new(catalog_type(pointee)),
        };
    }
    if let Some(pointee) = spelling.strip_prefix("*mut ") {
        return rust::Type::Ptr {
            mutable: true,
            inner: Box::new(catalog_type(pointee)),
        };
    }
    if let Some(prim) = Prim::parse(spelling) {
        return rust::Type::Prim(prim);
    }
    match spelling {
        "core::ffi::c_void" => rust::Type::CLib(rust::CLibType::VOID),
        "core::ffi::c_char" => rust::Type::CLib(rust::CLibType::CHAR),
        _ => rust::Type::Custom(spelling.to_string()),
    }
}

fn use_symbol(path: &str, alias: &str) -> Item {
    Item::Use {
        vis: rust::Visibility::Private,
        path: rust::Path::new(path.split("::").map(rust::Ident::from)),
        alias: (path.rsplit("::").next() != Some(alias)).then(|| alias.into()),
    }
}

impl Tables<'_> {
    pub(super) fn bind_libc_symbols(&mut self, module: &ir::Module) {
        let target = &module.target.triple;
        let shape = |ty: &ir::Type, c| {
            libc_catalog::shape(
                ty,
                &module.types,
                &module.c_types,
                c,
                &|name| record(name, module),
                module.target.pointer_width,
            )
        };
        for function in &module.functions {
            let intrinsic = module
                .metadata
                .get(&function.id)
                .is_some_and(|entries| functions::codegen_builtin(entries));
            if function.body.is_some()
                || (function.provenance.system_header.is_none() && !intrinsic)
                || self.stdio.functions.contains_key(&function.value.id)
                || self.intrinsics.contains_key(&function.value.id)
                || self.sve_intrinsics.contains_key(&function.value.id)
                || self.stdarch.contains_key(&function.value.id)
                || !matches!(function.linkage, ir::Linkage::External)
            {
                continue;
            }
            let Some(symbol) = libc_catalog::lookup(&function.name, target, Kind::Function) else {
                continue;
            };
            let Some(ty) = libc_catalog::function_type(function) else {
                continue;
            };
            let Some(mut actual) = shape(
                &ty,
                module.c_types.bindings.get(&function.value.id).copied(),
            ) else {
                continue;
            };
            if function.semantics.noreturn
                && let Some((prefix, _)) = actual.rsplit_once(" -> ")
            {
                actual = format!("{prefix} -> !");
            }
            if symbol.shape.is_none_or(|shape| shape == actual)
                && function
                    .symbol
                    .asm_name
                    .as_deref()
                    .is_none_or(|name| name.trim_start_matches('\u{1}') == function.name)
            {
                self.support_functions.insert(
                    function.value.id,
                    SupportFunction {
                        symbol,
                        shape: actual,
                        vectors: libc_catalog::signature_vectors(
                            &ty,
                            &module.c_types,
                            module.c_types.bindings.get(&function.value.id).copied(),
                        ),
                    },
                );
            }
        }
        for global in &module.globals {
            if global.definition
                || global.provenance.system_header.is_none()
                || !matches!(global.linkage, ir::Linkage::External)
                || matches!(global.variable.storage, ir::StorageDuration::Thread)
                || global.symbol.weak
                || global.symbol.alias.is_some()
                || !global.variable.access.is_plain()
            {
                continue;
            }
            let Some(symbol) = libc_catalog::lookup(&global.variable.name, target, Kind::Global)
            else {
                continue;
            };
            if global
                .symbol
                .asm_name
                .as_deref()
                .is_none_or(|name| name.trim_start_matches('\u{1}') == global.variable.name)
            {
                self.support_globals.insert(global.variable.id, symbol);
            }
        }
    }
}

impl ModuleLowerer<'_> {
    pub(super) fn declare_support_function(&mut self, id: BindingId) -> bool {
        let Some(symbol) = self.tables.support_functions.get(&id) else {
            return false;
        };
        self.items.push(use_symbol(
            symbol.symbol.rust_path,
            &self.tables.names[&id].rust,
        ));
        true
    }

    pub(super) fn declare_support_global(&mut self, id: BindingId) -> bool {
        let Some(symbol) = self.tables.support_globals.get(&id) else {
            return false;
        };
        self.items
            .push(use_symbol(symbol.rust_path, &self.tables.bindings[&id]));
        true
    }
}

pub(super) fn unexplicit_integer_literal(
    mut value: &ir::Value,
    macro_values: &HashMap<slate_parser::ast::NodeId, Vec<slate_ir::MacroWrap>>,
) -> bool {
    loop {
        if macro_values.contains_key(&value.node.id) {
            return false;
        }
        match &value.node.value {
            ValueKind::Convert {
                reason, operand, ..
            } if *reason != ir::ConversionReason::Explicit => {
                value = operand;
            }
            ValueKind::Convert { .. } => return false,
            ValueKind::Constant(Number::Integer(_) | Number::SignedInteger(_)) => return true,
            _ => return false,
        }
    }
}

impl FunctionLowerer<'_, '_> {
    pub(super) fn support_argument(
        &mut self,
        argument: &ir::Value,
        lowered: Expr,
        expected: &str,
        vector: Option<libc_catalog::VectorType>,
    ) -> Result<Expr> {
        let ty = self.tables.resolve_type(&argument.ty);
        let expected = catalog_type(&expected.replace("libc::", "slate_support::"));
        if vector.is_some()
            || matches!(ty, ir::Type::Pointer { pointee, space: _, .. } if matches!(self.tables.resolve_type(pointee), ir::Type::Function { .. }))
        {
            return Ok(Expr::Transmute {
                from: self.lower_type(&argument.ty)?,
                to: expected,
                expr: Box::new(lowered),
            });
        }
        let conversion = match (ty, &expected) {
            (ir::Type::Numeric(_), rust::Type::Prim(prim)) => self
                .integer_width(&argument.ty)
                .zip(rust::IntegerWidth::of_prim(
                    *prim,
                    self.tables.target.pointer_width,
                ))
                .map(|(from, to)| rust::ImplicitConversion::Integer {
                    from,
                    to,
                    pointer_bits: self.tables.target.pointer_width,
                }),
            (ir::Type::Pointer { .. }, rust::Type::Ptr { .. }) => {
                Some(rust::ImplicitConversion::DataPointer)
            }
            _ => None,
        };
        if let Some(conversion) = conversion {
            let from = self.lower_value_type(argument)?;
            let cast = Expr::implicit_cast(lowered, expected.clone(), from, conversion);
            if matches!(expected, rust::Type::Prim(_))
                && unexplicit_integer_literal(argument, self.tables.macro_values)
            {
                return Ok(crate::backend::engine::fit_literal(cast, &expected));
            }
            return Ok(cast);
        }
        match ty {
            ir::Type::Bool | ir::Type::Numeric(_) | ir::Type::Pointer { .. } => {
                Ok(Expr::cast(lowered, expected))
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "the types `as` converts to the catalog's spelling are listed; any other argument is passed in its own lowered type"
            )]
            _ => Ok(lowered),
        }
    }

    pub(super) fn support_constant(
        &mut self,
        expansion: slate_parser::ast::MacroExpansionId,
        value: &ir::Value,
    ) -> Option<Result<Expr>> {
        let definition = self.tables.macros.definition(expansion);
        definition.provenance.system_header?;
        if definition.parameters.is_some() {
            return None;
        }
        let symbol =
            libc_catalog::lookup(&definition.name, &self.tables.target.triple, Kind::Constant)?;
        self.tables.resolve_type(&value.ty).integer_bits()?;
        Some(self.lower_value_type(value).map(|ty| {
            Expr::cast(
                Expr::Path(rust::Path::new(
                    symbol.rust_path.split("::").map(rust::Ident::from),
                )),
                ty,
            )
        }))
    }
}
