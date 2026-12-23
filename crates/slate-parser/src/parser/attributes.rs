use super::{ParseContext, Parser, string_literal_content};
use crate::ast::*;
use crate::attribute_support;
use crate::compiler_args::CompilerFlavor;
use crate::const_expr;
use crate::lexer::{Token, TokenSpanExt};
use crate::target_info::TargetFamily;

impl Parser {
    pub(super) fn parse_attribute_groups(
        &self,
        tokens: &[Span<Token>],
        position: usize,
    ) -> Result<(Vec<Span<Attribute>>, usize), String> {
        parse_attribute_groups(tokens, position, self.biggest_alignment, self.context())
    }
}

pub(super) struct AttrCursor<'a> {
    tokens: &'a [Span<Token>],
    pos: usize,
}

impl<'a> AttrCursor<'a> {
    pub(super) fn new(tokens: &'a [Span<Token>], pos: usize) -> Self {
        Self { tokens, pos }
    }

    pub(super) fn peek(&self) -> Option<&Token> {
        self.tokens.value_at(self.pos)
    }

    fn at_c23_group(&self) -> bool {
        self.peek() == Some(&Token::LBracket)
            && self.tokens.value_at(self.pos + 1) == Some(&Token::LBracket)
    }

    pub(super) fn consume(&mut self, token: &Token) -> bool {
        if self.peek() == Some(token) {
            self.pos += 1;
            true
        } else {
            false
        }
    }

    pub(super) fn expect(&mut self, token: Token, message: &str) -> Result<(), String> {
        if self.consume(&token) {
            Ok(())
        } else {
            Err(message.into())
        }
    }

    pub(super) fn expect_ident(&mut self, message: &str) -> Result<String, String> {
        match self.peek() {
            Some(Token::Ident(name)) => {
                let name = name.to_string();
                self.pos += 1;
                Ok(name)
            }
            Some(Token::Keyword(keyword)) => {
                let name = <&str>::from(*keyword).to_string();
                self.pos += 1;
                Ok(name)
            }
            _ => Err(message.into()),
        }
    }

    pub(super) fn parse_parenthesized_arguments(
        &mut self,
        message: &str,
    ) -> Result<&'a [Span<Token>], String> {
        if !self.consume(&Token::LParen) {
            return Ok(&[]);
        }
        let start = self.pos;
        let mut depth = 0;
        while let Some(token) = self.peek() {
            match token {
                Token::LParen => depth += 1,
                Token::RParen if depth == 0 => break,
                Token::RParen => depth -= 1,
                _ => {}
            }
            self.pos += 1;
        }
        let arguments = &self.tokens[start..self.pos];
        self.expect(Token::RParen, message)?;
        Ok(arguments)
    }
}

