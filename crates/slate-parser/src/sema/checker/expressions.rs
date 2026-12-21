use super::*;

impl Checker<'_, '_> {
    pub(super) fn tag(&mut self, ty: &TypeSpecifier) {
        let TypeSpecifier::Tag(TagSpecifier::Definition(id)) = ty else {
            return;
        };
        let Some(tag) = self.unit.tag(*id) else {
            return;
        };
        if self.in_function
            && let TagBody::Record(items) = &tag.body
        {
            for item in items {
                if let FieldItemKind::StaticAssert(assertion) = &item.value {
                    self.expression(&assertion.condition);
                }
            }
        }
        if self.in_function
            && self.types.flavor().is_gcc()
            && let Some((_, member)) = crate::sema::types::last_field_declarator(tag)
        {
            self.declarator(&member.declarator);
        }
        if let TagBody::Enum {
            enumerators,
            fixed_type,
        } = &tag.body
        {
            let int_ty = self.types.ctypes.int();
            let fixed = fixed_type
                .as_ref()
                .and_then(|ty| self.types.resolve(&ty.specifiers, &ty.declarator).ok());
            let mut previous: Option<BigInt> = Some((-1).into());
            for item in enumerators {
                let EnumItemKind::Enumerator(enumerator) = &item.value else {
                    continue;
                };
                let value = match &enumerator.value {
                    Some(expr) if is_integer_constant(self.types, expr) => {
                        self.types.constant_integer(expr).ok()
                    }
                    Some(_) => None,
                    None => previous.as_ref().map(|value| value + 1),
                };
                previous = value.clone();
                let redeclared = self
                    .types
                    .declarations
                    .get(&item.id)
                    .is_some_and(|binding| self.types.constants.contains_key(binding));
                if let Some(value) = value
                    && !redeclared
                {
                    let c = fixed.unwrap_or(int_ty);
                    let ty = self.types.ir_type(c);
                    let Type::Numeric(NumericType::Integer { width, signed, .. }) = ty else {
                        continue;
                    };
                    let limit = BigInt::from(1u8) << (width - u32::from(signed));
                    let min = if signed { -&limit } else { BigInt::from(0u8) };
                    if value < min || value >= limit {
                        continue;
                    }
                    self.types.declare_constant(
                        item.id,
                        crate::sema::operand::Operand {
                            c,
                            value: Value {
                                ty,
                                node: item
                                    .clone()
                                    .derive(ValueKind::Constant(Number::SignedInteger(value))),
                            },
                        },
                    );
                }
            }
        }
        // Failed dependencies remain unavailable; only a consuming assertion diagnoses them.
        let specifiers = DeclarationSpecifiers {
            ty: ty.clone(),
            qualifiers: Qualifiers::default(),
            storage: StorageClass::None,
            is_thread_local: false,
            is_block: false,
            is_inline: false,
            is_noreturn: false,
            is_constexpr: false,
            attributes: Vec::new(),
            type_macro: None,
        };
        let _ = self.types.resolve(&specifiers, &Declarator::Abstract);
    }

    fn statement_expression(&mut self, expr: &Expr, body: &[Stmt]) {
        let scope = self.context.next_statement_expression;
        self.context.next_statement_expression += 1;
        self.context.statement_expressions.push(scope);
        let region = self.region;
        self.compound_start = true;
        let (leading, labels, result, trailing) = statement_expression_parts(body);
        let last = leading.len();
        let leading = self.statement_list(leading);
        let labels = if let Some(label) = labels {
            self.result_label(label).map(Some)
        } else {
            if result.is_some() {
                let _ = self.statement(&body[last]);
            }
            Ok(None)
        };
        let trailing = self.statement_list(trailing);
        self.region = region;
        self.context.statement_expressions.pop();

        if let Ok(mut id) = self.types.place_id(expr) {
            if let HirKind::LibraryAssert(assert) = &self.types.hir[id].kind {
                id = assert.expansion;
            } else if let HirKind::DiscardedAssert(assert) = &self.types.hir[id].kind {
                id = assert.expansion;
            } else if let HirKind::LibraryCall(call) = &self.types.hir[id].kind {
                id = call.expansion;
            }
            if let HirKind::StatementExpression(statement) = &mut self.types.hir[id].kind {
                statement.body = leading.and_then(|leading| {
                    Ok(StatementBody {
                        leading,
                        labels: labels?,
                        trailing: trailing?,
                    })
                });
            }
        }
    }

