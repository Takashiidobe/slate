use foldhash::{HashMap, HashSet};

use slate_ir as ir;
use slate_parser::ast::{MacroCover, MacroExpansionId, MacroInvocations, NodeId, Span};

use super::*;
use crate::backend::codegen;
use crate::backend::engine::macro_templates;
use crate::backend::rust_ast::MacroOutcome;
use crate::frontend::macro_keep;

pub(super) fn unreached_expansions(
    macros: &MacroInvocations,
    rejections: &HashMap<MacroExpansionId, &'static str>,
    seen: &HashSet<MacroExpansionId>,
) -> Vec<MacroOutcome> {
    macros
        .expansions
        .iter()
        .enumerate()
        .map(|(id, expansion)| (MacroExpansionId(id as u32), expansion))
        .filter(|(id, _)| !seen.contains(id))
        .map(|(id, expansion)| MacroOutcome {
            name: macros.definition(id).name.to_string(),
            inline: Some(if let Some(reason) = rejections.get(&id) {
                reason
            } else if expansion.empty {
                "empty_expansion"
            } else if expansion.spelled.is_some() && expansion.parent.is_some() {
                "inside_argument"
            } else if let Some(reason) = macro_keep::definition_unfit(macros.definition(id)) {
                reason
            } else if expansion
                .argument_uses
                .iter()
                .any(|argument| matches!(argument.cover, MacroCover::Split))
            {
                "split_argument"
            } else if expansion.argument_uses.iter().any(|argument| {
                matches!(
                    argument.cover,
                    MacroCover::Statements(_) | MacroCover::Decl(_)
                )
            }) {
                "statement_argument"
            } else {
                "no_statement_region"
            }),
        })
        .collect()
}

struct WrittenPlaces(Vec<ir::Place>);

impl ir::ReadVisitor for WrittenPlaces {
    fn statement(&mut self, statement: &ir::Statement) {
        if let ir::Statement::Write { place, .. } = statement {
            self.0.push(place.clone());
        }
    }

    fn value(&mut self, value: &ir::Value) {
        if let ir::ValueKind::Update { place, .. } = &value.node.value {
            self.0.push(place.clone());
        }
    }
}

pub(super) struct MacroSite {
    expansion: MacroExpansionId,
    parameters: Vec<String>,
    arguments: Vec<Option<Expr>>,
    place_arguments: Vec<Option<Expr>>,
    call_arguments: Vec<Vec<Expr>>,
    returns: bool,
}

impl FunctionLowerer<'_, '_> {
    pub(super) fn mark_macro_sites_returning(&mut self) {
        for site in &mut self.macro_sites {
            site.returns = true;
        }
    }

    pub(super) fn lower_macro_site(
        &mut self,
        expansion: MacroExpansionId,
        body: &[Span<ir::Statement>],
    ) -> Result<Stmt> {
        if self.writes_unaligned_argument(expansion, body) {
            return self.lower_inlined_site(expansion, body, "unaligned_place_write");
        }
        self.open_macro_site(expansion);
        let lowered = self.lower_statement_list(body);
        let site = self.close_macro_site();
        let (comments, template): (Vec<Stmt>, Vec<Stmt>) = lowered?
            .into_iter()
            .partition(|stmt| matches!(stmt, Stmt::Comment(_)));
        let call = self.finish_macro_site(
            expansion,
            site,
            template,
            false,
            None,
            |this, template, params, args| {
                this.check_macro_template(body, None, template, params, args)
            },
        )?;
        let call = Stmt::Expr(call);
        if comments.is_empty() {
            return Ok(call);
        }
        let mut body = comments;
        body.push(call);
        Ok(Stmt::Scope { body })
    }

