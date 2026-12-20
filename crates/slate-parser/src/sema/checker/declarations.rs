use super::*;

impl Checker<'_, '_> {
    pub(super) fn assertion(&mut self, assertion: &StaticAssert) {
        self.expression(&assertion.condition);
        self.errors
            .extend(static_assertion_error(self.types, assertion));
    }

    fn declare_object<T>(
        &mut self,
        at: &Span<T>,
        node: NodeId,
        ty: QualType,
        alignment: Option<u64>,
        linkage: Option<Linkage>,
        register: bool,
    ) -> Result<(), ResolveError> {
        let Some(&declared) = self.types.declarations.get(&node) else {
            return Ok(());
        };
        let mut id = declared;
        if let Some(overloads) = self.types.overload_sets.get(&id).cloned() {
            let passes_object_size = self.types.passes_object_size.contains(&id);
            let earlier = overloads.iter().copied().find(|&other| {
                other != id
                    && self.types.passes_object_size.contains(&other) == passes_object_size
                    && self
                        .types
                        .entities
                        .ty(&other)
                        .is_some_and(|earlier| self.types.ctypes.compatible(earlier, ty))
            });
            if let Some(earlier) = earlier {
                self.types.merge_overload_redeclaration(node, id, earlier);
                id = earlier;
            }
            if matches!(linkage, Some(Linkage::External)) {
                self.types.external_overloads.insert(id);
            }
        }
        let ty = self.types.inherit_convention(id, ty);
        let previous = self.types.entities.ty(&id);
        self.types.entities.declare(id, ty, register);
        let merged = match self.types.merge_redeclaration(id, previous, ty) {
            Ok(Some(message)) => {
                self.types.warn(Warning::ConflictingTypes, message, at);
                Ok(())
            }
            merged => merged.map(drop),
        };
        if self.types.ctypes.is_function(ty)
            && let Some(declared) = self.types.entities.ty(&id)
        {
            self.declared_types.insert(node, declared);
        }
        if let Some(linkage) = linkage {
            self.types.entities.merge_declaration(
                id,
                linkage,
                None,
                false,
                SymbolAttributes::default(),
            );
        }
        let _ = self.types.entities.merge_request(
            id,
            ObjectRequest {
                alignment,
                common: None,
            },
        );
        merged
    }

    fn mangle_external_overload(
        &mut self,
        node: NodeId,
        name: Option<&str>,
        ty: QualType,
        definition: bool,
    ) {
        let (Some(&id), Some(name)) = (self.types.declarations.get(&node), name) else {
            return;
        };
        if !self.types.external_overloads.contains(&id) {
            return;
        }
        if self.types.dialect().target().environment == TargetEnvironment::Msvc {
            if definition {
                self.unsupported_declarations.insert(
                    node,
                    ResolveError::Unimplemented("definition of an extern overloadable function"),
                );
            }
            return;
        }
        let Some((_, params, variadic, _)) = self.types.ctypes.function_parts(ty) else {
            return;
        };
        let params = params.to_vec();
        let resolver: &mut TypeResolver = self.types;
        let mangled = itanium_function_symbol(
            &mut resolver.ctypes,
            &resolver.definitions,
            name,
            &params,
            variadic,
        );
        if mangled.is_none() {
            self.unsupported_declarations.insert(
                node,
                ResolveError::Unimplemented("Itanium mangling of an extern overloadable signature"),
            );
        }
    }

    fn extern_inline_only(
        &self,
        specifiers: &DeclarationSpecifiers,
        attributes: &[&Span<Attribute>],
    ) -> bool {
        let dialect = self.types.dialect();
        let microsoft = dialect.target().environment == TargetEnvironment::Msvc;
        specifiers.is_inline
            && specifiers.storage == StorageClass::Extern
            && (attributes
                .iter()
                .any(|attribute| matches!(attribute.value, Attribute::GnuInline))
                || (!microsoft && dialect.inline_semantics() == InlineSemantics::SupressDef))
    }

    pub(super) fn function(
        &mut self,
        node: NodeId,
        at: Span<()>,
        file_scope: bool,
        function: &FunctionDefinition,
    ) -> (
        CheckedStatements,
        Result<std::sync::Arc<crate::sema::hir::FunctionHeader>, ResolveError>,
    ) {
        let enclosing_scope = std::mem::replace(&mut self.in_function, true);
        let attributes = function
            .specifiers
            .attributes_with(&function.declarator, &function.attributes)
            .collect::<Vec<_>>();
        self.function_rules(&at, node, &function.specifiers, &attributes, None);
        self.weakref(&at, attributes.iter().copied(), true, false);
        let symbol = self
            .types
            .check_attributes(attributes.iter().copied(), Subject::Function)
            .and_then(|()| {
                crate::sema::module::function_symbol(
                    attributes.iter().copied(),
                    None,
                    self.types.flavor().is_clang(),
                )
            });
        let identifier_list = matches!(
            function.declarator.function_parameters(),
            Some(ParameterList::IdentifierList { .. })
        );
        let (parameter_error, parameters) = self.declare_parameters(
            function.declarator.function_parameters(),
            identifier_list,
            true,
        );
        let mut names = None;
        let mut returns = Returns::Unknown;
        let mut facts = Err(ResolveError::Internal("missing declaration binding"));
        let resolved = self
            .types
            .resolve(&function.specifiers, &function.declarator)
            .and_then(|ty| self.types.apply_convention(ty, &function.attributes));
        self.resolution(&at, &resolved);
        if !identifier_list
            && let Ok(ty) = resolved
            && let Some(id) = self.types.declarations.get(&node).copied()
        {
            self.prototype_conflict(id, ty, &at, true);
        }
        if let Ok(ty) = resolved {
            let linkage = file_scope.then(|| linkage(function.specifiers.storage));
            let declared = self.declare_object(&at, node, ty, None, linkage.flatten(), false);
            self.report(&at, declared);
            if let Some(id) = self.types.declarations.get(&node).copied() {
                facts = self.function_facts(id, node, &function.specifiers, &attributes);
            }
            if let Some(id) = self.types.declarations.get(&node).copied()
                && self.types.external_overloads.contains(&id)
                && self.extern_inline_only(&function.specifiers, &attributes)
            {
                self.types.external_overloads.remove(&id);
            }
            self.mangle_external_overload(node, function.declarator.name(), ty, true);
            let name = function.declarator.name();
            if self.types.features().ms_extensions
                && let Some(name) = name
            {
                self.msvc_seen_functions.insert(name.to_owned());
            }
            names = name.map(|name| self.types.function_names(ty, name));
            if let Some((returned, ..)) = self.types.ctypes.function_parts(ty) {
                if self.types.is_incomplete_record(returned) {
                    self.reject(&at, "incomplete result type in function definition");
                }
                returns = if self.types.ctypes.is_void(returned) {
                    Returns::Void
                } else {
                    Returns::Value(returned)
                };
            }
        }
        let enclosing_context = std::mem::replace(
            &mut self.context,
            StatementContext {
                returns,
                ..StatementContext::default()
            },
        );
        let enclosing = std::mem::replace(&mut self.types.function_names, names);
        let first_local = self.types.definitions.len();
        let mut body = self.compound(&function.body);
        body.local_types = first_local..self.types.definitions.len();
        if let Some(error) = parameter_error {
            body.error = Some(Box::new(error));
        }
        self.asm_goto_scopes();
        self.seh_goto_scopes();
        self.types.function_names = enclosing;
        self.context = enclosing_context;
        self.in_function = enclosing_scope;
        if identifier_list {
            self.types.warn(
                Warning::DeprecatedNonPrototype,
                "a function definition without a prototype is deprecated in all versions of C and is not supported in C23",
                &at,
            );
            if let Ok(ty) = resolved
                && let Some(id) = self.types.declarations.get(&node).copied()
            {
                self.prototype_conflict(id, ty, &at, true);
            }
        }
        let binding = self.types.declarations.get(&node).copied();
        let inherited = match (&resolved, binding) {
            (Ok(ty), Some(id)) => Ok(self.types.inherit_convention(id, *ty)),
            (resolved, _) => resolved.clone(),
        };
        let header = (|| {
            let mut symbol = symbol?;
            let ty = inherited?;
            let name = function
                .declarator
                .name()
                .ok_or(ResolveError::Internal("unnamed function"))?;
            self.types.pragmas.apply(name, &mut symbol);
            let linkage = if file_scope {
                crate::sema::module::linkage(function.specifiers.storage)?
            } else {
                Linkage::Internal
            };
            Ok(std::sync::Arc::new(crate::sema::hir::FunctionHeader {
                linkage,
                declaration: node,
                redeclared: self.redeclaration(node)?,
                binding: binding.ok_or(ResolveError::Internal("missing declaration binding"))?,
                name: name.to_owned(),
                ty,
                storage: function.specifiers.storage,
                facts: facts?,
                symbol,
                parameters: parameters?,
            }))
        })();
        (body, header)
    }