    pub(super) fn initializer(&mut self, initializer: &Initializer) {
        match initializer {
            Initializer::Expr(expr) => self.expression(expr),
            Initializer::List(items) => {
                for item in items {
                    self.initializer(&item.value);
                }
            }
        }
    }

    fn complex_division(&mut self, expr: &Expr, left: &Expr, right: &Expr) {
        if self.region.complex_range != ComplexMethod::Promoted {
            return;
        }
        let format = |checker: &mut Self, operand: &Expr| {
            let typed = checker.types.typed(operand).ok()?;
            match checker.types.ir_type(typed.c).numeric_domain() {
                Some((NumericType::Float(format), domain)) => {
                    Some((format, domain != NumericDomain::Real))
                }
                Some((NumericType::Integer { .. }, _)) | None => None,
            }
        };
        let (Some((left, _)), Some((right, true))) = (format(self, left), format(self, right))
        else {
            return;
        };
        let target = self.types.target_info();
        let promotable =
            |format| format == FloatType::F16 || promoted_complex_format(target, format).is_some();
        if promotable(left) && promotable(right) {
            return;
        }
        if let Some(item) = self.item {
            self.unpromoted_division
                .get_or_insert_with(|| (item, expr.derive(())));
            self.unpromoted_divisions += 1;
        }
    }

    fn comparison_warning(&mut self, expr: &Expr, left: &Expr, right: &Expr) {
        let (Ok(lc), Ok(rc)) = (
            self.types.operand_type(left),
            self.types.operand_type(right),
        ) else {
            return;
        };
        if self.types.ctypes.is_nullptr(lc) || self.types.ctypes.is_nullptr(rc) {
            return;
        }
        match (
            self.types.ctypes.is_pointer(lc),
            self.types.ctypes.is_pointer(rc),
        ) {
            (true, true) => {
                if self.types.ctypes.is_void(lc) || self.types.ctypes.is_void(rc) {
                    return;
                }
                if self
                    .types
                    .ctypes
                    .merge_pointer(lc, rc, crate::sema::PointerMerge::EXACT)
                    .is_none()
                {
                    self.types.warn(
                        Warning::CompareDistinctPointerTypes,
                        "comparison of distinct pointer types",
                        expr,
                    );
                }
            }
            (true, false) | (false, true) => {
                let (other, oc) = if self.types.ctypes.is_pointer(lc) {
                    (right, rc)
                } else {
                    (left, lc)
                };
                if !(self.types.ctypes.is_integer(oc) && self.types.integer_constant_zero(other)) {
                    self.types.warn(
                        Warning::PointerIntegerCompare,
                        "comparison between pointer and integer",
                        expr,
                    );
                }
            }
            (false, false) => {}
        }
    }

    fn unevaluated_expression(&mut self, expr: &Expr) {
        self.unevaluated += 1;
        self.expression(expr);
        self.unevaluated -= 1;
    }

    fn skipped_operand(&mut self, expr: &Expr, skipped: bool) {
        if skipped && !self.types.flavor().is_msvc() {
            self.unevaluated_expression(expr);
        } else {
            self.expression(expr);
        }
    }

    fn constant_truth(&mut self, expr: &Expr) -> Option<bool> {
        self.types
            .integer_constant_value(expr)
            .map(|value| value.sign() != num_bigint::Sign::NoSign)
    }

    fn shift_count_warning(&mut self, expr: &Expr, left: bool, value: &Expr, count: &Expr) {
        if self.unevaluated > 0 {
            return;
        }
        let Some(count) = self.types.integer_constant_value(count) else {
            return;
        };
        let Ok(c) = self.types.operand_type(value) else {
            return;
        };
        if !self.types.ctypes.is_integer(c) {
            return;
        }
        let promoted = self.types.promoted(c);
        let Type::Numeric(NumericType::Integer { width, .. }) = self.types.ir_type(promoted) else {
            return;
        };
        let negative = count.sign() == num_bigint::Sign::Minus;
        if !negative && count < num_bigint::BigInt::from(width) {
            return;
        }
        let direction = if left { "left" } else { "right" };
        let (warning, message) = match (self.types.flavor(), negative) {
            (CompilerFlavor::Msvc, _) => (
                if negative {
                    Warning::ShiftCountNegative
                } else {
                    Warning::ShiftCountOverflow
                },
                format!(
                    "'{}': shift count negative or too big, undefined behavior",
                    if left { "<<" } else { ">>" }
                ),
            ),
            (CompilerFlavor::Gcc, true) => (
                Warning::ShiftCountNegative,
                format!("{direction} shift count is negative"),
            ),
            (CompilerFlavor::Gcc, false) => (
                Warning::ShiftCountOverflow,
                format!("{direction} shift count >= width of type"),
            ),
            (_, true) => (
                Warning::ShiftCountNegative,
                "shift count is negative".into(),
            ),
            (_, false) => (
                Warning::ShiftCountOverflow,
                "shift count >= width of type".into(),
            ),
        };
        self.types.warn(warning, &message, expr);
    }