    fn writes_unaligned_argument(
        &mut self,
        expansion: MacroExpansionId,
        body: &[Span<ir::Statement>],
    ) -> bool {
        let mut written = WrittenPlaces(Vec::new());
        ir::walk_statements_ref(body, &mut written);
        written.0.iter().any(|place| {
            self.tables.macro_values.get(&place.id).is_some_and(|wraps| {
                wraps.iter().any(|wrap| {
                    matches!(wrap, ir::MacroWrap::Argument { expansion: argument_of, .. } if *argument_of == expansion)
                })
            }) && self.reduced_alignment_access(place)
        })
    }

    fn lower_inlined_site(
        &mut self,
        expansion: MacroExpansionId,
        body: &[Span<ir::Statement>],
        reason: &'static str,
    ) -> Result<Stmt> {
        self.inlined_expansions.insert(expansion);
        let lowered = self.lower_statement_list(body);
        self.inlined_expansions.remove(&expansion);
        self.dependencies.macro_expansions_seen.insert(expansion);
        self.dependencies.macro_outcomes.push(MacroOutcome {
            name: self.tables.macros.definition(expansion).name.to_string(),
            inline: Some(reason),
        });
        Ok(Stmt::Scope { body: lowered? })
    }

    pub(super) fn is_macro_argument(&self, id: NodeId) -> bool {
        self.tables.macro_values.get(&id).is_some_and(|wraps| {
            wraps
                .iter()
                .any(|wrap| matches!(wrap, ir::MacroWrap::Argument { .. }))
        })
    }

    pub(super) fn pending_macro_wraps(&self, id: NodeId) -> &[ir::MacroWrap] {
        if self.macro_template_check {
            return &[];
        }
        self.remaining_macro_wraps(id)
    }

    fn remaining_macro_wraps(&self, id: NodeId) -> &[ir::MacroWrap] {
        let Some(wraps) = self.tables.macro_values.get(&id) else {
            return &[];
        };
        let remaining = self.remaining_wraps.get(&id).copied();
        let mut wraps = &wraps[..remaining.unwrap_or(wraps.len())];
        while let Some((last, outer)) = wraps.split_last()
            && self.inlined_expansions.contains(&last.expansion())
        {
            wraps = outer;
        }
        wraps
    }

    pub(super) fn inside_macro_wrap(&self, id: NodeId) -> bool {
        !self.remaining_macro_wraps(id).is_empty()
    }

    pub(super) fn is_macro_place(&self, place: &ir::Place) -> bool {
        self.tables
            .macro_values
            .get(&place.id)
            .is_some_and(|wraps| {
                wraps
                    .iter()
                    .any(|wrap| !self.inlined_expansions.contains(&wrap.expansion()))
            })
            || self
                .tables
                .macro_place_reads
                .get(&place.id)
                .is_some_and(|expansions| {
                    expansions
                        .iter()
                        .any(|expansion| !self.inlined_expansions.contains(expansion))
                })
    }

    pub(super) fn with_inlined_macros<T>(
        &mut self,
        id: NodeId,
        lower: impl FnOnce(&mut Self) -> T,
    ) -> T {
        let mut expansions: Vec<MacroExpansionId> = Vec::new();
        for wrap in self.remaining_macro_wraps(id).iter().rev() {
            let expansion = wrap.expansion();
            if self.inlined_expansions.contains(&expansion) || expansions.contains(&expansion) {
                continue;
            }
            match wrap {
                ir::MacroWrap::Value(_) => expansions.push(expansion),
                ir::MacroWrap::Argument { .. } => break,
            }
        }
        self.inlined_expansions.extend(&expansions);
        let lowered = lower(self);
        for expansion in &expansions {
            self.inlined_expansions.remove(expansion);
        }
        lowered
    }