pub(super) fn parse_attribute_groups(
    tokens: &[Span<Token>],
    position: usize,
    biggest_alignment: i64,
    context: ParseContext<'_>,
) -> Result<(Vec<Span<Attribute>>, usize), String> {
    let mut cursor = AttrCursor::new(tokens, position);
    let mut attributes = Vec::new();
    loop {
        if let Some(convention) = keyword_calling_convention(cursor.peek()) {
            let start = cursor.pos;
            cursor.pos += 1;
            attributes.push(locate_attribute(
                tokens,
                start,
                cursor.pos,
                Attribute::CallingConvention(convention),
            ));
        } else if cursor.consume(&Token::Ident("__declspec".into())) {
            cursor.expect(Token::LParen, "expected `(` after __declspec")?;
            while !cursor.consume(&Token::RParen) {
                let start = cursor.pos;
                let name = cursor.expect_ident("expected declspec name")?;
                let end = cursor.pos;
                let arguments = cursor
                    .parse_parenthesized_arguments("expected `)` after declspec arguments")?;
                let canonical = match name.as_str() {
                    "align" => "aligned",
                    "allocate" => "section",
                    _ => &name,
                };
                let attribute = if declspec_registered(&name, context) {
                    parse_attribute_spelling(
                        &name,
                        canonical,
                        arguments,
                        biggest_alignment,
                        context,
                    )?
                } else {
                    Attribute::IgnoredDeclspec {
                        name,
                        arguments: arguments.values().map(String::from).collect(),
                    }
                };
                attributes.push(locate_attribute(tokens, start, end, attribute));
                cursor.consume(&Token::Comma);
            }
        } else if matches!(cursor.peek(), Some(Token::Ident(name)) if context.features().is_alignas_spelling(name))
        {
            cursor.pos += 1;
            let end = cursor.pos;
            let start = end - 1;
            let arguments =
                cursor.parse_parenthesized_arguments("expected `)` after `_Alignas` argument")?;
            if arguments.is_empty() {
                return Err("expected `(` after `_Alignas`".into());
            }
            let operand = match const_expr::Parser::try_parse_full_type_name(arguments, context) {
                Some(ty) => AlignAsOperand::Type { ty },
                None => AlignAsOperand::Expr(parse_attribute_expression(arguments, context)?),
            };
            attributes.push(locate_attribute(
                tokens,
                start,
                end,
                Attribute::AlignAs(operand),
            ));
        } else if cursor.consume(&Token::Ident("__attribute__".into()))
            || cursor.consume(&Token::Ident("__attribute".into()))
        {
            cursor.expect(Token::LParen, "expected `((` after __attribute__")?;
            cursor.expect(Token::LParen, "expected `((` after __attribute__")?;
            if cursor.consume(&Token::RParen) {
                cursor.expect(Token::RParen, "expected `))` after attributes")?;
                continue;
            }
            loop {
                let start = cursor.pos;
                let name = cursor.expect_ident("expected attribute name")?;
                let end = cursor.pos;
                let arguments = cursor
                    .parse_parenthesized_arguments("expected `)` after attribute arguments")?;
                let attribute = if gnu_registered(&name, context) {
                    parse_attribute(&name, arguments, biggest_alignment, context)?
                } else {
                    unknown_attribute(&name, arguments)
                };
                attributes.push(locate_attribute(tokens, start, end, attribute));
                if cursor.consume(&Token::Comma) {
                    continue;
                }
                cursor.expect(Token::RParen, "expected `))` after attributes")?;
                cursor.expect(Token::RParen, "expected `))` after attributes")?;
                break;
            }
        } else if let Some(kind) = sme_keyword(cursor.peek(), context) {
            let start = cursor.pos;
            cursor.pos += 1;
            let arguments = cursor.parse_parenthesized_arguments("expected `)` after SME state")?;
            let end = cursor.pos;
            attributes.push(locate_attribute(
                tokens,
                start,
                end,
                sme_attribute(kind, arguments),
            ));
        } else if cursor.at_c23_group() {
            parse_c23_group(&mut cursor, &mut attributes, biggest_alignment, context)?;
        } else {
            break;
        }
    }
    Ok((attributes, cursor.pos))
}

pub(super) fn parse_c23_attribute_groups(
    tokens: &[Span<Token>],
    position: usize,
    biggest_alignment: i64,
    context: ParseContext<'_>,
) -> Result<(Vec<Span<Attribute>>, usize), String> {
    let mut cursor = AttrCursor::new(tokens, position);
    let mut attributes = Vec::new();
    while cursor.at_c23_group() {
        parse_c23_group(&mut cursor, &mut attributes, biggest_alignment, context)?;
    }
    Ok((attributes, cursor.pos))
}