    fn discarded_assert(&mut self, node: NodeId) {
        let names = self.names;
        let Some(condition) = names
            .discarded_asserts
            .get(&node)
            .and_then(|assert| assert.condition.as_ref())
        else {
            return;
        };
        let errors = self.errors.len();
        let diagnostics = self.types.diagnostics.len();
        let division = self.unpromoted_division.clone();
        let divisions = self.unpromoted_divisions;
        let _ = self.checked_condition(condition);
        let rejected = self.errors.len() != errors
            || self.types.diagnostics[diagnostics..]
                .iter()
                .any(|diagnostic| diagnostic.severity == Severity::Error);
        self.errors.truncate(errors);
        self.types.diagnostics.truncate(diagnostics);
        self.unpromoted_division = division;
        self.unpromoted_divisions = divisions;
        if !rejected {
            self.types.checked_discarded_asserts.insert(node);
        }
    }

    pub(super) fn expression(&mut self, expr: &Expr) {
        let _ = self.checked_expression(expr);
    }

    pub(super) fn checked_expression(&mut self, expr: &Expr) -> Result<(), ResolveError> {
        self.discarded_assert(expr.id);
        self.subexpressions(expr);
        self.types.rejected_at = None;
        let typed = self.types.typed(expr);
        if let Err(rejection) = &typed
            && rejection.is_rejection()
            && let Some(at) = self.types.rejected_at.take()
            && self.rejected.insert(at.id)
        {
            self.errors
                .push(error(at.provenance, at.expansion, rejection.to_string()));
        }
        if constexpr_literal_root(expr)
            && let Ok(c) = self.types.expression_type(expr)
            && self.types.ctypes.element(c).is_none()
            && let Ok(value) = self.types.constant_value(expr)
        {
            self.types.constexpr_values.insert(expr.id, value);
        }
        if matches!(expr.value, ExprKind::Call { .. }) {
            self.call_without_prototype(expr);
        }
        typed.map(|_| ())
    }

    fn call_without_prototype(&mut self, expr: &Expr) {
        let Some(mut id) = self.types.recorded_expr(expr.id) else {
            return;
        };
        if let HirKind::LibraryAssert(assert) = &self.types.hir[id].kind {
            id = assert.expansion;
        } else if let HirKind::DiscardedAssert(assert) = &self.types.hir[id].kind {
            id = assert.expansion;
        } else if let HirKind::LibraryCall(call) = &self.types.hir[id].kind {
            id = call.expansion;
        }
        let HirKind::Call {
            callee,
            ref arguments,
            signature,
        } = self.types.hir[id].kind
        else {
            return;
        };
        if arguments.is_empty() {
            return;
        }
        let name = match callee {
            crate::sema::hir::Callee::Direct(binding) => {
                if self.names.implicit_functions.contains(&binding) {
                    return;
                }
                self.names
                    .bindings
                    .get(binding.0 as usize)
                    .map(|binding| binding.value.name.clone())
            }
            crate::sema::hir::Callee::Indirect(_) => None,
        };
        let Some((_, params, _, false)) = self.types.ctypes.function_parts(signature) else {
            return;
        };
        if !params.is_empty() {
            return;
        }
        let target = match name {
            Some(name) => format!("'{name}'"),
            None => "a function".to_owned(),
        };
        let message = format!(
            "passing arguments to {target} without a prototype is deprecated in all versions of C and is not supported in C23"
        );
        self.types
            .warn(Warning::DeprecatedNonPrototype, &message, expr);
    }

    pub(super) fn built_expression(
        &mut self,
        expr: &Expr,
        checked: Result<(), ResolveError>,
        steps: Vec<Step>,
    ) -> Result<ExprId, ResolveError> {
        checked
            .and_then(|()| self.types.operand_id(expr, steps))
            .map_err(|error| error.at(expr.expansion))
    }