    pub(super) fn with_inlined_subtree<T>(
        &mut self,
        value: &ir::Value,
        lower: impl FnOnce(&mut Self) -> T,
    ) -> T {
        struct Nodes(Vec<NodeId>);
        impl ir::ReadVisitor for Nodes {
            fn value(&mut self, value: &ir::Value) {
                self.0.push(value.node.id);
            }
            fn place(&mut self, place: &ir::Place) {
                self.0.push(place.id);
            }
        }
        let mut nodes = Nodes(Vec::new());
        ir::walk_value_ref(value, &mut nodes);
        let mut expansions: Vec<MacroExpansionId> = Vec::new();
        for id in nodes.0 {
            for wrap in self.remaining_macro_wraps(id) {
                if let ir::MacroWrap::Value(expansion) = *wrap
                    && !self.inlined_expansions.contains(&expansion)
                    && !expansions.contains(&expansion)
                {
                    expansions.push(expansion);
                }
            }
        }
        self.inlined_expansions.extend(&expansions);
        let lowered = lower(self);
        for expansion in &expansions {
            self.inlined_expansions.remove(expansion);
        }
        lowered
    }

    pub(super) fn outer_macro_argument(
        &self,
        value: &ir::Value,
    ) -> Option<(MacroExpansionId, usize)> {
        match self.pending_macro_wraps(value.node.id).last()? {
            ir::MacroWrap::Argument {
                expansion,
                argument,
            } => Some((*expansion, *argument)),
            ir::MacroWrap::Value(_) => None,
        }
    }

    fn with_peeled_wrap<T>(&mut self, id: NodeId, lower: impl FnOnce(&mut Self) -> T) -> T {
        let remaining = self.remaining_macro_wraps(id).len().saturating_sub(1);
        let outer = self.remaining_wraps.insert(id, remaining);
        let lowered = lower(self);
        match outer {
            Some(outer) => self.remaining_wraps.insert(id, outer),
            None => self.remaining_wraps.remove(&id),
        };
        lowered
    }

    pub(super) fn lower_macro_wrap(&mut self, value: &ir::Value) -> Option<Result<Expr>> {
        let wrap = *self.pending_macro_wraps(value.node.id).last()?;
        Some(self.with_peeled_wrap(value.node.id, |this| match wrap {
            ir::MacroWrap::Value(expansion) => this.lower_macro_value_site(expansion, value),
            ir::MacroWrap::Argument {
                expansion,
                argument,
            } => this.lower_macro_hole(expansion, argument, value),
        }))
    }

    pub(super) fn lower_macro_place_wrap(&mut self, place: &ir::Place) -> Option<Result<Expr>> {
        let ir::MacroWrap::Argument {
            expansion,
            argument,
        } = *self.pending_macro_wraps(place.id).last()?
        else {
            return None;
        };
        Some(self.with_peeled_wrap(place.id, |this| {
            this.lower_macro_place_hole(expansion, argument, place)
        }))
    }

    fn lower_macro_value_site(
        &mut self,
        expansion: MacroExpansionId,
        value: &ir::Value,
    ) -> Result<Expr> {
        if let Some(constant) = self.support_constant(expansion, value) {
            self.dependencies.macro_expansions_seen.insert(expansion);
            return constant;
        }
        let constant = match self.tables.macros.definition(expansion).parameters {
            None => Some(self.lower_value_type(value)?),
            Some(_) => None,
        };
        self.open_macro_site(expansion);
        let lowered = self.lower_value(value);
        let site = self.close_macro_site();
        let template = vec![Stmt::Return(Some(lowered?))];
        self.finish_macro_site(
            expansion,
            site,
            template,
            true,
            constant,
            |this, template, params, args| {
                this.check_macro_template(&[], Some(value), template, params, args)
            },
        )
    }

    fn open_macro_site(&mut self, expansion: MacroExpansionId) {
        let parameters = self.macro_site_parameters(expansion);
        let count = parameters.len();
        self.macro_sites.push(MacroSite {
            expansion,
            parameters,
            arguments: vec![None; count],
            place_arguments: vec![None; count],
            call_arguments: vec![Vec::new(); count],
            returns: false,
        });
    }

