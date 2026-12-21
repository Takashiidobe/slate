use super::asm::is_asm_keyword;
use super::declarator::{DeclaratorError, DeclaratorParser, IdentifierList};
use super::{Annotation, Parser, ParserInput, span_tokens, string_literal_content};
use crate::ast::*;
use crate::const_expr;
use crate::diagnostics::{DiagnosticContext, Warning};
use crate::error::ParseError;
use crate::lexer::{Keyword, Token, TokenSpanExt};
use crate::pp::{DirectiveDiagnostic, DiscardedCondition, PPError};
use crate::reachability::filter_translation_unit;
use crate::target_info::TargetOs;
use std::rc::Rc;

#[derive(Clone, Copy, PartialEq, Eq)]
enum DeclarationContext {
    Ordinary,
    Field,
}

impl Parser {
    pub(super) fn parse_declaration_tokens(
        &self,
        tokens: &[Span<Token>],
    ) -> Result<Declaration, ParseError> {
        let mut parser = self.declarator_parser(tokens, 0);
        let mut specifiers = self.parse_declaration_specifiers(
            &mut parser,
            self.features().implicit_int.is_accepted(),
        )?;
        let declarators =
            self.parse_declarator_list(&mut parser, &mut specifiers, DeclarationContext::Ordinary)?;
        Ok(Declaration {
            specifiers,
            declarators: declarators.into_iter().map(into_init_declarator).collect(),
        })
    }

    pub(super) fn parse_pragma_tokens(&self, tokens: &[Span<Token>]) -> Result<Pragma, ParseError> {
        let text = tokens
            .values()
            .map(String::from)
            .collect::<Vec<_>>()
            .join(" ");
        if let Some(error) = self.omp_pragma_error(tokens) {
            return Err(error);
        }
        let values = tokens.as_tokens();
        let kind = match values.as_slice() {
            [Token::Ident(name), Token::LParen, .., Token::RParen] if name == "pack" => {
                parse_pack(self, &tokens[2..tokens.len() - 1])?
            }
            [Token::Ident(name), Token::Ident(symbol)] if name == "weak" => PragmaKind::Weak {
                name: symbol.to_string(),
                alias: None,
            },
            [
                Token::Ident(name),
                Token::Ident(symbol),
                Token::Equal,
                Token::Ident(alias),
            ] if name == "weak" => PragmaKind::Weak {
                name: symbol.to_string(),
                alias: Some(alias.to_string()),
            },
            [
                Token::Ident(gcc),
                Token::Ident(visibility),
                Token::Ident(action),
                rest @ ..,
            ] if gcc == "GCC" && visibility == "visibility" => {
                let value = match rest {
                    [Token::LParen, Token::Ident(value), Token::RParen] => Some(value.to_string()),
                    _ => None,
                };
                PragmaKind::Visibility {
                    action: parse_stack_action(action)?,
                    visibility: value,
                }
            }
            [Token::Ident(std), Token::Ident(option), Token::Ident(value)] if std == "STDC" => {
                match (parse_stdc_option(option), parse_stdc_value(value)) {
                    (Some(option), Some(value)) => PragmaKind::Stdc { option, value },
                    _ => PragmaKind::Opaque(text.clone()),
                }
            }
            [
                Token::Ident(name),
                Token::LParen,
                Token::Ident(value),
                Token::RParen,
            ] if self.flavor().is_msvc()
                && matches!(name.as_str(), "fenv_access" | "fp_contract") =>
            {
                match parse_msvc_floating_value(value) {
                    Some(value) => PragmaKind::Stdc {
                        option: if name == "fenv_access" {
                            StdcPragmaOption::FenvAccess
                        } else {
                            StdcPragmaOption::FpContract
                        },
                        value,
                    },
                    None => PragmaKind::Opaque(text.clone()),
                }
            }
            [Token::Ident(name), rest @ ..] if name == "float_control" => {
                PragmaKind::FloatControl(parse_float_control(rest))
            }
            [Token::Ident(name), Token::Ident(action)]
                if name == "ms_struct"
                    && !(self.flavor().is_gcc()
                        && self.dialect().target().os == TargetOs::Linux) =>
            {
                match parse_ms_struct_action(action) {
                    Some(action) => PragmaKind::MsStruct { action },
                    None => PragmaKind::Opaque(text.clone()),
                }
            }
            _ => PragmaKind::Opaque(text),
        };
        Ok(Pragma { kind })
    }