    pub(super) fn recorded_conversion(
        &self,
        expr: &Expr,
        to: QualType,
        reason: ConversionReason,
    ) -> Vec<Step> {
        self.types
            .conversions
            .get(&expr.id)
            .map(|conversion| Step {
                kind: StepKind::Cast(conversion.kind),
                to,
                reason,
            })
            .into_iter()
            .collect()
    }

    fn subexpressions(&mut self, expr: &Expr) {
        match &expr.value {
            ExprKind::StatementExpression(body) => self.statement_expression(expr, body),
            ExprKind::Block(block) => self.block_literal(expr, block),
            ExprKind::Cast { ty, value }
            | ExprKind::BitCast { ty, value }
            | ExprKind::ConvertVector { ty, value } => {
                self.type_name(ty);
                self.expression(value);
            }
            ExprKind::VaArg { list, ty } => {
                self.expression(list);
                self.type_name(ty);
            }
            ExprKind::SizeOfType { ty }
            | ExprKind::AlignOf { ty, .. }
            | ExprKind::CountOfType { ty }
            | ExprKind::MaxOf { ty }
            | ExprKind::MinOf { ty } => self.type_name(ty),
            ExprKind::OffsetOf { ty, member } => {
                self.type_name(ty);
                self.expression(member);
            }
            ExprKind::TypesCompatible { left_ty, right_ty } => {
                self.type_name(left_ty);
                self.type_name(right_ty);
            }
            ExprKind::Unary {
                op: UnaryOp::PreIncrement | UnaryOp::PreDecrement,
                operand,
            }
            | ExprKind::Postfix { operand, .. } => {
                self.captured_write(operand);
                self.expression(operand);
                self.warn_cast_lvalue(operand);
            }
            ExprKind::SizeOfExpr(expr)
            | ExprKind::AlignOfExpr(expr, _)
            | ExprKind::CountOfExpr(expr) => self.unevaluated_expression(expr),
            ExprKind::Paren(expr)
            | ExprKind::Unary { operand: expr, .. }
            | ExprKind::Member { base: expr, .. } => self.expression(expr),
            ExprKind::Assign { op, target, value } => {
                let target_expr = target;
                self.captured_write(target);
                self.expression(target);
                self.warn_cast_lvalue(target);
                self.expression(value);
                if *op == AssignOp::DivAssign {
                    self.complex_division(expr, target, value);
                }
                // cl.exe has no C4293 for `<<=` and `>>=`
                if matches!(op, AssignOp::ShiftLeftAssign | AssignOp::ShiftRightAssign)
                    && !self.types.flavor().is_msvc()
                {
                    self.shift_count_warning(expr, *op == AssignOp::ShiftLeftAssign, target, value);
                }
                if *op != AssignOp::Assign
                    && let Ok(target) = self.types.typed(target)
                    && target.lvalue
                    && let Ok(from) = self.types.operand_type(value)
                {
                    let updated = self.types.ctypes.unqualified(target.c);
                    if let Ok(conversion) =
                        self.types
                            .compound_conversion(*op, target_expr, from, updated)
                        && let Some((warning, message)) = conversion.warning
                    {
                        self.types.warn(warning, message, expr);
                    }
                }
            }
            ExprKind::Binary {
                op:
                    BinaryOp::Equal
                    | BinaryOp::NotEqual
                    | BinaryOp::Less
                    | BinaryOp::LessEqual
                    | BinaryOp::Greater
                    | BinaryOp::GreaterEqual,
                left,
                right,
            } => {
                self.expression(left);
                self.expression(right);
                self.comparison_warning(expr, left, right);
            }
            ExprKind::Binary {
                op: op @ (BinaryOp::And | BinaryOp::Or),
                left,
                right,
            } => {
                self.expression(left);
                let skipped = self.constant_truth(left) == Some(*op == BinaryOp::Or);
                self.skipped_operand(right, skipped);
            }
            ExprKind::Binary { op, left, right } => {
                self.expression(left);
                self.expression(right);
                match op {
                    BinaryOp::Div => self.complex_division(expr, left, right),
                    BinaryOp::ShiftLeft | BinaryOp::ShiftRight => {
                        self.shift_count_warning(expr, *op == BinaryOp::ShiftLeft, left, right);
                    }
                    _ => {}
                }
            }
            ExprKind::Comma { left, right }
            | ExprKind::Index {
                base: left,
                index: right,
            } => {
                self.expression(left);
                self.expression(right);
            }
            ExprKind::Conditional {
                condition,
                then_value,
                else_value,
            } => {
                self.expression(condition);
                let truth = self.constant_truth(condition);
                if let Some(expr) = then_value {
                    self.skipped_operand(expr, truth == Some(false));
                }
                self.skipped_operand(else_value, truth == Some(true));
                let then_value: &Expr = match then_value {
                    Some(then_value) => then_value,
                    None => condition,
                };
                if let (Ok(left), Ok(right)) = (
                    self.types.operand_type(then_value),
                    self.types.operand_type(else_value),
                ) && self.types.ctypes.is_pointer(left)
                    && self.types.ctypes.is_pointer(right)
                    && let Ok((_, Some(warning))) = self
                        .types
                        .conditional_pointers(then_value, left, else_value, right)
                {
                    self.types.warn(
                        warning,
                        "pointer type mismatch in conditional expression",
                        expr,
                    );
                }
            }
            ExprKind::Call { callee, arguments } => {
                if let Some(&id) = self.types.references.get(&callee.id)
                    && let Some(index) = self
                        .undiagnosed_implicit_functions
                        .iter()
                        .position(|&implicit| implicit == id)
                {
                    self.undiagnosed_implicit_functions.remove(index);
                    self.implicit_function(id);
                }
                if !self.types.unbound_builtin_name(callee) {
                    self.expression(callee);
                }
                for argument in arguments {
                    self.expression(argument);
                }
                self.seh_builtin_scope(callee);
            }
            ExprKind::CompoundLiteral { ty, initializer } => {
                self.type_name(ty);
                let global = !self.in_function;
                let specifiers = &ty.specifiers;
                let storage = if specifiers.is_thread_local {
                    crate::ir::StorageDuration::Thread
                } else if global || specifiers.storage == StorageClass::Static {
                    crate::ir::StorageDuration::Static
                } else {
                    crate::ir::StorageDuration::Automatic
                };
                if global && specifiers.storage == StorageClass::Register {
                    self.reject(expr, "register compound literal at file scope");
                }
                if specifiers.is_thread_local
                    && ((!global && specifiers.storage != StorageClass::Static)
                        || specifiers.storage == StorageClass::Register
                        || specifiers.is_constexpr)
                {
                    self.reject(
                        expr,
                        "invalid storage-class combination for thread-local compound literal",
                    );
                }
                for item in initializer {
                    self.initializer(&item.value);
                }
                if let Ok(literal) = self.types.typed(expr) {
                    let alignas = specifiers.attributes.iter().filter(|attribute| {
                        matches!(attribute.value, crate::ast::Attribute::AlignAs(_))
                    });
                    let alignment = crate::sema::types::requested_alignment(self.types, alignas);
                    let alignment = alignment.unwrap_or_else(|error| {
                        self.report(expr, Err(error));
                        None
                    });
                    if specifiers.is_constexpr && !self.constexpr_literal_type(literal.c) {
                        self.reject(expr, "constexpr compound literal has volatile, atomic, or restrict-qualified type");
                    }
                    if self.variable_array(literal.c) {
                        self.reject(expr, "compound literal has variable length array type");
                    } else {
                        let result = self.types.complete_compound_literal(
                            expr,
                            literal.c,
                            InitializerSource::CompoundLiteral(initializer),
                            storage,
                            specifiers.storage == StorageClass::Register,
                            alignment,
                        );
                        self.element(expr, result);
                        if specifiers.is_constexpr
                            || storage != crate::ir::StorageDuration::Automatic
                        {
                            for item in initializer {
                                self.constant_literal_initializer(
                                    &item.value,
                                    specifiers.is_constexpr,
                                );
                            }
                        }
                    }
                }
            }
            ExprKind::Generic {
                controlling,
                associations,
            } => {
                match controlling {
                    GenericControl::Expr(expr) => self.expression(expr),
                    GenericControl::Type { ty } => self.type_name(ty),
                }
                // gcc warns only in the selected association, clang and cl in all of them
                let selected = self
                    .types
                    .generic_selection(controlling, associations)
                    .ok()
                    .filter(|_| self.types.flavor().is_gcc())
                    .map(|selected| selected.id);
                for association in associations {
                    let value = match association {
                        GenericAssociation::Type { ty, value } => {
                            self.type_name(ty);
                            value
                        }
                        GenericAssociation::Default(value) => value,
                    };
                    if selected.is_some_and(|selected| selected != value.id) {
                        self.unevaluated_expression(value);
                    } else {
                        self.expression(value);
                    }
                }
            }
            ExprKind::StaticAssert(assertion) => self.assertion(assertion),
            _ => {}
        }
    }