fn parse_c23_group(
    cursor: &mut AttrCursor<'_>,
    attributes: &mut Vec<Span<Attribute>>,
    biggest_alignment: i64,
    context: ParseContext<'_>,
) -> Result<(), String> {
    let tokens = cursor.tokens;
    cursor.pos += 2;
    loop {
        if cursor.consume(&Token::RBracket) {
            cursor.expect(Token::RBracket, "expected `]]` after C23 attributes")?;
            break;
        }
        if cursor.consume(&Token::Comma) {
            continue;
        }
        cursor.consume(&Token::Ident("__extension__".into()));
        let start = cursor.pos;
        let mut name = cursor.expect_ident("expected C23 attribute name")?;
        let scoped = if cursor.consume(&Token::Colon) {
            cursor.expect(Token::Colon, "expected `::` in attribute name")?;
            true
        } else {
            cursor.consume(&Token::ColonColon)
        };
        if scoped {
            let last = cursor.expect_ident("expected attribute name after `::`")?;
            name.push_str("::");
            name.push_str(&last);
        }
        let end = cursor.pos;
        let arguments =
            cursor.parse_parenthesized_arguments("expected `)` after attribute arguments")?;
        let sme = name
            .strip_prefix("arm::")
            .and_then(sme_kind)
            .filter(|_| context.dialect().target().family == TargetFamily::AArch64);
        let attribute = if let Some(kind) = sme {
            sme_attribute(kind, arguments)
        } else {
            match c23_attribute_name(&name).filter(|_| c23_registered(&name, context)) {
                Some(canonical) => parse_attribute_spelling(
                    &name,
                    canonical,
                    arguments,
                    biggest_alignment,
                    context,
                )?,
                None => unknown_attribute(&name, arguments),
            }
        };
        attributes.push(locate_attribute(tokens, start, end, attribute));
        if cursor.consume(&Token::Comma) {
            continue;
        }
        cursor.expect(Token::RBracket, "expected `]]` after C23 attributes")?;
        cursor.expect(Token::RBracket, "expected `]]` after C23 attributes")?;
        break;
    }
    Ok(())
}

fn locate_attribute(
    tokens: &[Span<Token>],
    start: usize,
    end: usize,
    attribute: Attribute,
) -> Span<Attribute> {
    let mut span = tokens[start].derive(attribute);
    if let Some(last) = tokens.get(end.saturating_sub(1)) {
        span.spelling = span.spelling.through(last.spelling);
        span.expansion = span.expansion.through(last.expansion);
    }
    span
}

pub(super) fn parse_attribute(
    name: &str,
    arguments: &[Span<Token>],
    biggest_alignment: i64,
    context: ParseContext<'_>,
) -> Result<Attribute, String> {
    let checkpoint = context.parser().map(Parser::checkpoint);
    let attribute = parse_attribute_value(name, arguments, biggest_alignment, context)?;
    if !matches!(attribute, Attribute::Invalid { .. })
        && let Some(checkpoint) = checkpoint
    {
        checkpoint.commit();
    }
    Ok(attribute)
}