    pub(super) fn parse_field_declaration_tokens(
        &self,
        tokens: &[Span<Token>],
    ) -> Result<(DeclarationSpecifiers, Vec<FieldDeclarator>), ParseError> {
        let mut parser = self.declarator_parser(tokens, 0);
        let mut specifiers = self.parse_declaration_specifiers(
            &mut parser,
            self.features().implicit_int.is_accepted(),
        )?;
        let declarators =
            self.parse_declarator_list(&mut parser, &mut specifiers, DeclarationContext::Field)?;
        Ok((
            specifiers,
            declarators.into_iter().map(into_field_declarator).collect(),
        ))
    }

    pub(super) fn declarator_parser<'a>(
        &'a self,
        tokens: &'a [Span<Token>],
        pos: usize,
    ) -> DeclaratorParser<'a> {
        DeclaratorParser::new(tokens, pos, self.context())
    }

    pub(super) fn parse_declaration_specifiers(
        &self,
        parser: &mut DeclaratorParser,
        implicit_int_function: bool,
    ) -> Result<DeclarationSpecifiers, ParseError> {
        parser
            .parse_specifiers(implicit_int_function)
            .map_err(|error| match error {
                DeclaratorError::Parse(error) => error,
                error => self.error_at_tokens(parser.tokens, parser.pos, error.to_string()),
            })
    }

    fn parse_declarator_list(
        &self,
        parser: &mut DeclaratorParser,
        specifiers: &mut DeclarationSpecifiers,
        context: DeclarationContext,
    ) -> Result<Vec<Span<ParsedDeclarator>>, ParseError> {
        let mut declarators = Vec::new();
        let unterminated_member = context == DeclarationContext::Field && parser.peek().is_none();
        if parser.peek() != Some(&Token::Semi) && !unterminated_member {
            declarators.push(self.parse_one_declarator(parser, specifiers, context)?);
        }
        self.finish_declaration(parser, specifiers, context, &mut declarators)?;
        if parser.peek().is_some() {
            return Err(self.error_at_tokens(
                parser.tokens,
                parser.pos,
                "unexpected tokens after declaration",
            ));
        }
        Ok(declarators)
    }

    fn finish_declaration(
        &self,
        parser: &mut DeclaratorParser,
        specifiers: &mut DeclarationSpecifiers,
        context: DeclarationContext,
        declarators: &mut Vec<Span<ParsedDeclarator>>,
    ) -> Result<(), ParseError> {
        while !declarators.is_empty() && parser.matches(Token::Comma) {
            declarators.push(self.parse_one_declarator(parser, specifiers, context)?);
        }
        let unterminated_member = context == DeclarationContext::Field && parser.peek().is_none();
        if !parser.matches(Token::Semi) && !unterminated_member {
            return Err(self.error_at_tokens(parser.tokens, parser.pos, "expected `;`"));
        }
        let ty = std::mem::replace(&mut specifiers.ty, TypeSpecifier::Void);
        specifiers.ty = ty.with_type_attributes(&specifiers.attributes);
        Ok(())
    }

    fn parse_one_declarator(
        &self,
        parser: &mut DeclaratorParser,
        specifiers: &DeclarationSpecifiers,
        context: DeclarationContext,
    ) -> Result<Span<ParsedDeclarator>, ParseError> {
        let tokens = parser.tokens;
        let start = parser.pos;
        let is_field = context == DeclarationContext::Field;
        let (mut attributes, position) = self
            .parse_attribute_groups(tokens, parser.pos)
            .map_err(|error| self.error_at_tokens(tokens, parser.pos, error))?;
        parser.pos = position;
        let declarator = if is_field && parser.peek() == Some(&Token::Colon) {
            Declarator::Abstract
        } else {
            if !matches!(
                parser.peek(),
                Some(&Token::Ident(_)) | Some(&Token::LParen) | Some(&Token::Star)
            ) {
                return Err(self.error_at_tokens(tokens, parser.pos, "expected declarator"));
            }
            parser
                .parse_declarator(false)
                .map_err(|error| self.error_at_tokens(tokens, parser.pos, error.to_string()))?
        };
        if !is_field && let Some(name) = declarator.name() {
            self.names
                .bind(name, specifiers.storage == StorageClass::Typedef);
        }
        let bit_width = if is_field && parser.matches(Token::Colon) {
            let start = parser.pos;
            let (width, end) = const_expr::Parser::parse_one(tokens, start, self.context())
                .map_err(|error| self.error_at_tokens(tokens, start, error.to_string()))?;
            parser.pos = end;
            Some(width)
        } else {
            None
        };
        if is_field && is_asm_keyword(parser.peek(), self.features()) {
            return Err(self.error_at_tokens(
                tokens,
                parser.pos,
                "expected `;` at end of declaration list",
            ));
        }
        let mut asm_label = parser
            .parse_asm_label(specifiers.storage)
            .map_err(|error| self.error_at_tokens(tokens, parser.pos, error))?;
        let (trailing_attributes, position) = self
            .parse_attribute_groups(tokens, parser.pos)
            .map_err(|error| self.error_at_tokens(tokens, parser.pos, error))?;
        parser.pos = position;
        attributes.extend(trailing_attributes);
        if !is_field && asm_label.is_none() {
            asm_label = parser
                .parse_asm_label(specifiers.storage)
                .map_err(|error| self.error_at_tokens(tokens, parser.pos, error))?;
            let (trailing_attributes, position) =
                self.parse_attribute_groups(tokens, parser.pos)
                    .map_err(|error| self.error_at_tokens(tokens, parser.pos, error))?;
            parser.pos = position;
            attributes.extend(trailing_attributes);
        }
        let initializer = if parser.matches(Token::Equal) {
            Some(self.parse_declaration_initializer(parser)?)
        } else {
            None
        };
        Ok(self.cover_tokens(
            ParsedDeclarator {
                declarator,
                bit_width,
                asm_label,
                attributes,
                initializer,
            },
            tokens,
            start,
            parser.pos,
        ))
    }

    fn parse_declaration_initializer(
        &self,
        parser: &mut DeclaratorParser,
    ) -> Result<Initializer, ParseError> {
        let tokens = parser.tokens;
        parser
            .parse_initializer()
            .map_err(|error| self.error_at_tokens(tokens, parser.pos, error.to_string()))
    }

    pub(super) fn parse_static_assert(
        &self,
        tokens: &[Span<Token>],
    ) -> Result<StaticAssert, ParseError> {
        if tokens.value_at(1) != Some(&Token::LParen) {
            return Err(self.error_at_tokens(tokens, 1, "expected `(` after static assertion"));
        }
        let close = matching_paren(tokens, 1)
            .ok_or_else(|| self.error_at_tokens(tokens, 1, "expected `)`"))?;
        if tokens.value_at(close + 1) != Some(&Token::Semi) {
            return Err(self.error_at_tokens(tokens, close + 1, "expected `;`"));
        }
        let arguments = &tokens[2..close];
        let comma = top_level_token(arguments, &Token::Comma);
        let condition_end = comma.unwrap_or(arguments.len());
        let condition = self.parse_expression(&arguments[..condition_end])?;
        let message = comma
            .map(|comma| {
                let pieces = &arguments[comma + 1..];
                let contents: Option<Vec<&str>> = pieces
                    .iter()
                    .map(|piece| string_literal_content(&piece.value))
                    .collect();
                if let Some(contents) = contents
                    && !contents.is_empty()
                {
                    Ok(contents.concat())
                } else {
                    Err(self.error_at_tokens(
                        arguments,
                        comma + 1,
                        "expected static assertion message",
                    ))
                }
            })
            .transpose()?;
        Ok(StaticAssert { condition, message })
    }

    pub(super) fn parse_input(
        &mut self,
        mut input: ParserInput,
        root_file: FileId,
        macros: MacroInvocations,
        discarded: Vec<DiscardedCondition>,
    ) -> Result<TranslationUnit, ParseError> {
        if self.flavor().is_msvc()
            && !self.features().dollars_in_identifiers
            && let Some(position) = input
                .tokens
                .iter()
                .position(|token| token.value.is_dollar_identifier())
        {
            return Err(self.error_at_tokens(
                &input.tokens,
                position,
                "character '$' is not permitted in an identifier with /Za",
            ));
        }
        self.mark_ms_asm_lines(&mut input);
        if self.flavor().is_gcc() {
            input.drop_c23_va_start_extra_arguments();
        }
        input.append_discarded(discarded);
        self.tags.borrow_mut().clear();
        self.discarded_asserts.borrow_mut().clear();
        self.input = Rc::new(input);
        let input = self.input.clone();
        let mut position = 0;
        let code = &input.tokens[..input.code_end];
        self.macros.replace(macros);
        let parsed = self.parse_decls(code, &mut position, false);
        let mut macros = self.macros.take();
        let mut decls = parsed?;
        for annotation in input.take_remaining() {
            decls.push(self.declaration_annotation(annotation)?);
        }
        let unit = TranslationUnit {
            dialect: self.dialect().clone(),
            decls,
            tags: self.tags.take(),
            macros: MacroInvocations::default(),
            macro_type_arguments: Vec::new(),
            discarded_asserts: self.discarded_asserts.take(),
        };
        let unit = if self.all_declarations {
            unit
        } else {
            filter_translation_unit(&unit, root_file, &self.forced_roots, &macros)
        };
        let macro_type_arguments = super::macro_nodes::map_macro_nodes(&input, &unit, &mut macros);
        self.input = Rc::default();
        drop(input);
        Ok(TranslationUnit {
            macros,
            macro_type_arguments,
            ..unit
        })
    }

    fn declaration_annotation(&self, annotation: Span<Annotation>) -> Result<Decl, ParseError> {
        let kind = match &annotation.value {
            Annotation::Comment(group) => DeclKind::Comment(group.clone()),
            Annotation::Pragma(tokens) => DeclKind::Pragma(self.parse_pragma_tokens(tokens)?),
        };
        Ok(annotation.with_value(kind))
    }

    fn parse_decls(
        &mut self,
        tokens: &[Span<Token>],
        position: &mut usize,
        linkage: bool,
    ) -> Result<Vec<Decl>, ParseError> {
        let extra_semi = if !linkage && self.flavor().is_msvc() && !self.features().ms_extensions {
            (DiagnosticContext {
                options: &self.dialect().options().diagnostics,
                standard: self.standard(),
                flavor: self.flavor(),
            })
            .severity(Warning::ExtraTopLevelSemi)
        } else {
            None
        };
        let mut decls = Vec::new();
        while *position < tokens.len() {
            for annotation in self.input.take(tokens, *position, *position) {
                decls.push(self.declaration_annotation(annotation)?);
            }
            if linkage && tokens.value_at(*position) == Some(&Token::RBrace) {
                *position += 1;
                return Ok(decls);
            }
            if tokens.value_at(*position) == Some(&Token::Semi) {
                if let Some(severity) = extra_semi {
                    let text = "empty statement at global scope";
                    let error = self.error_at_tokens(tokens, *position, text);
                    self.directive_diagnostics.push(DirectiveDiagnostic {
                        severity,
                        text: text.into(),
                        error: PPError {
                            message: error.message,
                            source_code: error.source_code,
                            span: Some(error.span),
                        },
                        warning: Some(Warning::ExtraTopLevelSemi),
                    });
                }
                *position += 1;
                continue;
            }
            if tokens.value_at(*position) == Some(&Token::Keyword(Keyword::Extern))
                && matches!(tokens.value_at(*position + 1), Some(Token::StringLit(_)))
                && tokens.value_at(*position + 2) == Some(&Token::LBrace)
            {
                *position += 3;
                decls.extend(self.parse_decls(tokens, position, true)?);
                continue;
            }
            let start = *position;
            let decl = self.parse_external_item(tokens, position)?;
            let mut comments = Vec::new();
            for annotation in self.input.take(tokens, start, position.saturating_sub(1)) {
                if let Annotation::Comment(group) = &annotation.value {
                    let group = group.clone().into_trailing();
                    comments.push(annotation.with_value(DeclKind::Comment(group)));
                } else {
                    decls.push(self.declaration_annotation(annotation)?);
                }
            }
            decls.push(span_tokens(decl, &tokens[start..*position], self.context()));
            decls.extend(comments);
        }
        if linkage {
            return Err(self.error_at_tokens(tokens, *position, "expected `}`"));
        }
        Ok(decls)
    }

    pub(super) fn parse_external_item(
        &self,
        tokens: &[Span<Token>],
        position: &mut usize,
    ) -> Result<DeclKind, ParseError> {
        let mut start = *position;
        let extension = Token::Ident("__extension__".into());
        let after_extensions = start
            + tokens[start..]
                .iter()
                .take_while(|token| token.value == extension)
                .count();
        if tokens.value_at(after_extensions) == Some(&Token::Keyword(Keyword::StaticAssert)) {
            start = after_extensions;
        }
        if tokens.value_at(start) == Some(&Token::Keyword(Keyword::StaticAssert))
            || is_asm_keyword(tokens.value_at(start), self.features())
        {
            let end = start
                + top_level_semi(&tokens[start..])
                    .ok_or_else(|| self.error_at_tokens(tokens, start, "expected `;`"))?
                + 1;
            *position = end;
            let item = &tokens[start..end];
            if tokens.value_at(start) == Some(&Token::Keyword(Keyword::StaticAssert)) {
                return self.parse_static_assert(item).map(DeclKind::StaticAssert);
            }
            return self
                .parse_file_scope_asm(item)?
                .map(DeclKind::Asm)
                .ok_or_else(|| self.error_at_tokens(tokens, start, "expected asm"));
        }
        if tokens.value_at(start) == Some(&Token::LBracket)
            && tokens.value_at(start + 1) == Some(&Token::LBracket)
        {
            let (attributes, end) = self
                .parse_attribute_groups(tokens, start)
                .map_err(|error| self.error_at_tokens(tokens, start, error))?;
            if tokens.value_at(end) == Some(&Token::Semi) {
                *position = end + 1;
                return Ok(DeclKind::Attribute(attributes));
            }
        }
        let mut parser = self.declarator_parser(tokens, start);
        parser.identifier_list = IdentifierList::Accepted;
        let mut specifiers = self.parse_declaration_specifiers(
            &mut parser,
            self.features().implicit_int.is_accepted(),
        )?;
        let mut declarators = Vec::new();
        if parser.peek() != Some(&Token::Semi) {
            let mut first =
                self.parse_one_declarator(&mut parser, &specifiers, DeclarationContext::Ordinary)?;
            let identifier_list =
                std::mem::replace(&mut parser.identifier_list, IdentifierList::Rejected);
            let untyped_parameter_declaration = self.flavor().is_gcc()
                && self.features().identifier_list_definitions.is_accepted()
                && matches!(parser.peek(), Some(Token::Semi | Token::Comma));
            if let IdentifierList::Parsed(names) = identifier_list
                && !untyped_parameter_declaration
            {
                if !self.features().identifier_list_definitions.is_accepted() {
                    return Err(self.error_at_tokens(
                        tokens,
                        start,
                        "identifier lists in function definitions were removed in C23",
                    ));
                }
                let (parameters, end) =
                    self.parse_kr_parameter_declarations(tokens, parser.pos, &names)?;
                if let Some(list) = first.value.declarator.function_parameters_mut() {
                    *list = ParameterList::IdentifierList { parameters };
                }
                parser.pos = end;
            }
            if parser.peek() == Some(&Token::LBrace)
                && first.declarator.function_parameters().is_some()
                && first.initializer.is_none()
            {
                let _scope = self.enter_scope();
                for (name, binding) in &parser.definition_bindings {
                    self.names
                        .bind(name, matches!(binding, super::NameBinding::Typedef));
                }
                let body = self.parse_function_body(tokens, &mut parser.pos, &first.declarator)?;
                *position = parser.pos;
                let ty = std::mem::replace(&mut specifiers.ty, TypeSpecifier::Void);
                specifiers.ty = ty.with_type_attributes(&specifiers.attributes);
                return Ok(DeclKind::Function(FunctionDefinition {
                    specifiers,
                    declarator: first.value.declarator,
                    attributes: first.value.attributes,
                    body,
                }));
            }
            declarators.push(first);
        }
        self.finish_declaration(
            &mut parser,
            &mut specifiers,
            DeclarationContext::Ordinary,
            &mut declarators,
        )?;
        *position = parser.pos;
        Ok(DeclKind::Declaration(Declaration {
            specifiers,
            declarators: declarators.into_iter().map(into_init_declarator).collect(),
        }))
    }
}