    fn redeclaration(&mut self, node: NodeId) -> Result<QualType, ResolveError> {
        if let Some(error) = self.unsupported_declarations.remove(&node) {
            return Err(error);
        }
        self.declared_types
            .remove(&node)
            .ok_or(ResolveError::Internal(
                "declaration type not recorded by the checker",
            ))
    }

    pub(super) fn implicit_function(&mut self, id: BindingId) {
        let Some(binding) = self
            .names
            .bindings
            .iter()
            .find(|binding| binding.value.id == id)
        else {
            return;
        };
        let name = &binding.name;
        let flavor = self.types.dialect().flavor();
        let unknown_builtin = flavor.is_clang() && name.starts_with("__builtin_");
        let message = match flavor {
            CompilerFlavor::Clang if unknown_builtin => format!("use of unknown builtin '{name}'"),
            CompilerFlavor::Msvc => {
                format!("implicit declaration of function '{name}'; assuming extern returning int")
            }
            CompilerFlavor::Clang if self.types.dialect().standard().at_least_c99() => format!(
                "call to undeclared function '{name}'; ISO C99 and later do not support implicit function declarations"
            ),
            CompilerFlavor::Clang | CompilerFlavor::Gcc => {
                format!("implicit declaration of function '{name}'")
            }
        };
        if unknown_builtin {
            self.types.warn_error_by_default(
                Warning::ImplicitFunctionDeclaration,
                &message,
                binding,
            );
        } else {
            self.types
                .warn(Warning::ImplicitFunctionDeclaration, &message, binding);
        }
    }

    pub(super) fn captured_write(&mut self, target: &Expr) {
        let mut named = target;
        while let ExprKind::Paren(inner) = &named.value {
            named = inner;
        }
        if !matches!(named.value, ExprKind::Identifier(_)) {
            return;
        }
        let (Some(range), Some(&id)) = (
            self.block_ranges.last(),
            self.types.references.get(&named.id),
        ) else {
            return;
        };
        let local = self
            .names
            .bindings
            .get(id.0 as usize)
            .is_some_and(|binding| {
                matches!(binding.kind, BindingKind::Object | BindingKind::Parameter)
            })
            && self.types.entities.linkage(id).is_none()
            && !matches!(
                self.types.entities.storage(id),
                Some(StorageDuration::Static | StorageDuration::Thread)
            );
        if id.0 < range.start && local && !self.types.block_variables.contains(&id) {
            self.reject(
                target,
                "variable is not assignable (missing __block type specifier)",
            );
        }
    }

    pub(super) fn block_literal(&mut self, expr: &Expr, block: &BlockLiteral) {
        let at = expr.derive(());
        let enclosing_scope = std::mem::replace(&mut self.in_function, true);
        let (parameter_error, parameters) = self.declare_parameters(
            block.signature.declarator.function_parameters(),
            false,
            true,
        );
        let resolved = self
            .types
            .resolve(&block.signature.specifiers, &block.signature.declarator);
        self.resolution(&at, &resolved);
        let mut returns = Returns::Unknown;
        let mut declared = None;
        if let Ok(ty) = resolved
            && let Some((returned, ..)) = self.types.ctypes.function_parts(ty)
        {
            declared = Some(ty);
            returns = if block.deduced_return {
                Returns::Deduce(None)
            } else if self.types.ctypes.is_void(returned) {
                Returns::Void
            } else {
                Returns::Value(returned)
            };
        }
        let enclosing_context = std::mem::replace(
            &mut self.context,
            StatementContext {
                returns,
                ..StatementContext::default()
            },
        );
        let range = self.names.block_ranges.get(&expr.id).cloned();
        self.block_ranges.extend(range.clone());
        let names = declared.map(|ty| self.types.block_function_names(ty));
        let enclosing_names = std::mem::replace(&mut self.types.function_names, names);
        let body = self.compound(&block.body).finish();
        let body = parameter_error.map_or(body, Err);
        self.asm_goto_scopes();
        self.seh_goto_scopes();
        self.types.function_names = enclosing_names;
        if range.is_some() {
            self.block_ranges.pop();
        }
        let returns = std::mem::replace(&mut self.context, enclosing_context).returns;
        self.in_function = enclosing_scope;
        let Some(ty) = declared else {
            return;
        };
        let signature = match returns {
            Returns::Deduce(deduced) => self.types.deduced_block_signature(ty, deduced),
            _ => ty,
        };
        let outer = range.map_or_else(Vec::new, |range| {
            crate::sema::block::outer_references(&self.types.references, block, range.start)
        });
        let body = body.and_then(|statements| {
            Ok(crate::sema::hir::BlockBody {
                parameters: parameters?,
                statements,
            }
            .into())
        });
        let built = self.types.build_block(expr, signature, outer, body);
        self.report(expr, built);
    }