fn parse_attribute_value(
    name: &str,
    arguments: &[Span<Token>],
    biggest_alignment: i64,
    context: ParseContext<'_>,
) -> Result<Attribute, String> {
    let parse_expression =
        |arguments: &[Span<Token>]| parse_attribute_expression(arguments, context);
    let canonical_name = unwrapped_attribute_name(name);
    let string_argument = || {
        let pieces: Option<Vec<&str>> = arguments
            .iter()
            .map(|piece| string_literal_content(&piece.value))
            .collect();
        pieces
            .filter(|pieces| !pieces.is_empty())
            .map(|pieces| pieces.concat())
    };
    let single_ident = || match arguments {
        [single] => match &single.value {
            Token::Ident(value) => Some(value.to_string()),
            _ => None,
        },
        _ => None,
    };
    let single_int = || match arguments {
        [single] => match &single.value {
            token @ Token::IntLit(_) => token.integer_value(),
            _ => None,
        },
        _ => None,
    };
    let integers = || {
        arguments
            .split(|token| token.value == Token::Comma)
            .map(|tokens| match tokens {
                [single] => match &single.value {
                    token @ Token::IntLit(_) => token.integer_value().ok_or(()),
                    _ => Err(()),
                },
                _ => Err(()),
            })
            .collect::<Result<Vec<_>, _>>()
            .ok()
    };
    match canonical_name {
        "packed" if arguments.is_empty() => Ok(Attribute::Packed),
        "address_space" | "pass_object_size" | "pass_dynamic_object_size" => {
            Ok(match parse_expression(arguments) {
                Ok(value) => match canonical_name {
                    "address_space" => Attribute::AddressSpace(value),
                    _ => Attribute::PassObjectSize {
                        size_type: value,
                        dynamic: canonical_name == "pass_dynamic_object_size",
                    },
                },
                Err(_) => invalid_attribute(name, arguments),
            })
        }
        "lifetimebound" if arguments.is_empty() => Ok(Attribute::LifetimeBound),
        "overloadable" if arguments.is_empty() => Ok(Attribute::Overloadable),
        "gnu_inline" if arguments.is_empty() => Ok(Attribute::GnuInline),
        "nothrow" if arguments.is_empty() => Ok(Attribute::NoThrow),
        "selectany" if arguments.is_empty() => Ok(Attribute::SelectAny),
        "thread" if arguments.is_empty() => Ok(Attribute::ThreadLocal),
        "noalias" if arguments.is_empty() => Ok(Attribute::NoAlias),
        "restrict" if arguments.is_empty() => Ok(Attribute::RestrictReturn),
        "optnone" if arguments.is_empty() => Ok(Attribute::OptimizeNone),
        "code_seg" => Ok(string_argument()
            .map(Attribute::CodeSeg)
            .unwrap_or_else(|| invalid_attribute(name, arguments))),
        "aligned" => Ok(match single_int() {
            Some(value) => Attribute::Aligned(integer_argument(value, arguments)),
            None if arguments.is_empty() => {
                Attribute::Aligned(integer_argument(biggest_alignment, arguments))
            }
            None => Attribute::Aligned(parse_expression(arguments)?),
        }),
        "vector_size" => Ok(match single_int() {
            Some(value) => Attribute::VectorSize(integer_argument(value, arguments)),
            None if !arguments.is_empty() => Attribute::VectorSize(parse_expression(arguments)?),
            None => invalid_attribute(name, arguments),
        }),
        "mode" => Ok(match single_ident() {
            Some(mode) => Attribute::Mode(mode),
            None if context.dialect().flavor() == CompilerFlavor::Gcc
                && is_single_argument(arguments) =>
            {
                Attribute::IgnoredMode {
                    arguments: arguments.values().map(String::from).collect(),
                }
            }
            None => invalid_attribute(name, arguments),
        }),
        "visibility" => Ok(string_argument()
            .map(Attribute::Visibility)
            .unwrap_or_else(|| invalid_attribute(name, arguments))),
        "section" => Ok(string_argument()
            .map(Attribute::Section)
            .unwrap_or_else(|| invalid_attribute(name, arguments))),
        "annotate" => Ok(string_argument()
            .map(Attribute::Annotate)
            .unwrap_or_else(|| invalid_attribute(name, arguments))),
        "target" => Ok(string_argument()
            .map(Attribute::Target)
            .unwrap_or_else(|| invalid_attribute(name, arguments))),
        "alias" => Ok(string_argument()
            .map(Attribute::Alias)
            .unwrap_or_else(|| invalid_attribute(name, arguments))),
        "weakref" if arguments.is_empty() => Ok(Attribute::WeakRef(None)),
        "weakref" => Ok(string_argument()
            .map(|target| Attribute::WeakRef(Some(target)))
            .unwrap_or_else(|| invalid_attribute(name, arguments))),
        "nonnull" if arguments.is_empty() => Ok(Attribute::NonNull(Vec::new())),
        "nonnull" => Ok(integers()
            .map(Attribute::NonNull)
            .unwrap_or_else(|| invalid_attribute(name, arguments))),
        "assume_aligned" => Ok(
            match arguments
                .split(|token| token.value == Token::Comma)
                .map(parse_expression)
                .collect::<Result<Vec<_>, _>>()
            {
                Ok(values) if !values.is_empty() => Attribute::AssumeAligned(values),
                _ => invalid_attribute(name, arguments),
            },
        ),
        "alloc_size" => Ok(
            match arguments
                .split(|token| token.value == Token::Comma)
                .map(parse_expression)
                .collect::<Result<Vec<_>, _>>()
            {
                Ok(values) if !values.is_empty() => Attribute::AllocSize(values),
                _ => invalid_attribute(name, arguments),
            },
        ),
        "alloc_align" => Ok(match parse_expression(arguments) {
            Ok(value) if !arguments.is_empty() => Attribute::AllocAlign(value),
            _ => invalid_attribute(name, arguments),
        }),
        "cleanup" => Ok(match (single_ident(), parse_expression(arguments)) {
            (Some(_), Ok(function)) => Attribute::Cleanup(function),
            _ => invalid_attribute(name, arguments),
        }),
        "counted_by" => Ok(single_ident()
            .map(Attribute::CountedBy)
            .unwrap_or_else(|| invalid_attribute(name, arguments))),
        "counted_by_or_null" | "sized_by" | "sized_by_or_null"
            if context.dialect().flavor().is_clang() =>
        {
            Ok(single_ident()
                .map(Attribute::BoundedBy)
                .unwrap_or_else(|| invalid_attribute(name, arguments)))
        }
        "weak" if arguments.is_empty() => Ok(Attribute::Weak),
        "used" if arguments.is_empty() => Ok(Attribute::Used),
        "retain" if arguments.is_empty() => Ok(Attribute::Retain),
        "noinline" if arguments.is_empty() => Ok(Attribute::NoInline),
        "always_inline" if arguments.is_empty() => Ok(Attribute::AlwaysInline),
        "noreturn" if arguments.is_empty() => Ok(Attribute::NoReturn),
        "constructor" => Ok(match arguments {
            [] => Attribute::Constructor(None),
            [single] => single
                .value
                .integer_value()
                .map(|value| Attribute::Constructor(Some(value)))
                .unwrap_or_else(|| invalid_attribute(name, arguments)),
            _ => invalid_attribute(name, arguments),
        }),
        "destructor" => Ok(match arguments {
            [] => Attribute::Destructor(None),
            [single] => single
                .value
                .integer_value()
                .map(|value| Attribute::Destructor(Some(value)))
                .unwrap_or_else(|| invalid_attribute(name, arguments)),
            _ => invalid_attribute(name, arguments),
        }),
        "malloc" if arguments.is_empty() => Ok(Attribute::Malloc {
            deallocator: None,
            argument: None,
        }),
        "malloc" => Ok(
            match arguments
                .split(|token| token.value == Token::Comma)
                .collect::<Vec<_>>()
                .as_slice()
            {
                [
                    function @ [
                        Span {
                            value: Token::Ident(_),
                            ..
                        },
                    ],
                    argument @ ..,
                ] if argument.len() <= 1 => {
                    match (
                        parse_expression(function),
                        argument
                            .first()
                            .map(|argument| parse_expression(argument))
                            .transpose(),
                    ) {
                        (Ok(function), Ok(argument)) => Attribute::Malloc {
                            deallocator: Some(function),
                            argument,
                        },
                        _ => invalid_attribute(name, arguments),
                    }
                }
                _ => invalid_attribute(name, arguments),
            },
        ),
        "returns_nonnull" if arguments.is_empty() => Ok(Attribute::ReturnsNonNull),
        "warn_unused_result" if arguments.is_empty() => Ok(Attribute::WarnUnusedResult),
        "sentinel" if arguments.is_empty() => Ok(Attribute::Sentinel(None)),
        "sentinel" => Ok(single_int()
            .map(|value| Attribute::Sentinel(Some(value)))
            .unwrap_or_else(|| invalid_attribute(name, arguments))),
        "cold" if arguments.is_empty() => Ok(Attribute::Cold),
        "flatten" if arguments.is_empty() => Ok(Attribute::Flatten),
        "hot" if arguments.is_empty() => Ok(Attribute::Hot),
        "leaf" if arguments.is_empty() => Ok(Attribute::Leaf),
        "noipa" if arguments.is_empty() => Ok(Attribute::NoIpa),
        "noclone" if arguments.is_empty() => Ok(Attribute::NoClone),
        "optimize" if !arguments.is_empty() => Ok(Attribute::Optimize(
            arguments.values().map(String::from).collect(),
        )),
        "naked" if arguments.is_empty() => Ok(Attribute::Naked),
        "interrupt" if arguments.is_empty() => Ok(Attribute::Interrupt),
        "no_split_stack" if arguments.is_empty() => Ok(Attribute::NoSplitStack),
        "returns_twice" if arguments.is_empty() => Ok(Attribute::ReturnsTwice),
        "cpu_dispatch" => Ok(Attribute::CpuDispatch(attribute_arguments(arguments))),
        "cpu_specific" => Ok(Attribute::CpuSpecific(attribute_arguments(arguments))),
        "target_clones" => Ok(Attribute::TargetClones(attribute_arguments(arguments))),
        "ifunc" => Ok(string_argument()
            .map(Attribute::Ifunc)
            .unwrap_or_else(|| invalid_attribute(name, arguments))),
        "dllimport" if arguments.is_empty() => Ok(Attribute::DllImport),
        "dllexport" if arguments.is_empty() => Ok(Attribute::DllExport),
        "weak_import" if arguments.is_empty() => Ok(Attribute::WeakImport),
        "tls_model" => Ok(string_argument()
            .map(Attribute::TlsModel)
            .unwrap_or_else(|| invalid_attribute(name, arguments))),
        "ms_struct" if arguments.is_empty() => Ok(Attribute::MsStruct),
        "swiftcall" => Err(format!("unsupported calling convention `{canonical_name}`")),
        "cdecl" | "stdcall" | "fastcall" | "vectorcall" | "regcall" | "thiscall" | "sseregparm"
        | "ms_abi" | "aarch64_vector_pcs" | "aarch64_sve_pcs" | "sysv_abi" | "preserve_most"
        | "preserve_all" | "preserve_none"
            if arguments.is_empty() =>
        {
            let convention = match canonical_name {
                "cdecl" => CallingConvention::Cdecl,
                "stdcall" => CallingConvention::Stdcall,
                "fastcall" => CallingConvention::Fastcall,
                "vectorcall" => CallingConvention::Vectorcall,
                "regcall" => CallingConvention::Regcall,
                "thiscall" => CallingConvention::Thiscall,
                "sseregparm" => CallingConvention::SseRegParm,
                "ms_abi" => CallingConvention::MsAbi,
                "aarch64_vector_pcs" => CallingConvention::Aarch64VectorPcs,
                "aarch64_sve_pcs" => CallingConvention::Aarch64SvePcs,
                "preserve_most" => CallingConvention::PreserveMost,
                "preserve_all" => CallingConvention::PreserveAll,
                "preserve_none" => CallingConvention::PreserveNone,
                _ => CallingConvention::SysVAbi,
            };
            Ok(Attribute::CallingConvention(convention))
        }
        "regparm" => Ok(match parse_expression(arguments) {
            Ok(value) => Attribute::CallingConvention(CallingConvention::RegParm(value)),
            Err(_) => invalid_attribute(name, arguments),
        }),
        "pcs" => Ok(match string_argument().as_deref() {
            Some("aapcs") => {
                Attribute::CallingConvention(CallingConvention::Pcs(PcsConvention::Aapcs))
            }
            Some("aapcs-vfp") => {
                Attribute::CallingConvention(CallingConvention::Pcs(PcsConvention::AapcsVfp))
            }
            _ => invalid_attribute(name, arguments),
        }),
        "nomips16" if arguments.is_empty() => Ok(Attribute::NoMips16),
        "availability" => Ok(Attribute::Availability(attribute_arguments(arguments))),
        "ext_vector_type" => Ok(match parse_expression(arguments) {
            Ok(value) => Attribute::ExtVectorType(value),
            Err(_) => invalid_attribute(name, arguments),
        }),
        "neon_vector_type" | "neon_polyvector_type" => Ok(match parse_expression(arguments) {
            Ok(value) => Attribute::NeonVectorType(value),
            Err(_) => invalid_attribute(name, arguments),
        }),
        "arm_sve_vector_bits" if context.dialect().flavor() == CompilerFlavor::Gcc => {
            Ok(match parse_expression(arguments) {
                Ok(value) => Attribute::ArmSveVectorBits(value),
                Err(_) => invalid_attribute(name, arguments),
            })
        }
        "scalar_storage_order" => Ok(string_argument()
            .and_then(|order| storage_order(&order))
            .map(Attribute::ScalarStorageOrder)
            .unwrap_or_else(|| invalid_attribute(name, arguments))),
        "transparent_union" if arguments.is_empty() => Ok(Attribute::TransparentUnion),
        "format" => Ok(Attribute::Format(attribute_arguments(arguments))),
        "format_arg" => Ok(Attribute::FormatArg(attribute_arguments(arguments))),
        "gcc_struct" if arguments.is_empty() => Ok(Attribute::GccStruct),
        "common" if arguments.is_empty() => Ok(Attribute::Common),
        "nocommon" if arguments.is_empty() => Ok(Attribute::NoCommon),
        "pure" if arguments.is_empty() => Ok(Attribute::Pure),
        "const" if arguments.is_empty() => Ok(Attribute::Const),
        "may_alias" if arguments.is_empty() => Ok(Attribute::MayAlias),
        "deprecated" if arguments.is_empty() => Ok(Attribute::Deprecated(None)),
        "deprecated" => Ok(string_argument()
            .map(|value| Attribute::Deprecated(Some(value)))
            .unwrap_or_else(|| invalid_attribute(name, arguments))),
        "nodiscard" if arguments.is_empty() => Ok(Attribute::NoDiscard(None)),
        "nodiscard" => Ok(string_argument()
            .map(|value| Attribute::NoDiscard(Some(value)))
            .unwrap_or_else(|| invalid_attribute(name, arguments))),
        "maybe_unused" | "unused" if arguments.is_empty() => Ok(Attribute::MaybeUnused),
        "fallthrough" if arguments.is_empty() => Ok(Attribute::Fallthrough),
        "uninitialized" if arguments.is_empty() => Ok(Attribute::Uninitialized),
        _ if attribute_support::is_modeled(canonical_name) => {
            Ok(invalid_attribute(name, arguments))
        }
        _ => Ok(unknown_attribute(name, arguments)),
    }
}