    fn macro_site_parameters(&self, expansion: MacroExpansionId) -> Vec<String> {
        let definition = self.tables.macros.definition(expansion);
        let mut parameters = definition.parameters.clone().unwrap_or_default();
        if definition.variadic {
            parameters.push("__VA_ARGS__".to_owned());
        }
        for binding in self
            .tables
            .macro_hidden_arguments
            .get(&expansion)
            .into_iter()
            .flatten()
        {
            let spelled = self.binding_name(*binding);
            let base = match spelled.strip_prefix("r#") {
                Some(raw) => raw,
                None if spelled.starts_with("__v") => "__v",
                None => &spelled,
            };
            let mut name = path_keyword_free(base);
            let mut suffix = 1;
            while parameters.contains(&name) {
                suffix += 1;
                name = format!("{base}__{suffix}");
            }
            parameters.push(name);
        }
        parameters
    }

    fn close_macro_site(&mut self) -> MacroSite {
        self.macro_sites.pop().expect("opened by the caller")
    }

    fn finish_macro_site(
        &mut self,
        expansion: MacroExpansionId,
        site: MacroSite,
        mut template: Vec<Stmt>,
        value: bool,
        constant: Option<rust::Type>,
        check: impl FnOnce(&mut Self, &[Stmt], &[rust::MacroParam], &[Expr]) -> Result<()>,
    ) -> Result<Expr> {
        let definition = self.tables.macros.definition(expansion);
        let returns = site.returns;
        macro_templates::normalize_locals(&mut template);
        crate::backend::engine::untype_implicit_in_stmts(&mut template);
        let mut params = Vec::new();
        let mut args = Vec::new();
        let mut repeated: Option<(String, Vec<Expr>)> = None;
        for (index, ((name, argument), place)) in site
            .parameters
            .iter()
            .zip(site.arguments)
            .zip(site.place_arguments)
            .enumerate()
        {
            let elements = &site.call_arguments[index];
            let mut fixed = elements.len();
            if repeated.is_none()
                && argument.is_none()
                && place.is_none()
                && let Some(start) =
                    macro_templates::make_repeat_parameter(&mut template, name, elements.len())
            {
                fixed = start;
                repeated = Some((name.clone(), elements[start..].to_vec()));
            }
            for (element, value) in elements[..fixed].iter().enumerate() {
                let element = macro_templates::call_argument_parameter(name, element);
                if macro_templates::mentions_hole(&mut template, &element) {
                    params.push(rust::MacroParam {
                        name: element,
                        shape: rust::MacroParamShape::Expr,
                    });
                    args.push(value.clone());
                }
            }
            if let Some((ty, c)) = self
                .tables
                .c_types
                .macro_type_arguments
                .get(&(expansion, index))
                && let Ok(concrete) = self.lower_c_type(ty, Some(*c))
                && macro_templates::make_type_parameter(&mut template, name, &concrete)
            {
                params.push(rust::MacroParam {
                    name: name.clone(),
                    shape: rust::MacroParamShape::Type,
                });
                args.push(Expr::MacroType(concrete));
                continue;
            }
            let name_argument = self
                .tables
                .macros
                .expansion(expansion)
                .argument_uses
                .iter()
                .find_map(|using| match &using.cover {
                    MacroCover::Name(spelled) if using.argument == index => Some(spelled),
                    _ => None,
                });
            if let Some(spelled) = name_argument
                && place.is_none()
                && argument.as_ref().is_none_or(|value| {
                    codegen::expr_to_string(value) == path_keyword_free(spelled)
                })
                && macro_templates::make_field_parameter(
                    &mut template,
                    name,
                    &path_keyword_free(spelled),
                )
            {
                params.push(rust::MacroParam {
                    name: name.clone(),
                    shape: rust::MacroParamShape::Ident,
                });
                args.push(Expr::MacroName(path_keyword_free(spelled)));
                continue;
            }
            let value = match (argument, place) {
                (_, Some(place)) => {
                    macro_templates::make_place_parameter(&mut template, name);
                    Expr::AddrOf {
                        mutable: macro_templates::parameter_is_written(&template, name),
                        expr: Box::new(place),
                    }
                }
                (Some(argument), None) => argument,
                (None, None) => continue,
            };
            params.push(rust::MacroParam {
                name: name.clone(),
                shape: rust::MacroParamShape::Expr,
            });
            args.push(value);
        }
        if let Some((name, values)) = repeated {
            params.push(rust::MacroParam {
                name,
                shape: rust::MacroParamShape::Repeat,
            });
            args.extend(values);
        }
        if std::env::var_os("SLATE_CHECK_MACRO_TEMPLATES").is_some() {
            check(self, &template, &params, &args)?;
        }
        let ends_in_return = !value && matches!(template.last(), Some(Stmt::Return(Some(_))));
        let mut printed = format!("{params:?}{}", if ends_in_return { "return" } else { "" });
        printed.extend(template.iter().map(codegen::stmt_to_string));
        let name = rust::macro_template_name(&definition.name, &printed);
        let definition_name = definition.name.to_string();
        if !self.dependencies.macro_templates.contains_key(&name) {
            let comments = self.claim_definition_comments(&definition.comments.clone());
            self.dependencies.macro_templates.insert(
                name.clone(),
                Item::MacroRules {
                    comments,
                    name: name.clone(),
                    params,
                    body: template,
                    value,
                    returns,
                    constant,
                },
            );
        }
        self.dependencies.macro_expansions_seen.insert(expansion);
        self.dependencies.macro_outcomes.push(MacroOutcome {
            name: definition_name,
            inline: None,
        });
        Ok(Expr::Macro { name, args })
    }