    fn declare_parameters(
        &mut self,
        parameters: Option<&ParameterList>,
        identifier_list: bool,
        definition: bool,
    ) -> (
        Option<ResolveError>,
        Result<crate::sema::hir::Parameters, ResolveError>,
    ) {
        let mut error = None;
        let mut built = Ok(());
        let mut forward_parameters = Vec::new();
        let mut fixed = Vec::new();
        let forward = parameters.map_or(&[][..], ParameterList::forward_parameters);
        let declared = parameters.map_or(&[][..], ParameterList::parameters);
        for (index, parameter) in forward.iter().chain(declared).enumerate() {
            let mut promoted = None;
            let evaluated = definition && index >= forward.len();
            self.types.definition_parameters = evaluated;
            let result = self.parameter_rules(parameter);
            if index >= forward.len() && error.is_none() {
                error = result.err();
            }
            self.specifier(&parameter.specifiers.ty);
            self.declarator(&parameter.declarator);
            if evaluated {
                self.types
                    .bind_declaration_extents(&parameter.specifiers.ty, &parameter.declarator);
            }
            let provisional = std::mem::replace(&mut self.types.provisional_extents, true);
            self.tag(&parameter.specifiers.ty);
            let resolved = self
                .types
                .resolve_parameter(&parameter.specifiers, &parameter.declarator);
            self.types.provisional_extents = provisional;
            self.resolution(parameter, &resolved);
            if let Ok(resolved) = resolved
                && !self.types.ctypes.is_void(resolved)
            {
                let declared_array = parameter.declarator.array_parameter().unwrap_or_default();
                let adjusted = self
                    .types
                    .adjusted_parameter(resolved, declared_array.qualifiers.into());
                if self.types.is_incomplete_record(adjusted) {
                    self.reject(parameter, "variable has incomplete type");
                }
                let register = parameter.specifiers.storage == StorageClass::Register;
                let attributes = parameter
                    .specifiers
                    .attributes_with(&parameter.declarator, &parameter.attributes);
                let alignment = crate::sema::types::requested_alignment(self.types, attributes)
                    .ok()
                    .flatten();
                let declared = self.declare_object(
                    parameter,
                    parameter.id,
                    adjusted,
                    alignment,
                    None,
                    register,
                );
                self.report(parameter, declared);
                if identifier_list {
                    match self.types.promoted_parameter_steps(resolved, adjusted) {
                        Ok(steps) => promoted = steps,
                        Err(rejection) => self.reject_with(parameter, rejection),
                    }
                }
            }
            if built.is_err() {
                continue;
            }
            built = if index < forward.len() {
                match (resolved, parameter.declarator.name()) {
                    (Ok(ty), Some(_)) => self
                        .types
                        .declarations
                        .get(&parameter.id)
                        .copied()
                        .ok_or(ResolveError::Internal("missing declaration binding"))
                        .map(|binding| {
                            forward_parameters.push(crate::sema::hir::ForwardParameter {
                                binding,
                                ty,
                                array: parameter.declarator.array_parameter().unwrap_or_default(),
                            });
                        }),
                    (Ok(_), None) => Ok(()),
                    (Err(error), _) => Err(error),
                }
            } else {
                self.parameter_decl(parameter, resolved, promoted, evaluated)
                    .map(|decl| fixed.push(decl))
            };
        }
        self.types.definition_parameters = false;
        let parameters = built.and_then(|()| {
            let parameters =
                parameters.ok_or(ResolveError::Internal("missing function parameters"))?;
            Ok(self.parameters_of(parameters, forward_parameters, fixed))
        });
        (error, parameters)
    }

    fn prototype_parameters(
        &mut self,
        list: &ParameterList,
    ) -> Result<crate::sema::hir::Parameters, ResolveError> {
        let mut fixed = Vec::new();
        for parameter in list.parameters() {
            let provisional = std::mem::replace(&mut self.types.provisional_extents, true);
            let resolved = self
                .types
                .resolve_parameter(&parameter.specifiers, &parameter.declarator);
            self.types.provisional_extents = provisional;
            fixed.push(self.parameter_decl(parameter, resolved, None, false)?);
        }
        Ok(self.parameters_of(list, Vec::new(), fixed))
    }

    fn parameters_of(
        &self,
        list: &ParameterList,
        forward: Vec<crate::sema::hir::ForwardParameter>,
        fixed: Vec<crate::sema::hir::ParameterDecl>,
    ) -> crate::sema::hir::Parameters {
        if matches!(list, ParameterList::Empty) && !self.types.features().empty_parens_are_prototype
        {
            return crate::sema::hir::Parameters::Unprototyped;
        }
        crate::sema::hir::Parameters::Prototype {
            forward,
            fixed,
            variadic: list.is_variadic(),
        }
    }

    fn parameter_decl(
        &mut self,
        parameter: &ParameterDeclaration,
        resolved: Result<QualType, ResolveError>,
        promoted: Option<crate::sema::hir::PromotedParameter>,
        evaluated: bool,
    ) -> Result<crate::sema::hir::ParameterDecl, ResolveError> {
        let attributes = || {
            parameter
                .specifiers
                .attributes_with(&parameter.declarator, &parameter.attributes)
        };
        let alignment = crate::sema::types::requested_alignment(self.types, attributes())?;
        if let Some(alignment) = alignment {
            let rejected_by = if attributes()
                .any(|attribute| matches!(&attribute.value, Attribute::AlignAs(_)))
            {
                "clang and gcc"
            } else {
                "gcc"
            };
            self.types.warn(
                Warning::ParameterAlignment,
                &format!(
                    "alignment of {alignment} on a function parameter is rejected by {rejected_by}"
                ),
                parameter,
            );
        }
        let ty = resolved?;
        self.types.check_function_type_attributes(
            attributes(),
            ty,
            crate::sema::types::DeclaredAs::Parameter,
        );
        let metadata = self.types.c_attribute_metadata(attributes())?;
        let evaluations = if evaluated {
            self.types
                .declaration_evaluations(Some(&parameter.specifiers.ty), &parameter.declarator)?
        } else {
            Vec::new()
        };
        let name = parameter.declarator.name().map(str::to_owned);
        let binding = self.types.declarations.get(&parameter.id).copied();
        if name.is_some() && binding.is_none() {
            return Err(ResolveError::Internal("named parameter without a binding"));
        }
        Ok(crate::sema::hir::ParameterDecl {
            site: Site::new(parameter),
            comments: parameter.comments.clone(),
            evaluations,
            binding,
            name,
            ty,
            array: parameter.declarator.array_parameter().unwrap_or_default(),
            register: parameter.specifiers.storage == StorageClass::Register,
            alignment,
            promoted,
            metadata,
        })
    }