pub(super) fn invalid_attribute(name: &str, arguments: &[Span<Token>]) -> Attribute {
    Attribute::Invalid {
        name: name.into(),
        arguments: arguments.values().map(String::from).collect(),
    }
}

fn is_single_argument(arguments: &[Span<Token>]) -> bool {
    let mut depth = 0usize;
    for token in arguments {
        match token.value {
            Token::LParen | Token::LBracket | Token::LBrace => depth += 1,
            Token::RParen | Token::RBracket | Token::RBrace => depth = depth.saturating_sub(1),
            Token::Comma if depth == 0 => return false,
            _ => {}
        }
    }
    !arguments.is_empty()
}

pub(super) fn attribute_arguments(arguments: &[Span<Token>]) -> Vec<String> {
    arguments
        .split(|token| token.value == Token::Comma)
        .map(|tokens| {
            tokens
                .values()
                .map(String::from)
                .collect::<Vec<_>>()
                .join(" ")
        })
        .collect()
}

fn integer_argument(value: i64, arguments: &[Span<Token>]) -> Expr {
    Box::new(Span::cover(
        ExprKind::IntegerLiteral(const_expr::IntegerLiteral::decimal(value)),
        arguments,
    ))
}

fn parse_attribute_expression(
    arguments: &[Span<Token>],
    context: ParseContext<'_>,
) -> Result<Expr, String> {
    const_expr::Parser::parse_expression(arguments, context).map_err(|error| error.to_string())
}