    fn is_call_list_argument(&self, expansion: MacroExpansionId, argument: usize) -> bool {
        self.tables
            .macros
            .expansion(expansion)
            .argument_uses
            .iter()
            .any(|using| using.argument == argument && using.cover.is_call_list())
    }

    fn is_single_use_argument(&self, expansion: MacroExpansionId, argument: usize) -> bool {
        self.tables
            .macros
            .expansion(expansion)
            .argument_uses
            .iter()
            .filter(|using| using.argument == argument)
            .count()
            == 1
    }

    pub(super) fn lower_written_cast(&mut self, value: &ir::Value) -> Option<Result<Expr>> {
        if self.written_cast_operand == Some(value.node.id) {
            return None;
        }
        let operand = written_cast_operand(
            value,
            self.tables.macro_written_casts.get(&value.node.id)?.operand,
        )?;
        let outer = self.written_cast_operand.replace(operand.node.id);
        let lowered = self.lower_value(operand);
        self.written_cast_operand = outer;
        Some(lowered.and_then(|expr| Ok(Expr::cast(expr, self.lower_value_type(value)?))))
    }

    pub(super) fn lower_promoted_hole(&mut self, value: &ir::Value) -> Option<Result<Expr>> {
        if let ir::ValueKind::Unary {
            op: ir::UnaryArithOp::Not,
            operand,
            ..
        } = &value.node.value
            && self.implicit_truthiness_hole(operand).is_some()
        {
            self.negated_macro_conditions.insert(operand.node.id);
            return None;
        }
        if self.negated_macro_conditions.contains(&value.node.id) {
            return None;
        }
        let (hole, expansion, argument) = match self.vararg_promoted_hole(value) {
            Some(found) if self.is_call_list_argument(found.1, found.2) => found,
            Some(_) => return None,
            None => self
                .implicit_truthiness_hole(value)
                .filter(|found| self.is_single_use_argument(found.1, found.2))?,
        };
        if !self
            .macro_sites
            .iter()
            .any(|site| site.expansion == expansion)
        {
            return None;
        }
        Some(self.with_peeled_wrap(hole, |this| {
            this.lower_macro_hole(expansion, argument, value)
        }))
    }