fn parse_stack_action(token: &str) -> Result<PragmaStackAction, ParseError> {
    match token {
        "push" => Ok(PragmaStackAction::Push),
        "pop" => Ok(PragmaStackAction::Pop),
        "show" => Ok(PragmaStackAction::Show),
        _ => Ok(PragmaStackAction::Set),
    }
}

fn parse_stack_action_token(token: &Token) -> Result<PragmaStackAction, ParseError> {
    match token {
        Token::Ident(value) => parse_stack_action(value),
        _ => Err(ParseError::new(
            "<pragma>",
            "",
            0,
            1,
            "expected pragma stack action",
        )),
    }
}

fn parse_ms_struct_action(token: &str) -> Option<MsStructAction> {
    match token {
        "on" => Some(MsStructAction::On),
        "off" => Some(MsStructAction::Off),
        "reset" => Some(MsStructAction::Reset),
        _ => None,
    }
}

fn parse_stdc_option(token: &str) -> Option<StdcPragmaOption> {
    match token {
        "FENV_ACCESS" => Some(StdcPragmaOption::FenvAccess),
        "FP_CONTRACT" => Some(StdcPragmaOption::FpContract),
        "CX_LIMITED_RANGE" => Some(StdcPragmaOption::CxLimitedRange),
        "FLOAT_CONST_DECIMAL64" => Some(StdcPragmaOption::FloatConstDecimal64),
        _ => None,
    }
}