    pub(super) fn declaration<T>(
        &mut self,
        at: &Span<T>,
        declaration: &Declaration,
        global: bool,
    ) -> crate::sema::hir::CheckedGroup {
        let mut group = crate::sema::hir::DeclGroup {
            site: Site::new(at),
            storage: declaration.specifiers.storage,
            tag: None,
            tag_definition: None,
            evaluations: Vec::new(),
            declarators: Vec::with_capacity(declaration.declarators.len()),
        };
        if global {
            crate::sema::validate::check_file_declaration(
                self.unit,
                &group.site,
                declaration,
                &mut self.structural_errors,
            );
        }
        if declaration.declarators.is_empty() {
            for attribute in &declaration.specifiers.attributes {
                self.types.warn(
                    Warning::IgnoredAttributes,
                    "attribute ignored; place it after the tag keyword to apply it to the type",
                    attribute,
                );
            }
            if !self.types.declare_forward_tag(&declaration.specifiers) {
                self.tag(&declaration.specifiers.ty);
                let resolved = self
                    .types
                    .resolve(&declaration.specifiers, &Declarator::Abstract);
                self.resolution(at, &resolved);
                resolved?;
            }
            group.tag = self.types.defined_tag_type(&declaration.specifiers);
            if let TypeSpecifier::Tag(TagSpecifier::Definition(tag)) = &declaration.specifiers.ty {
                group.tag_definition = self.types.tag_site(*tag);
            }
            if !global
                && let TypeSpecifier::Tag(TagSpecifier::Definition(_)) = &declaration.specifiers.ty
            {
                group.evaluations = self.types.declaration_evaluations(
                    Some(&declaration.specifiers.ty),
                    &Declarator::Abstract,
                )?;
            }
            return Ok(group.into());
        }
        self.specifier(&declaration.specifiers.ty);
        self.tag(&declaration.specifiers.ty);
        group.tag = self.types.defined_tag_type(&declaration.specifiers);
        let inferred = matches!(declaration.specifiers.ty, TypeSpecifier::Inferred);
        if inferred
            && self.types.flavor().is_gcc()
            && let [_, second, ..] = declaration.declarators.as_slice()
        {
            self.reject(second, "'auto' may only be used with a single declarator");
        }
        let mut deduced = None;
        for (index, declarator) in declaration.declarators.iter().enumerate() {
            if global {
                crate::sema::validate::check_file_declarator(
                    self.unit,
                    &group.site,
                    &declaration.specifiers,
                    declarator,
                    &mut self.structural_errors,
                );
            }
            let kind =
                self.check_init_declarator(at, declaration, declarator, global, &mut deduced);
            let evaluations = if global || kind.is_err() {
                Ok(Vec::new())
            } else {
                if index == 0 {
                    group.evaluations = self.types.declaration_evaluations(
                        Some(&declaration.specifiers.ty),
                        &Declarator::Abstract,
                    )?;
                }
                self.types
                    .declaration_evaluations(None, &declarator.declarator)
            };
            let (evaluations, kind) = match evaluations {
                Ok(evaluations) => (evaluations, kind),
                Err(error) => (Vec::new(), Err(error)),
            };
            group
                .declarators
                .push(self.types.hir.add_decl(crate::sema::hir::Decl {
                    site: Site::new(declarator),
                    name: declarator.declarator.name().map(str::to_owned),
                    evaluations,
                    kind,
                })?);
        }
        Ok(group.into())
    }