    fn vararg_promoted_hole(&self, value: &ir::Value) -> Option<(NodeId, MacroExpansionId, usize)> {
        let (ir::ValueKind::Convert {
            operand,
            reason: ir::ConversionReason::Vararg,
            ..
        }
        | ir::ValueKind::Copy {
            operand,
            reason: ir::ConversionReason::Vararg,
        }) = &value.node.value
        else {
            return None;
        };
        match self.outer_macro_argument(operand) {
            Some((expansion, argument)) => Some((operand.node.id, expansion, argument)),
            None => self.vararg_promoted_hole(operand),
        }
    }

    fn implicit_truthiness_hole(
        &self,
        value: &ir::Value,
    ) -> Option<(NodeId, MacroExpansionId, usize)> {
        let ir::ValueKind::Compare {
            op: ir::CompareOp::Ne,
            left,
            right,
            ..
        } = &value.node.value
        else {
            return None;
        };
        let (expansion, argument) = self.outer_macro_argument(left)?;
        let derived_from_argument = value
            .node
            .macro_nesting
            .as_deref()
            .and_then(|nesting| nesting.iter().find(|link| link.expansion == expansion))
            .is_some_and(|link| link.argument == Some(argument));
        (derived_from_argument
            && matches!(
                right.node.value,
                ir::ValueKind::Constant(_) | ir::ValueKind::Null
            ))
        .then_some((left.node.id, expansion, argument))
    }

    pub(super) fn lower_macro_hole(
        &mut self,
        expansion: MacroExpansionId,
        argument: usize,
        value: &ir::Value,
    ) -> Result<Expr> {
        let is_call_argument = self.is_call_list_argument(expansion, argument);
        let mut element = 0;
        let parameter = self.lower_hole_argument(expansion, argument, |this, site| {
            let found = this.lower_value(value)?;
            if is_call_argument {
                element = site.call_arguments[argument].len();
                site.call_arguments[argument].push(found);
            } else {
                site.arguments[argument].get_or_insert(found);
            }
            Ok(())
        })?;
        if is_call_argument {
            return Ok(macro_templates::hole(
                &macro_templates::call_argument_parameter(&parameter, element),
            ));
        }
        Ok(macro_templates::hole(&parameter))
    }

    pub(super) fn lower_macro_place_hole(
        &mut self,
        expansion: MacroExpansionId,
        argument: usize,
        place: &ir::Place,
    ) -> Result<Expr> {
        let parameter = self.lower_hole_argument(expansion, argument, |this, site| {
            let found = this.lower_place(place)?;
            site.place_arguments[argument].get_or_insert(found);
            Ok(())
        })?;
        Ok(macro_templates::place_hole(&parameter))
    }

    fn lower_hole_argument(
        &mut self,
        expansion: MacroExpansionId,
        argument: usize,
        lower: impl FnOnce(&mut Self, &mut MacroSite) -> Result<()>,
    ) -> Result<String> {
        let position = self
            .macro_sites
            .iter()
            .rposition(|site| site.expansion == expansion)
            .ok_or(Invariant::MacroHoleOutsideExpansion)?;
        let parameter = self.macro_sites[position]
            .parameters
            .get(argument)
            .ok_or(Invariant::MacroHoleOutsideExpansion)?
            .clone();
        let inner_sites = self.macro_sites.split_off(position + 1);
        let mut site = self.macro_sites.pop().expect("found above");
        let result = lower(self, &mut site);
        self.macro_sites.push(site);
        self.macro_sites.extend(inner_sites);
        result.map(|()| parameter)
    }