fn sme_keyword(token: Option<&Token>, context: ParseContext<'_>) -> Option<SmeKind> {
    if context.dialect().target().family != TargetFamily::AArch64 {
        return None;
    }
    let Token::Ident(name) = token? else {
        return None;
    };
    sme_kind(name.strip_prefix("__arm_")?)
}

fn sme_kind(name: &str) -> Option<SmeKind> {
    Some(match name {
        "streaming" => SmeKind::Streaming,
        "streaming_compatible" => SmeKind::StreamingCompatible,
        "locally_streaming" => SmeKind::LocallyStreaming,
        "new" => SmeKind::New,
        "in" => SmeKind::In,
        "out" => SmeKind::Out,
        "inout" => SmeKind::InOut,
        "preserves" => SmeKind::Preserves,
        _ => return None,
    })
}

fn sme_attribute(kind: SmeKind, arguments: &[Span<Token>]) -> Attribute {
    let takes_states = matches!(
        kind,
        SmeKind::New | SmeKind::In | SmeKind::Out | SmeKind::InOut | SmeKind::Preserves
    );
    let states: Option<Vec<String>> = arguments
        .split(|token| token.value == Token::Comma)
        .filter(|group| !group.is_empty())
        .map(|group| {
            let pieces: Option<Vec<&str>> = group
                .iter()
                .map(|piece| string_literal_content(&piece.value))
                .collect();
            pieces
                .map(|pieces| pieces.concat())
                .filter(|state| matches!(state.as_str(), "za" | "zt0"))
        })
        .collect();
    match states {
        Some(states) if takes_states != states.is_empty() => {
            Attribute::Sme(SmeAttribute { kind, states })
        }
        _ => invalid_attribute(
            match kind {
                SmeKind::Streaming => "__arm_streaming",
                SmeKind::StreamingCompatible => "__arm_streaming_compatible",
                SmeKind::LocallyStreaming => "__arm_locally_streaming",
                SmeKind::New => "__arm_new",
                SmeKind::In => "__arm_in",
                SmeKind::Out => "__arm_out",
                SmeKind::InOut => "__arm_inout",
                SmeKind::Preserves => "__arm_preserves",
            },
            arguments,
        ),
    }
}