    fn check_init_declarator<T>(
        &mut self,
        at: &Span<T>,
        declaration: &Declaration,
        declarator: &InitDeclarator,
        global: bool,
        deduced: &mut Option<QualType>,
    ) -> Result<HirDeclKind, ResolveError> {
        self.declarator(&declarator.declarator);
        if (declaration.specifiers.is_block
            || declaration.specifiers.is_thread_local
            || matches!(
                declaration.specifiers.storage,
                StorageClass::Static | StorageClass::Extern
            ))
            && let Some(&id) = self.names.declarations.get(&declarator.id)
        {
            self.types.block_variables.insert(id);
        }
        let name = declarator
            .declarator
            .name()
            .ok_or(ResolveError::Internal("unnamed declaration"))?;
        let mut walked = false;
        let deduced_value = if matches!(declaration.specifiers.ty, TypeSpecifier::Inferred) {
            self.deduction(declaration, declarator, deduced, &mut walked)
        } else {
            None
        };
        let mut initialized = None;
        let provisional = std::mem::replace(&mut self.types.provisional_extents, true);
        let folds_bounds = self
            .types
            .folds_object_bounds(global, declaration.specifiers.storage);
        let folding = std::mem::replace(&mut self.types.fold_const_objects, folds_bounds);
        if !global {
            self.types
                .bind_declaration_extents(&declaration.specifiers.ty, &declarator.declarator);
        }
        let resolved = self
            .types
            .declarator_type(&declaration.specifiers, declarator);
        self.types.fold_const_objects = folding;
        self.types.provisional_extents = provisional;
        self.resolution(at, &resolved);
        let typedef = match resolved {
            Ok(resolved) if declaration.specifiers.storage == StorageClass::Typedef => {
                Some(self.typedef(declaration, declarator, name, resolved))
            }
            _ => None,
        };
        if let (Ok(resolved), Some(value)) = (&resolved, deduced_value) {
            let resolved = *resolved;
            let result = self.types.check_inferred(resolved, value);
            self.report(declarator, result);
        }
        let object = match resolved {
            Ok(ty) if declaration.specifiers.storage != StorageClass::Typedef => {
                self.object_rules(declaration, declarator, global, ty)
            }
            _ => Ok(None),
        };
        if let Ok(resolved) = resolved
            && declaration.specifiers.storage != StorageClass::Typedef
            && (!self.types.ctypes.is_void(resolved)
                || declaration.specifiers.storage == StorageClass::Extern)
        {
            let sized = self.previously_sized(declarator.id, resolved);
            let completed = self
                .types
                .completed_array(sized, declarator.initializer.as_ref());
            if !global
                && declaration.specifiers.storage != StorageClass::Extern
                && self.types.is_incomplete_record(completed)
            {
                self.reject(declarator, "variable has incomplete type");
            }
            let storage = declaration.specifiers.storage;
            let (requested, linkage) = if let Ok(Some(object)) = &object {
                (object.request.alignment, object.linkage)
            } else {
                let attributes = declaration
                    .specifiers
                    .attributes_with(&declarator.declarator, &declarator.attributes);
                let requested =
                    match crate::sema::types::requested_alignment(self.types, attributes) {
                        Ok(requested) => requested,
                        Err(error) => {
                            self.report(declarator, Err(error));
                            None
                        }
                    };
                let nested_forward =
                    !global && storage == StorageClass::Auto && self.types.flavor().is_gcc();
                (
                    requested,
                    if nested_forward {
                        None
                    } else {
                        linkage(storage)
                    },
                )
            };
            if linkage.is_some()
                && self.types.ctypes.is_function(completed)
                && let Some(&binding) = self.names.declarations.get(&declarator.id)
            {
                self.prototype_conflict(binding, completed, &declarator.derive(()), false);
            }
            let register = storage == StorageClass::Register;
            let declared = self.declare_object(
                declarator,
                declarator.id,
                completed,
                requested,
                linkage,
                register,
            );
            self.report(declarator, declared);
            self.mangle_external_overload(
                declarator.id,
                declarator.declarator.name(),
                completed,
                false,
            );
            if !self.types.ctypes.is_function(completed) && !self.variable_array(completed) {
                initialized = Some(completed);
            }
            if declaration.specifiers.is_constexpr
                && let Some(Initializer::Expr(expr)) = &declarator.initializer
                && is_integer_constant(self.types, expr)
                && let Ok(value) = self.types.constant_value(expr)
            {
                self.types.declare_constant(declarator.id, value);
            }
            if declaration.specifiers.is_constexpr
                && let Some(Initializer::List(items)) = &declarator.initializer
                && items.is_empty()
            {
                let empty = Value {
                    ty: self.types.ir_type(completed),
                    node: declarator.derive(ValueKind::Aggregate {
                        members: Vec::new(),
                        zero_fill: true,
                    }),
                };
                if let Ok(value) =
                    self.types
                        .constant_zero(empty, completed, &Site::new(declarator))
                    && crate::sema::types::is_folded(&value)
                {
                    self.types.declare_constant(
                        declarator.id,
                        crate::sema::operand::Operand {
                            value,
                            c: completed,
                        },
                    );
                }
            }
            if self.types.flavor().is_clang()
                && let Some(Initializer::Expr(expr)) = &declarator.initializer
                && is_integer_constant(self.types, expr)
                && let Ok(value) = self.types.folded_integer(expr)
            {
                self.types
                    .declare_folded_object(declarator.id, expr, completed, value);
            }
        }
        let mut plan = None;
        if let Some(initializer) = &declarator.initializer {
            if (global || declaration.specifiers.storage == StorageClass::Static)
                && let Err((expr, reason)) =
                    InvalidConstantArithmetic::new(self.types, self.unit.dialect.flavor())
                        .visit_initializer(initializer)
            {
                self.errors.push(error(
                    expr.provenance,
                    expr.expansion,
                    format!("initializer element is not a compile-time constant: {reason}"),
                ));
            }
            if !walked {
                self.initializer(initializer);
            }
            if let Some(to) = initialized {
                match self
                    .types
                    .initializer_plan(to, InitializerSource::Initializer(initializer))
                {
                    Ok(recorded) => plan = Some(Ok(recorded)),
                    Err(error) => {
                        plan = Some(Err(error.error.clone()));
                        self.element(declarator, Err(error));
                    }
                }
            }
        }

        typedef.unwrap_or_else(|| {
            let ty = resolved?;
            let binding = self.types.declarations.get(&declarator.id).copied();
            let Some(properties) = object? else {
                return self.function_declaration(declaration, declarator, global, ty, binding);
            };
            let binding = binding.ok_or(ResolveError::Internal("missing declaration binding"))?;
            let merged = self
                .types
                .entities
                .ty(&binding)
                .ok_or(ResolveError::Internal("untyped object"))?;
            let initializer = match (&declarator.initializer, plan) {
                (None, _) => crate::sema::hir::ObjectInitializer::None,
                (Some(_), Some(plan)) => crate::sema::hir::ObjectInitializer::Plan(plan?),
                (Some(_), None) if self.variable_array(ty) => {
                    crate::sema::hir::ObjectInitializer::ZeroFill
                }
                (Some(_), None) => {
                    return Err(ResolveError::Internal(
                        "initializer on an object without an initializable type",
                    ));
                }
            };
            Ok(HirDeclKind::Object(
                crate::sema::hir::ObjectDecl {
                    binding,
                    ty,
                    merged,
                    properties,
                    initializer,
                }
                .into(),
            ))
        })
    }

    fn function_declaration(
        &mut self,
        declaration: &Declaration,
        declarator: &InitDeclarator,
        global: bool,
        ty: QualType,
        binding: Option<BindingId>,
    ) -> Result<HirDeclKind, ResolveError> {
        let specifiers = &declaration.specifiers;
        let parameters = match declarator.declarator.function_parameters() {
            Some(list) if self.types.ctypes.is_function(ty) => {
                Some(self.prototype_parameters(list)?.into())
            }
            _ => None,
        };
        let name = declarator
            .declarator
            .name()
            .ok_or(ResolveError::Internal("unnamed declaration"))?;
        let binding = binding
            .or_else(|| {
                self.names
                    .bindings
                    .iter()
                    .find(|b| b.id == declarator.id && b.name == name)
                    .or_else(|| self.names.bindings.iter().find(|b| b.name == name))
                    .map(|b| b.value.id)
            })
            .ok_or(ResolveError::Internal("missing declaration binding"));
        let ty = match binding {
            Ok(id) => self.types.inherit_convention(id, ty),
            Err(_) => ty,
        };
        let attributes = specifiers
            .attributes_with(&declarator.declarator, &declarator.attributes)
            .collect::<Vec<_>>();
        let is_function = self.types.ctypes.is_function(ty);
        self.types.check_function_type_attributes(
            attributes.iter().copied(),
            ty,
            if is_function {
                crate::sema::types::DeclaredAs::Function
            } else {
                crate::sema::types::DeclaredAs::Other
            },
        );
        let binding = binding?;
        let nested_forward =
            !global && specifiers.storage == StorageClass::Auto && self.types.flavor().is_gcc();
        let declared = if !is_function || nested_forward {
            None
        } else {
            self.types
                .check_attributes(attributes.iter().copied(), Subject::Function)?;
            let mut symbol = function_symbol(
                attributes.iter().copied(),
                declarator.asm_label.as_ref(),
                self.types.flavor().is_clang(),
            )?;
            self.types.pragmas.apply(name, &mut symbol);
            Some(crate::sema::hir::DeclaredFunction {
                linkage: declared_linkage(specifiers.storage)?,
                symbol,
                bare_weakref: attributes
                    .iter()
                    .copied()
                    .any(crate::sema::module::is_bare_weakref),
                facts: self.function_facts(binding, declarator.id, specifiers, &attributes)?,
            })
        };
        Ok(HirDeclKind::Function(
            crate::sema::hir::FunctionDeclaration {
                node: declarator.id,
                redeclared: self.redeclaration(declarator.id)?,
                binding,
                ty,
                parameters,
                declared,
            }
            .into(),
        ))
    }

