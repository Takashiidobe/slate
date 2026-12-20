use super::abi::{AbiClassifier, AbiOperand};
use super::ctype::QualType;
use super::hir::{self, DeclKind, ExprKind, ItemKind, StmtKind};
use super::names::ItemResolution;
use super::numeric::{Context, ResolveError};
use super::types::TypeResolver;
use crate::ast::Span;
use crate::ir::{
    Access, BindingId, ConversionReason, Function, Linkage, Module, Parameter, Parameters, Value,
};

impl ItemResolution {
    fn checked_item(&self) -> Result<&hir::Item, ResolveError> {
        self.checked
            .as_ref()
            .ok_or(ResolveError::Internal("item not checked"))
    }
}

impl super::Sema<'_> {
    pub fn expression_roots(&mut self) -> Result<Vec<Value>, ResolveError> {
        let context = Context::for_dialect(self.types.dialect());
        let mut values = Vec::new();
        for item in &self.items {
            let body = match &item.checked_item()?.kind {
                ItemKind::Empty => continue,
                ItemKind::Function(body) => body.as_ref().map_err(Clone::clone)?,
                _ => {
                    return Err(ResolveError::Unimplemented(
                        "declaration in expression dump",
                    ));
                }
            };
            if let Some(error) = &body.statements.error {
                return Err((**error).clone());
            }
            let mut pending = body.statements.ids.clone();
            pending.reverse();
            while let Some(stmt) = pending.pop() {
                let root = match self.types.hir[stmt].kind {
                    StmtKind::MacroRegion { ref statements, .. } => {
                        pending.extend(statements.iter().rev());
                        continue;
                    }
                    StmtKind::Expr(id) => id,
                    StmtKind::Return(Some(id)) => match self.types.hir[id].kind {
                        ExprKind::Convert { step, operand }
                            if step.reason == ConversionReason::Return =>
                        {
                            operand
                        }
                        _ => id,
                    },
                    StmtKind::Comment(_) | StmtKind::Return(None) => continue,
                    _ => return Err(ResolveError::Unimplemented("statement in expression dump")),
                };
                values.push(self.types.fold(&context, root)?.value);
            }
        }
        Ok(values)
    }

    pub fn type_module(&mut self) -> Result<Module, ResolveError> {
        let mut view = TypeView {
            module: self.types.empty_module(),
            types: &mut self.types,
            next_binding: 0,
        };
        view.module.types.extend(view.types.spanned_definitions());
        let mut local = vec![false; view.module.types.len()];
        for item in &self.items {
            let item = item.checked_item()?;
            match &item.kind {
                ItemKind::Empty | ItemKind::Pragma(_) => {}
                ItemKind::Asm(_) => {
                    return Err(ResolveError::Unimplemented("declaration in type view"));
                }
                ItemKind::Function(body) => {
                    let body = body.as_ref().map_err(Clone::clone)?;
                    local[body.statements.local_types.clone()].fill(true);
                    let header = &body.header;
                    view.function(
                        &item.site,
                        &header.name,
                        header.ty,
                        &header.parameters,
                        header.linkage,
                    )?;
                }
                ItemKind::Declaration(group) => {
                    for &id in &group.as_ref().map_err(Clone::clone)?.declarators {
                        view.declaration(id)?;
                    }
                }
            }
        }
        view.module
            .types
            .retain(|ty| !local[ty.value.id.0 as usize]);
        Ok(view.module)
    }
}

struct TypeView<'a> {
    module: Module,
    types: &'a mut TypeResolver,
    next_binding: u32,
}

impl TypeView<'_> {
    fn binding(&mut self) -> BindingId {
        let id = BindingId(self.next_binding);
        self.next_binding += 1;
        id
    }

    fn declaration(&mut self, id: hir::DeclId) -> Result<(), ResolveError> {
        let decl = &self.types.hir[id];
        match decl.kind.as_ref().map_err(Clone::clone)? {
            DeclKind::Typedef { alias, ty } => {
                let id = self.module.types[alias.0 as usize].id;
                self.module
                    .metadata
                    .insert(id, self.types.render(*ty).entries());
                Ok(())
            }
            DeclKind::Function(function) => {
                let site = decl.site.clone();
                let name = decl
                    .name
                    .clone()
                    .ok_or(ResolveError::Internal("function name"))?;
                let function = function.clone();
                let declared = function
                    .declared
                    .as_ref()
                    .ok_or(ResolveError::Unimplemented(
                        "non-function declaration in type view",
                    ))?;
                let params = function
                    .parameters
                    .as_deref()
                    .ok_or(ResolveError::Unimplemented(
                        "non-function declaration in type view",
                    ))?;
                self.function(&site, &name, function.ty, params, declared.linkage)
            }
            DeclKind::Object(_) => Err(ResolveError::Unimplemented(
                "non-function declaration in type view",
            )),
        }
    }

    fn function(
        &mut self,
        site: &Span<()>,
        name: &str,
        ty: QualType,
        params: &hir::Parameters,
        linkage: Linkage,
    ) -> Result<(), ResolveError> {
        let (ret, ..) = self
            .types
            .ctypes
            .function_parts(ty)
            .ok_or(ResolveError::Internal("function declarator"))?;
        let return_type = self.types.layout(ret);
        let result = return_type.clone().map(|ty| AbiOperand {
            ty,
            atomic: self.types.ctypes.quals(ret).is_atomic,
        });
        let mut operands = Vec::new();
        let parameters = match params {
            hir::Parameters::Unprototyped => Parameters::Unprototyped,
            hir::Parameters::Prototype {
                fixed, variadic, ..
            } => {
                let mut parameters = Vec::new();
                for checked in fixed {
                    let resolved = checked.promoted.as_ref().map_or(checked.ty, |p| p.ty);
                    let shape = self.types.parameter_shape(resolved, checked.array)?;
                    operands.push(AbiOperand {
                        ty: shape.ty.clone(),
                        atomic: shape.qualifiers.is_atomic,
                    });
                    let parameter = checked.site.derive(Parameter {
                        id: self.binding(),
                        name: checked.name.clone(),
                        ty: shape.ty,
                        restrict: shape.qualifiers.is_restrict,
                        is_const: shape.qualifiers.is_const,
                        access: Access {
                            volatile: shape.qualifiers.is_volatile,
                            atomic: shape.qualifiers.is_atomic,
                            align: None,
                        },
                        array: shape.array,
                    });
                    self.module
                        .annotate(&parameter, self.types.render(resolved).entries());
                    self.module
                        .comments
                        .own_groups(parameter.id, &checked.comments);
                    parameters.push(parameter);
                }
                Parameters::Prototype {
                    fixed: parameters,
                    variadic: *variadic,
                }
            }
        };
        let abi = AbiClassifier::new(self.types, &self.module.target).declaration_parts(
            result.as_ref(),
            &operands,
            matches!(parameters, Parameters::Prototype { variadic: true, .. }),
            self.types.ctypes.function_convention(ty),
        )?;
        let function = site.derive(Function {
            id: self.binding(),
            name: name.into(),
            parameters,
            return_type,
            abi,
            linkage,
            symbol: Default::default(),
            semantics: Default::default(),
            body: None,
            fallthrough: None,
        });
        self.module
            .annotate(&function, self.types.render(ret).entries());
        self.module.functions.push(function);
        Ok(())
    }
}