fn parse_stdc_value(token: &str) -> Option<StdcPragmaValue> {
    match token {
        "ON" => Some(StdcPragmaValue::On),
        "OFF" => Some(StdcPragmaValue::Off),
        "DEFAULT" => Some(StdcPragmaValue::Default),
        _ => None,
    }
}

fn parse_msvc_floating_value(token: &str) -> Option<StdcPragmaValue> {
    match token {
        "on" => Some(StdcPragmaValue::On),
        "off" => Some(StdcPragmaValue::Off),
        _ => None,
    }
}

fn parse_float_control(tokens: &[Token]) -> FloatControl {
    let [Token::LParen, rest @ ..] = tokens else {
        return FloatControl::Malformed;
    };
    let Some(close) = rest.iter().position(|token| *token == Token::RParen) else {
        return FloatControl::Malformed;
    };
    let words: Option<Vec<&str>> = rest[..close]
        .split(|token| *token == Token::Comma)
        .map(|argument| match argument {
            [Token::Ident(word)] => Some(word.as_str()),
            _ => None,
        })
        .collect();
    let option = |word| match word {
        "precise" => Some(FloatControlOption::Precise),
        "except" => Some(FloatControlOption::Except),
        _ => None,
    };
    let enabled = |word| match word {
        "on" => Some(true),
        "off" => Some(false),
        _ => None,
    };
    let set = |option, enabled, push| FloatControl::Set {
        option,
        enabled,
        push,
    };
    match words.as_deref() {
        Some(["push"]) => FloatControl::Push,
        Some(["pop"]) => FloatControl::Pop,
        Some([kind]) => option(kind).map_or(FloatControl::Malformed, |kind| set(kind, true, false)),
        Some([kind, value]) => match (option(kind), enabled(value)) {
            (Some(kind), Some(value)) => set(kind, value, false),
            _ => FloatControl::Malformed,
        },
        Some([kind, value, "push"]) => match (option(kind), enabled(value)) {
            (Some(kind), Some(value)) => set(kind, value, true),
            _ => FloatControl::Malformed,
        },
        _ => FloatControl::Malformed,
    }
}