    fn typedef(
        &mut self,
        declaration: &Declaration,
        declarator: &InitDeclarator,
        name: &str,
        resolved: QualType,
    ) -> Result<HirDeclKind, ResolveError> {
        let attributes = declaration
            .specifiers
            .attributes_with(&declarator.declarator, &declarator.attributes);
        let checked = self
            .types
            .check_attributes(attributes.clone(), Subject::Typedef);
        self.report(declarator, checked.clone());
        if checked.is_ok() {
            self.types.check_function_type_attributes(
                attributes.clone(),
                resolved,
                crate::sema::types::DeclaredAs::Other,
            );
        }
        let result = self
            .types
            .reject_variably_modified_redefinition(declarator.id, resolved);
        self.report(declarator, result);
        let explicitly_signed = self.types.explicitly_signed(&declaration.specifiers.ty);
        let alias = self.types.define_alias(
            declarator,
            name.to_owned(),
            resolved,
            explicitly_signed,
            attributes,
        );
        self.report(declarator, alias.clone().map(drop));
        checked.map_err(ResolveError::checked)?;
        Ok(HirDeclKind::Typedef {
            alias: alias.map_err(ResolveError::checked)?,
            ty: resolved,
        })
    }

    pub(super) fn constexpr_literal_type(&self, c: QualType) -> bool {
        let qualifiers = self.types.ctypes.quals(c);
        if qualifiers.is_volatile || qualifiers.is_atomic || qualifiers.is_restrict {
            return false;
        }
        match self.types.ctypes.canonical_kind(c) {
            crate::sema::ctype::CTypeKind::Array { element, .. } => {
                self.constexpr_literal_type(*element)
            }
            crate::sema::ctype::CTypeKind::Record { id, .. } => self
                .types
                .record_fields
                .get(id)
                .is_none_or(|fields| fields.iter().all(|c| self.constexpr_literal_type(*c))),
            #[expect(
                slate::sensitive_wildcard,
                reason = "only arrays and records have members whose qualifiers can make a type non-literal; qualifiers on c itself were checked above"
            )]
            _ => true,
        }
    }

    pub(super) fn constant_literal_initializer(
        &mut self,
        initializer: &Initializer,
        constexpr: bool,
    ) {
        match initializer {
            Initializer::List(items) => {
                for item in items {
                    self.constant_literal_initializer(&item.value, constexpr);
                }
            }
            Initializer::Expr(expr) => {
                if let Err((at, reason)) =
                    InvalidConstantArithmetic::new(self.types, self.unit.dialect.flavor())
                        .visit_expr(expr)
                {
                    self.errors.push(error(
                        at.provenance,
                        at.expansion,
                        format!("initializer element is not a compile-time constant: {reason}"),
                    ));
                }
                if !literal_initializer_constant(self.types, expr, constexpr) {
                    self.reject(
                        expr,
                        "compound literal initializer is not a constant expression",
                    );
                }
            }
        }
    }

    fn previously_sized(&mut self, node: NodeId, resolved: QualType) -> QualType {
        if !matches!(
            self.types.ctypes.element(resolved),
            Some((_, Extent::Incomplete))
        ) {
            return resolved;
        }
        self.types
            .declarations
            .get(&node)
            .and_then(|id| self.types.entities.ty(id))
            .and_then(|previous| self.types.ctypes.composite(previous, resolved))
            .unwrap_or(resolved)
    }

    fn deduction(
        &mut self,
        declaration: &Declaration,
        declarator: &InitDeclarator,
        deduced: &mut Option<QualType>,
        walked: &mut bool,
    ) -> Option<QualType> {
        let binding = *self.types.declarations.get(&declarator.id)?;
        let expr = self.types.deduced_initializer(
            &declaration.specifiers,
            &declarator.declarator,
            declarator.initializer.as_ref(),
            binding,
        );
        let expr = match expr {
            Ok(expr) => expr,
            Err(error) => {
                self.report(declarator, Err(error));
                return None;
            }
        };
        *walked = true;
        self.expression(expr);
        let value = self.types.typed(expr).ok()?.c;
        let (base, value) = match self.types.inferred_base(&declarator.declarator, value) {
            Ok(inferred) => inferred,
            Err(error) => {
                self.report(declarator, Err(error));
                return None;
            }
        };
        let canonical = self.types.ctypes.canonical(base);
        let placeholder = canonical.local_unqualified().with(
            canonical
                .quals
                .without(declaration.specifiers.qualifiers.into()),
        );
        if deduced.is_some_and(|first| first != placeholder) {
            self.reject(
                declarator,
                "'auto' deduced as different types in one declaration",
            );
        }
        *deduced = Some(placeholder);
        Some(value)
    }

    fn object_rules(
        &mut self,
        declaration: &Declaration,
        declarator: &InitDeclarator,
        global: bool,
        resolved: QualType,
    ) -> Result<Option<crate::sema::hir::ObjectProperties>, ResolveError> {
        let specifiers = &declaration.specifiers;
        let storage = specifiers.storage;
        let attributes = specifiers.attributes_with(&declarator.declarator, &declarator.attributes);
        let thread = specifiers.is_thread_local
            || attributes
                .clone()
                .any(|attribute| matches!(attribute.value, Attribute::ThreadLocal));
        let initializer = declarator.initializer.as_ref();
        if specifiers.is_constexpr && initializer.is_none() {
            self.reject(declarator, "constexpr object requires an initializer");
        }
        if self.types.ctypes.is_void(resolved) && storage != StorageClass::Extern {
            self.reject(declarator, "object cannot have type void");
            return Ok(None);
        }
        if self.types.ctypes.is_function(resolved) {
            if initializer.is_some() {
                self.reject(declarator, "function initializer");
            }
            if thread {
                self.reject(declarator, "thread-local function");
            }
            if !global && storage == StorageClass::Static {
                self.reject(declarator, "block scope static function");
            }
            if self.types.features().ms_extensions
                && let Some(name) = declarator.declarator.name()
                && self.msvc_seen_functions.insert(name.to_owned())
                && !global
                && self
                    .types
                    .declarations
                    .get(&declarator.id)
                    .is_some_and(|id| self.types.entities.ty(id).is_none())
            {
                self.types.warn(
                    Warning::BlockScopeFunction,
                    "nonstandard extension used: function given file scope",
                    declarator,
                );
            }
            let attributes = specifiers
                .attributes_with(&declarator.declarator, &declarator.attributes)
                .collect::<Vec<_>>();
            self.function_rules(
                declarator,
                declarator.id,
                specifiers,
                &attributes,
                declarator.asm_label.as_ref(),
            );
            self.alloc_size(resolved, &attributes);
            self.weakref(declarator, attributes.iter().copied(), false, false);
            let mut checked = Ok(());
            for parameter in declarator
                .declarator
                .function_parameters()
                .map_or(&[][..], ParameterList::parameters)
            {
                checked = checked.and(self.parameter_rules(parameter));
            }
            return checked.map(|()| None);
        }
        let linked = global || storage == StorageClass::Extern;
        let automatic = !linked && storage != StorageClass::Static;
        if automatic && thread {
            self.reject(declarator, "thread-local automatic variable");
        }
        let subject = Subject::Object { automatic };
        self.types.check_function_type_attributes(
            attributes.clone(),
            resolved,
            crate::sema::types::DeclaredAs::Other,
        );
        let checked = self.types.check_attributes(attributes.clone(), subject);
        self.report(declarator, checked.clone());
        if automatic {
            for attribute in attributes.clone() {
                if let Attribute::Cleanup(function) = &attribute.value {
                    self.cleanup(function, resolved);
                }
            }
        }
        if !global && linked && initializer.is_some() {
            self.reject(declarator, "block scope extern initializer");
        }
        self.weakref(declarator, attributes.clone(), initializer.is_some(), true);
        let attributes = || {
            attributes
                .clone()
                .filter(|attribute| applies(attribute, subject))
        };
        let symbol = symbol_attributes(
            attributes(),
            declarator.asm_label.as_ref(),
            self.types.flavor().is_clang(),
        );
        let variable_array = matches!(
            self.types.ctypes.element(resolved),
            Some((_, Extent::Variable(_)))
        );
        if variable_array
            && initializer.is_some_and(
                |initializer| !matches!(initializer, Initializer::List(items) if items.is_empty()),
            )
        {
            self.reject(declarator, "variable length array initializer");
        }
        if variable_array && !automatic {
            self.reject(
                declarator,
                "variable length array with static storage duration",
            );
        }
        let linkage = if !linked {
            Ok(None)
        } else if storage == StorageClass::Register {
            Ok(Some(Linkage::External))
        } else if specifiers.is_constexpr {
            Ok(Some(Linkage::Internal))
        } else {
            declared_linkage(storage).map(Some)
        };
        self.report(
            declarator,
            symbol.as_ref().map(|_| ()).map_err(Clone::clone),
        );
        self.report(declarator, linkage.clone().map(drop));
        let mut symbol = symbol?;
        let linkage = linkage?;
        if let Some(linkage) = linkage {
            if symbol.weakref.is_some() && !matches!(linkage, Linkage::Internal) {
                self.reject(declarator, "weakref without internal linkage");
            }
            if symbol.selectany && !matches!(linkage, Linkage::External) {
                self.reject(declarator, "selectany without external linkage");
            }
            if initializer.is_some()
                && let Some(&id) = self.types.declarations.get(&declarator.id)
                && !self.initialized.insert(id)
            {
                self.reject(declarator, "multiple global initializers");
            }
        }
        checked?;
        if let Some(name) = declarator.declarator.name() {
            self.types.pragmas.apply(name, &mut symbol);
        }
        let definition = !linked
            || (storage != StorageClass::Extern
                && symbol.dll_storage != Some(crate::ir::DllStorage::Import)
                || initializer.is_some()
                || symbol.alias.is_some())
                && symbol.weakref.is_none();
        let duration = if automatic {
            StorageDuration::Automatic
        } else if thread {
            StorageDuration::Thread
        } else {
            StorageDuration::Static
        };
        let request = ObjectRequest {
            alignment: crate::sema::types::requested_alignment(self.types, attributes())?,
            common: attributes()
                .filter_map(|attribute| match attribute.value {
                    Attribute::Common => Some(true),
                    Attribute::NoCommon => Some(false),
                    _ => None,
                })
                .max(),
        };
        let cleanup = attributes()
            .find_map(|attribute| match &attribute.value {
                Attribute::Cleanup(function) => Some(
                    self.types
                        .references
                        .get(&function.id)
                        .copied()
                        .ok_or_else(|| {
                            ResolveError::MissingExpressionBinding(function.value.to_string())
                        }),
                ),
                _ => None,
            })
            .transpose()?;
        let register = declarator
            .asm_label
            .as_ref()
            .and_then(|label| match &label.value {
                AsmLabel::Register(register) => Some(crate::sema::asm::register(register)),
                _ => None,
            });
        let auto_init = (automatic
            && initializer.is_none()
            && !attributes().any(|a| matches!(a.value, Attribute::Uninitialized)))
        .then(|| self.types.auto_init(resolved))
        .flatten();
        Ok(Some(crate::sema::hir::ObjectProperties {
            is_register: storage == StorageClass::Register,
            is_extern: storage == StorageClass::Extern,
            constexpr: specifiers.is_constexpr,
            byref: specifiers.is_block && automatic,
            storage: duration,
            linkage,
            definition,
            symbol,
            request,
            metadata: self
                .types
                .render_c_attributes(attributes().map(|a| &a.value))?,
            bare_weakref: attributes().any(crate::sema::module::is_bare_weakref),
            register,
            cleanup,
            auto_init,
        }))
    }

    fn cleanup(&mut self, function: &Expr, object: QualType) {
        if !self.types.function_references.contains(&function.id) {
            return self.reject(function, "'cleanup' argument is not a function");
        }
        let Ok(ty) = self.types.expression_type(function) else {
            return;
        };
        let clang = self.types.flavor().is_clang();
        let parameter = match self.types.ctypes.function_parts(ty) {
            Some((_, &[parameter], _, true)) => parameter,
            Some((_, _, _, false)) if !clang => return,
            _ => return self.reject(function, "'cleanup' function must take 1 parameter"),
        };
        let parameter = self.types.ctypes.unqualified(parameter);
        let address = self.types.ctypes.pointer(object);
        let conversion = self.types.ctypes.classify_conversion(
            address,
            parameter,
            ConversionContext::Arg,
            false,
        );
        match conversion {
            Err(reason) => self.errors.push(error(
                function.provenance,
                function.expansion,
                reason.to_string(),
            )),
            Ok(conversion) => match conversion.warning {
                Some((
                    crate::ir::ctype::ConversionWarning::IncompatiblePointerTypesDiscardsQualifiers,
                    _,
                )) if clang => {}
                Some(_) if clang => self.reject(
                    function,
                    "'cleanup' function parameter type is incompatible with the variable's address",
                ),
                Some((warning, message)) => self.types.warn(warning, message, function),
                None => {}
            },
        }
    }

    fn deallocator(&mut self, function: &Expr, argument: Option<&Expr>) {
        let ty = if self.types.function_references.contains(&function.id) {
            self.types.expression_type(function)
        } else if let Some((_, signature)) = builtin_deallocator(self.types, function) {
            Ok(signature)
        } else {
            return self.reject(function, "'malloc' argument is not a function");
        };
        let result = ty.and_then(|ty| deallocator_argument(self.types, ty, argument));
        if self.types.flavor().is_clang() {
            self.report(function, result.map(drop));
        }
    }

    fn alloc_size(&mut self, ty: QualType, attributes: &[&Span<Attribute>]) {
        for attribute in attributes {
            if let Attribute::AllocSize(arguments) = &attribute.value {
                self.alloc_size_arguments(ty, arguments);
            }
        }
    }

    fn alloc_size_arguments(&mut self, ty: QualType, arguments: &[Expr]) {
        let clang = self.types.flavor().is_clang();
        let count = match self.types.ctypes.function_parts(ty) {
            Some((_, parameters, _, true)) => parameters.len(),
            Some(_) if !clang => 0,
            _ => return,
        };
        for (position, argument) in arguments.iter().enumerate() {
            let Ok(value) = self.types.constant_integer(argument) else {
                return;
            };
            if value >= BigInt::from(1) && value <= BigInt::from(count) {
                continue;
            }
            let position = position + 1;
            let message = if clang {
                format!("'alloc_size' attribute parameter {position} is out of bounds")
            } else {
                let argument = if arguments.len() > 1 {
                    format!(" {position}")
                } else {
                    String::new()
                };
                let problem = if value.sign() == Sign::NoSign {
                    "does not refer to a function parameter".to_owned()
                } else {
                    format!("exceeds the number of function parameters {count}")
                };
                format!("'alloc_size' attribute argument{argument} value '{value}' {problem}")
            };
            if clang {
                self.errors
                    .push(error(argument.provenance, argument.expansion, message));
            } else {
                self.types
                    .warn(Warning::IgnoredAttributes, &message, argument);
            }
            return;
        }
    }

    fn weakref<'a, T>(
        &mut self,
        at: &Span<T>,
        attributes: impl Iterator<Item = &'a Span<Attribute>> + Clone,
        defined: bool,
        object: bool,
    ) {
        if !attributes
            .clone()
            .any(|attribute| matches!(attribute.value, Attribute::WeakRef(_)))
        {
            return;
        }
        let target = attributes.clone().any(|attribute| {
            matches!(
                attribute.value,
                Attribute::WeakRef(Some(_)) | Attribute::Alias(_)
            )
        });
        let clang = self.types.flavor().is_clang();
        if clang && !target {
            self.reject(at, "weakref declaration must also have an alias attribute");
        } else if defined && (clang || (target && object)) {
            self.reject(at, "weakref declaration cannot be a definition");
        }
    }

    fn function_rules<T>(
        &mut self,
        at: &Span<T>,
        node: NodeId,
        specifiers: &DeclarationSpecifiers,
        attributes: &[&Span<Attribute>],
        asm_label: Option<&Span<AsmLabel>>,
    ) {
        let result = self
            .types
            .attribute_error(attributes.iter().copied(), Subject::Function);
        self.report(at, result);
        self.report(
            at,
            function_symbol(
                attributes.iter().copied(),
                asm_label,
                self.types.flavor().is_clang(),
            )
            .map(drop),
        );
        for attribute in attributes {
            if let Attribute::Malloc {
                deallocator: Some(function),
                argument,
            } = &attribute.value
            {
                self.deallocator(function, argument.as_ref());
            }
        }
        let nested_forward = specifiers.storage == StorageClass::Auto
            && self.types.flavor().is_gcc()
            && self.in_function;
        if !nested_forward {
            self.report(at, declared_linkage(specifiers.storage).map(drop));
        }
        let Some(&id) = self.types.declarations.get(&node) else {
            return;
        };
        for attribute in attributes {
            let always = match attribute.value {
                Attribute::AlwaysInline => true,
                Attribute::NoInline => false,
                _ => continue,
            };
            self.inlining.entry(id).or_insert(always);
        }
    }

    fn function_facts(
        &mut self,
        id: BindingId,
        node: NodeId,
        specifiers: &DeclarationSpecifiers,
        attributes: &[&Span<Attribute>],
    ) -> Result<crate::sema::hir::FunctionFacts, ResolveError> {
        let mut declared = self.declared_attributes.remove(&id).unwrap_or_default();
        let facts = self
            .types
            .function_facts(&mut declared, specifiers, attributes);
        self.declared_attributes.insert(id, declared);
        let gcc_target = self.types.pragmas.gcc_target(node).map(str::to_owned);
        facts.map(|facts| crate::sema::hir::FunctionFacts {
            gcc_target,
            ..facts
        })
    }

    fn parameter_rules(&mut self, parameter: &ParameterDeclaration) -> Result<(), ResolveError> {
        let attributes = parameter
            .specifiers
            .attributes_with(&parameter.declarator, &parameter.attributes);
        let result = self.types.check_attributes(attributes, Subject::Parameter);
        self.report(parameter, result.clone());
        result
    }

    pub(super) fn variable_array(&self, c: QualType) -> bool {
        matches!(self.types.ctypes.element(c), Some((_, Extent::Variable(_))))
    }

    fn prototype_conflict(
        &mut self,
        binding: BindingId,
        ty: QualType,
        at: &Span<()>,
        definition: bool,
    ) {
        let Some((_, params, _, prototyped)) = self.types.ctypes.function_parts(ty) else {
            return;
        };
        let parameterized = !params.is_empty();
        let unprototyped = !definition && !prototyped && !parameterized;
        if parameterized && let Some(previous) = self.unprototyped_declarations.get(&binding) {
            let subsequent = if definition {
                "definition"
            } else {
                "declaration"
            };
            let message = format!(
                "a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent {subsequent}"
            );
            let previous = previous.clone();
            self.types
                .warn(Warning::DeprecatedNonPrototype, &message, &previous);
        }
        if unprototyped {
            self.unprototyped_declarations.insert(binding, at.clone());
        } else {
            self.unprototyped_declarations.remove(&binding);
        }
    }
}