    pub(super) fn convert(&mut self, expr: &Expr, to: QualType, context: ConversionContext) {
        if let Ok(from) = self.types.operand_type(expr) {
            self.convert_at(expr, expr, from, to, context);
        }
    }

    fn convert_at(
        &mut self,
        at: &Expr,
        expr: &Expr,
        from: QualType,
        to: QualType,
        context: ConversionContext,
    ) {
        if let Err(reason) = self.types.record_conversion(expr, from, to, context) {
            self.errors
                .push(error(at.provenance, at.expansion, reason.to_string()));
        }
    }

    fn warn_cast_lvalue(&mut self, target: &Expr) {
        if !self.types.features().ms_extensions {
            return;
        }
        let mut cast = target;
        while let ExprKind::Paren(inner) = &cast.value {
            cast = inner;
        }
        if matches!(cast.value, ExprKind::Cast { .. })
            && self.types.typed(cast).is_ok_and(|typed| typed.lvalue)
        {
            self.types.warn(
                Warning::CastLvalue,
                "nonstandard extension used: cast on lvalue",
                cast,
            );
        }
    }

    fn seh_builtin_scope(&mut self, callee: &Expr) {
        let ExprKind::Identifier(name) = &callee.value else {
            return;
        };
        if !self.types.features().microsoft_extensions {
            return;
        }
        let in_except = self.context.seh_except.is_some();
        let in_filter = self.context.seh_except == Some(SehExceptScope::Filter);
        let (allowed, rejection) = match name.as_str() {
            "_exception_code" => (
                in_except,
                "'_exception_code' only allowed in __except block or filter expression",
            ),
            "__exception_code" => (
                in_except,
                "'__exception_code' only allowed in __except block or filter expression",
            ),
            "_exception_info" => (
                in_filter,
                "'_exception_info' only allowed in __except filter expression",
            ),
            "__exception_info" => (
                in_filter,
                "'__exception_info' only allowed in __except filter expression",
            ),
            _ => return,
        };
        if !allowed {
            self.reject(callee, rejection);
        }
    }