fn parse_pack(parser: &Parser, tokens: &[Span<Token>]) -> Result<PragmaKind, ParseError> {
    let action = tokens.first().map_or(PragmaStackAction::Set, |token| {
        parse_stack_action_token(&token.value).unwrap_or(PragmaStackAction::Set)
    });
    let mut arguments = match action {
        PragmaStackAction::Set => tokens,
        _ => tokens.get(2..).unwrap_or_default(),
    }
    .split(|token| token.value == Token::Comma)
    .filter(|argument| !argument.is_empty());
    let mut label = None;
    let mut alignment = None;
    for argument in arguments.by_ref() {
        match &argument.as_tokens()[..] {
            [Token::Ident(name)] if label.is_none() && alignment.is_none() => {
                label = Some(name.to_string());
            }
            _ => {
                let checkpoint = parser.checkpoint();
                if let Ok(expression) =
                    const_expr::Parser::parse_expression(argument, parser.context())
                {
                    checkpoint.commit();
                    alignment = Some(expression);
                }
            }
        }
    }
    Ok(PragmaKind::Pack {
        action,
        label,
        alignment,
    })
}

struct ParsedDeclarator {
    declarator: Declarator,
    bit_width: Option<Expr>,
    asm_label: Option<Span<AsmLabel>>,
    attributes: Vec<Span<Attribute>>,
    initializer: Option<Initializer>,
}