    fn check_macro_template(
        &mut self,
        body: &[Span<ir::Statement>],
        result: Option<&ir::Value>,
        template: &[Stmt],
        params: &[rust::MacroParam],
        args: &[Expr],
    ) -> Result<()> {
        if !self.macro_sites.is_empty() || self.macro_template_check {
            return Ok(());
        }
        let mut inline_body = body.to_vec();
        ir::strip_all_macro_structure(&mut inline_body);
        let mut result = result.cloned();
        if let Some(result) = &mut result {
            ir::strip_all_macro_structure_in_value(result);
        }
        let outer = std::mem::replace(&mut self.macro_template_check, true);
        let lowered = self
            .lower_statement_list(&inline_body)
            .and_then(|mut stmts| {
                if let Some(result) = &result {
                    stmts.push(Stmt::Return(Some(self.lower_value(result)?)));
                }
                Ok(stmts)
            });
        self.macro_template_check = outer;
        let mut separately: Vec<Stmt> = lowered?
            .into_iter()
            .filter(|stmt| !matches!(stmt, Stmt::Comment(_)))
            .collect();
        macro_templates::collapse_address_of_deref(&mut separately);
        macro_templates::collapse_literal_casts(&mut separately);
        macro_templates::erase_binding_names(&mut separately);
        let mut filled = template.to_vec();
        macro_templates::fill_holes(&mut filled, params, args);
        macro_templates::expand_template_calls(&mut filled, &self.dependencies.macro_templates);
        macro_templates::collapse_address_of_deref(&mut filled);
        macro_templates::collapse_literal_casts(&mut filled);
        macro_templates::erase_binding_names(&mut filled);
        super::statements::fold_compound_assignments(&mut filled);
        super::statements::fold_compound_assignments(&mut separately);
        if filled != separately {
            let printed = |stmts: &[Stmt]| {
                stmts
                    .iter()
                    .map(codegen::stmt_to_string)
                    .collect::<Vec<_>>()
                    .join("\n")
            };
            let difference = format!("{}\n---\n{}", printed(&filled), printed(&separately));
            eprintln!("macro template mismatch in {}\n{difference}", self.owner);
            return Err(Invariant::MacroTemplateMismatch(self.owner.clone(), difference).into());
        }
        Ok(())
    }
}

pub(super) fn macro_place_reads(module: &ir::Module) -> HashMap<NodeId, Vec<MacroExpansionId>> {
    struct ArgumentUses<'m> {
        wraps: &'m ir::MacroValues,
        places: HashSet<(MacroExpansionId, usize)>,
        reads: Vec<(NodeId, (MacroExpansionId, usize))>,
    }
    impl ArgumentUses<'_> {
        fn arguments(&self, id: NodeId) -> impl Iterator<Item = (MacroExpansionId, usize)> {
            self.wraps
                .get(&id)
                .into_iter()
                .flatten()
                .filter_map(|wrap| match wrap {
                    ir::MacroWrap::Argument {
                        expansion,
                        argument,
                    } => Some((*expansion, *argument)),
                    ir::MacroWrap::Value(_) => None,
                })
        }
    }
    impl ir::ReadVisitor for ArgumentUses<'_> {
        fn place(&mut self, place: &ir::Place) {
            let arguments: Vec<_> = self.arguments(place.id).collect();
            self.places.extend(arguments);
        }

        fn value(&mut self, value: &ir::Value) {
            if let ir::ValueKind::Read { place, .. } = &value.node.value {
                let reads: Vec<_> = self
                    .arguments(value.node.id)
                    .map(|argument| (place.id, argument))
                    .collect();
                self.reads.extend(reads);
            }
        }
    }
    let mut uses = ArgumentUses {
        wraps: &module.macro_values,
        places: HashSet::new(),
        reads: Vec::new(),
    };
    if !module.macro_values.is_empty() {
        ir::walk_module_ref(module, &mut uses);
    }
    let mut found: HashMap<NodeId, Vec<MacroExpansionId>> = HashMap::new();
    for (place, argument) in uses.reads {
        if uses.places.contains(&argument) {
            found.entry(place).or_default().push(argument.0);
        }
    }
    found
}

fn written_cast_operand(value: &ir::Value, operand: NodeId) -> Option<&ir::Value> {
    if value.node.id == operand {
        return Some(value);
    }
    match &value.node.value {
        ir::ValueKind::Convert { operand: inner, .. } => written_cast_operand(inner, operand),
        #[expect(
            slate::sensitive_wildcard,
            reason = "sema builds a written integer cast only from conversions over its operand"
        )]
        _ => None,
    }
}