    pub(super) fn declarator(&mut self, declarator: &Declarator) {
        match declarator {
            Declarator::Grouped(inner)
            | Declarator::Attributed { inner, .. }
            | Declarator::Pointer { inner, .. }
            | Declarator::BlockPointer { inner, .. } => self.declarator(inner),
            Declarator::Array { inner, size, .. } => {
                self.declarator(inner);
                if let ArraySize::Expression(size) = size {
                    self.expression(size);
                    if let Err(rejection) = self.types.record_extent(size) {
                        self.reject_with(size, rejection);
                    }
                }
            }
            Declarator::Function { inner, parameters } => {
                self.declarator(inner);
                let enclosing_scope = std::mem::replace(&mut self.in_function, true);
                for parameter in parameters.parameters() {
                    self.specifier(&parameter.specifiers.ty);
                    self.declarator(&parameter.declarator);
                }
                self.in_function = enclosing_scope;
            }
            Declarator::Abstract | Declarator::Name(_) => {}
        }
    }

    pub(super) fn specifier(&mut self, ty: &TypeSpecifier) {
        match ty {
            TypeSpecifier::TypeOf(TypeOfOperand::Expression(operand))
            | TypeSpecifier::TypeOfUnqual(TypeOfOperand::Expression(operand)) => {
                self.unevaluated_expression(operand);
                let result = self.types.typeof_expression(operand).map(drop);
                self.report(operand, result);
            }
            TypeSpecifier::TypeOf(TypeOfOperand::Type(operand))
            | TypeSpecifier::TypeOfUnqual(TypeOfOperand::Type(operand)) => self.type_name(operand),
            _ => {}
        }
    }

    fn type_name(&mut self, ty: &TypeName) {
        self.specifier(&ty.specifiers.ty);
        self.declarator(&ty.declarator);
        self.tag(&ty.specifiers.ty);
        let _ = self.types.resolve_type_name(ty);
        if !self.types.flavor().is_gcc() {
            for attribute in &ty.specifiers.attributes {
                if matches!(attribute.value, Attribute::Aligned(_)) {
                    self.types.warn(
                        Warning::IgnoredAttributes,
                        "'aligned' attribute ignored when parsing type",
                        attribute,
                    );
                }
            }
        }
    }
}