fn into_init_declarator(parsed: Span<ParsedDeclarator>) -> InitDeclarator {
    parsed.map(|parsed| InitDeclaratorKind {
        declarator: parsed.declarator,
        asm_label: parsed.asm_label,
        attributes: parsed.attributes,
        initializer: parsed.initializer,
    })
}

fn into_field_declarator(parsed: Span<ParsedDeclarator>) -> FieldDeclarator {
    parsed.map(|parsed| FieldDeclaratorKind {
        declarator: parsed.declarator,
        bit_width: parsed.bit_width,
        attributes: parsed.attributes,
    })
}

pub(super) fn specifiers_with_type(ty: TypeSpecifier) -> DeclarationSpecifiers {
    DeclarationSpecifiers {
        ty,
        qualifiers: Qualifiers::default(),
        storage: StorageClass::None,
        is_thread_local: false,
        is_block: false,
        is_inline: false,
        is_noreturn: false,
        is_constexpr: false,
        attributes: Vec::new(),
        type_macro: None,
    }
}

pub(super) fn set_qualifier(qualifiers: &mut Qualifiers, qualifier: Keyword) {
    match qualifier {
        Keyword::Const => qualifiers.is_const = true,
        Keyword::Volatile => qualifiers.is_volatile = true,
        Keyword::Restrict => qualifiers.is_restrict = true,
        Keyword::Atomic => qualifiers.is_atomic = true,
        Keyword::Unaligned => qualifiers.is_unaligned = true,
        Keyword::Ptr32 => qualifiers.is_ptr32 = true,
        Keyword::Ptr64 => qualifiers.is_ptr64 = true,
        Keyword::Sptr => qualifiers.is_sptr = true,
        Keyword::Uptr => qualifiers.is_uptr = true,
        Keyword::SegFs => qualifiers.is_seg_fs = true,
        Keyword::SegGs => qualifiers.is_seg_gs = true,
        _ => {}
    }
}