fn keyword_calling_convention(token: Option<&Token>) -> Option<CallingConvention> {
    let Token::Ident(name) = token? else {
        return None;
    };
    Some(match name.as_str() {
        "__cdecl" | "_cdecl" => CallingConvention::Cdecl,
        "__stdcall" | "_stdcall" => CallingConvention::Stdcall,
        "__fastcall" | "_fastcall" => CallingConvention::Fastcall,
        "__vectorcall" => CallingConvention::Vectorcall,
        "__regcall" => CallingConvention::Regcall,
        "__thiscall" | "_thiscall" => CallingConvention::Thiscall,
        _ => return None,
    })
}

fn unwrapped_attribute_name(name: &str) -> &str {
    name.strip_prefix("__")
        .and_then(|name| name.strip_suffix("__"))
        .unwrap_or(name)
}

fn c23_attribute_name(name: &str) -> Option<&str> {
    let (namespace, local) = name.split_once("::").unwrap_or(("", name));
    let local = unwrapped_attribute_name(local);
    match (unwrapped_attribute_name(namespace), local) {
        ("", "deprecated" | "nodiscard" | "maybe_unused" | "noreturn" | "fallthrough") => {
            Some(local)
        }
        ("", "_Noreturn") => Some("noreturn"),
        ("gnu" | "clang", _) => Some(local),
        ("msvc", "noinline") => Some("noinline"),
        ("msvc", "forceinline") => Some("always_inline"),
        _ => None,
    }
}

fn gnu_registered(name: &str, context: ParseContext<'_>) -> bool {
    attribute_support::gnu_registered(name, context.dialect().flavor(), context.dialect().target())
}

fn declspec_registered(name: &str, context: ParseContext<'_>) -> bool {
    attribute_support::declspec_registered(
        name,
        context.dialect().flavor(),
        context.dialect().target(),
    )
}

fn c23_registered(name: &str, context: ParseContext<'_>) -> bool {
    !name.contains("::")
        || attribute_support::spelling_registered(
            name,
            context.dialect().flavor(),
            context.dialect().target(),
        )
}

fn parse_attribute_spelling(
    spelling: &str,
    canonical: &str,
    arguments: &[Span<Token>],
    biggest_alignment: i64,
    context: ParseContext<'_>,
) -> Result<Attribute, String> {
    Ok(
        match parse_attribute(canonical, arguments, biggest_alignment, context)? {
            Attribute::Invalid { .. } => invalid_attribute(spelling, arguments),
            Attribute::Unknown { .. } => unknown_attribute(spelling, arguments),
            attribute => attribute,
        },
    )
}

fn unknown_attribute(name: &str, arguments: &[Span<Token>]) -> Attribute {
    Attribute::Unknown {
        name: name.into(),
        arguments: arguments.values().map(String::from).collect(),
    }
}