pub(super) fn bare_identifier_names<'a>(
    tokens: impl IntoIterator<Item = &'a Token>,
    context: super::ParseContext<'_>,
) -> Option<Vec<String>> {
    let mut names = Vec::new();
    let mut expect_ident = true;
    for token in tokens {
        if expect_ident {
            match token {
                Token::Ident(name) if !context.is_type_name(name) => names.push(name.to_string()),
                _ => return None,
            }
        } else if *token != Token::Comma {
            return None;
        }
        expect_ident = !expect_ident;
    }
    (!names.is_empty() && !expect_ident).then_some(names)
}

pub(crate) fn matching_brace(tokens: &[Span<Token>], open: usize) -> Option<usize> {
    let mut depth = 0i32;
    for (offset, token) in tokens[open..].iter().enumerate() {
        match token.value {
            Token::LBrace => depth += 1,
            Token::RBrace => {
                depth -= 1;
                if depth == 0 {
                    return Some(open + offset);
                }
            }
            _ => {}
        }
    }
    None
}

pub(super) fn split_top_level<'a>(
    tokens: &'a [Span<Token>],
    delimiter: &Token,
) -> Vec<&'a [Span<Token>]> {
    let mut segments = Vec::new();
    let mut depth = 0i32;
    let mut start = 0;
    for (position, token) in tokens.iter().enumerate() {
        match &token.value {
            Token::LBrace | Token::LParen | Token::LBracket => depth += 1,
            Token::RBrace | Token::RParen | Token::RBracket => depth -= 1,
            value if depth == 0 && value == delimiter => {
                segments.push(&tokens[start..position]);
                start = position + 1;
            }
            _ => {}
        }
    }
    if start < tokens.len() {
        segments.push(&tokens[start..]);
    }
    segments
}

pub(super) fn matching_paren(tokens: &[Span<Token>], open: usize) -> Option<usize> {
    let mut depth = 0i32;
    for (offset, token) in tokens[open..].iter().enumerate() {
        match token.value {
            Token::LParen => depth += 1,
            Token::RParen => {
                depth -= 1;
                if depth == 0 {
                    return Some(open + offset);
                }
            }
            _ => {}
        }
    }
    None
}

pub(super) fn top_level_semi(tokens: &[Span<Token>]) -> Option<usize> {
    top_level_token(tokens, &Token::Semi)
}

pub(super) fn member_end(tokens: &[Span<Token>]) -> Option<(usize, &Token)> {
    let mut depth = 0i32;
    for (offset, token) in tokens.iter().enumerate() {
        match token.value {
            Token::Semi if depth == 0 => return Some((offset, &token.value)),
            Token::RBrace if depth == 0 => return Some((offset, &token.value)),
            Token::LParen | Token::LBrace | Token::LBracket => depth += 1,
            Token::RParen | Token::RBrace | Token::RBracket => depth -= 1,
            _ => {}
        }
    }
    None
}

pub(super) fn top_level_token(tokens: &[Span<Token>], target: &Token) -> Option<usize> {
    let mut depth = 0i32;
    for (offset, token) in tokens.iter().enumerate() {
        if depth == 0 && &token.value == target {
            return Some(offset);
        }
        match token.value {
            Token::LParen | Token::LBrace | Token::LBracket => depth += 1,
            Token::RParen | Token::RBrace | Token::RBracket => depth -= 1,
            _ => {}
        }
    }
    None
}
