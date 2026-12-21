use crate::ast::{FileId, Loc, Span};
use crate::charset::Charset;
use crate::const_expr::MicrosoftIntegerSuffix;
use crate::files::raw_byte_for_char;
use crate::standard_features::{MicrosoftIntegerLiterals, StandardFeatures};
use std::rc::Rc;

// a numeric escape or a raw source byte names a code unit directly; anything
// else names a character that the execution encoding still has to encode
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(crate) enum SourceUnit {
    Character(u32),
    CodeUnit(u32),
    Escape(NumericEscape),
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(crate) enum EscapeRadix {
    Octal,
    Hex,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(crate) struct NumericEscape {
    pub value: u32,
    pub radix: EscapeRadix,
    pub exceeds_u32: bool,
}

impl NumericEscape {
    pub(crate) fn fits(self, width: u32) -> bool {
        !self.exceeds_u32 && (width >= 32 || self.value >> width == 0)
    }
}

impl SourceUnit {
    pub(crate) fn value(self) -> u32 {
        match self {
            Self::Character(value) | Self::CodeUnit(value) => value,
            Self::Escape(escape) => escape.value,
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub enum Keyword {
    Bool,
    BFloat16,
    Char,
    Double,
    Float,
    Float16,
    Fp16,
    Float32,
    Float64,
    Float32x,
    Float64x,
    Float128,
    Float128Ext,
    Float80,
    Decimal32,
    Decimal64,
    Decimal64x,
    Decimal128,
    Int,
    Long,
    Return,
    Short,
    Signed,
    Typedef,
    Unsigned,
    Void,
    Complex,
    Struct,
    Union,
    Enum,
    Const,
    Volatile,
    Restrict,
    Atomic,
    Extern,
    Static,
    Auto,
    Register,
    Inline,
    ForceInline,
    Unaligned,
    Ptr32,
    Ptr64,
    Sptr,
    Uptr,
    SegFs,
    SegGs,
    Nonnull,
    Nullable,
    NullUnspecified,
    NullableResult,
    Int128,
    Int64,
    Noreturn,
    ThreadLocal,
    Block,
    BitInt,
    Accum,
    Fract,
    Saturated,
    Typeof,
    TypeofUnqual,
    Constexpr,
    Imaginary,
    If,
    Else,
    While,
    Do,
    For,
    Switch,
    Case,
    Default,
    Break,
    Continue,
    Goto,
    StaticAssert,
    SehTry,
    SehExcept,
    SehFinally,
    SehLeave,
    Defer,
}

impl Keyword {
    pub fn is_storage_class_or_specifier(self) -> bool {
        matches!(
            self,
            Keyword::Typedef
                | Keyword::Extern
                | Keyword::Static
                | Keyword::Auto
                | Keyword::Register
                | Keyword::ThreadLocal
                | Keyword::Block
                | Keyword::Inline
                | Keyword::ForceInline
                | Keyword::Noreturn
                | Keyword::Constexpr
        )
    }
}

impl From<Keyword> for &'static str {
    fn from(keyword: Keyword) -> Self {
        match keyword {
            Keyword::Bool => "_Bool",
            Keyword::BFloat16 => "__bf16",
            Keyword::Char => "char",
            Keyword::Double => "double",
            Keyword::Float => "float",
            Keyword::Float16 => "_Float16",
            Keyword::Fp16 => "__fp16",
            Keyword::Float32 => "_Float32",
            Keyword::Float64 => "_Float64",
            Keyword::Float32x => "_Float32x",
            Keyword::Float64x => "_Float64x",
            Keyword::Float128 => "_Float128",
            Keyword::Float128Ext => "__float128",
            Keyword::Float80 => "__float80",
            Keyword::Decimal32 => "_Decimal32",
            Keyword::Decimal64 => "_Decimal64",
            Keyword::Decimal64x => "_Decimal64x",
            Keyword::Decimal128 => "_Decimal128",
            Keyword::Int => "int",
            Keyword::Long => "long",
            Keyword::Return => "return",
            Keyword::Short => "short",
            Keyword::Signed => "signed",
            Keyword::Typedef => "typedef",
            Keyword::Unsigned => "unsigned",
            Keyword::Void => "void",
            Keyword::Complex => "_Complex",
            Keyword::Struct => "struct",
            Keyword::Union => "union",
            Keyword::Enum => "enum",
            Keyword::Const => "const",
            Keyword::Volatile => "volatile",
            Keyword::Restrict => "restrict",
            Keyword::Atomic => "_Atomic",
            Keyword::Extern => "extern",
            Keyword::Static => "static",
            Keyword::Auto => "auto",
            Keyword::Register => "register",
            Keyword::Inline => "inline",
            Keyword::ForceInline => "__forceinline",
            Keyword::Unaligned => "__unaligned",
            Keyword::Ptr32 => "__ptr32",
            Keyword::Ptr64 => "__ptr64",
            Keyword::Sptr => "__sptr",
            Keyword::Uptr => "__uptr",
            Keyword::SegFs => "__seg_fs",
            Keyword::SegGs => "__seg_gs",
            Keyword::Nonnull => "_Nonnull",
            Keyword::Nullable => "_Nullable",
            Keyword::NullUnspecified => "_Null_unspecified",
            Keyword::NullableResult => "_Nullable_result",
            Keyword::Int128 => "__int128",
            Keyword::Int64 => "__int64",
            Keyword::Noreturn => "_Noreturn",
            Keyword::ThreadLocal => "_Thread_local",
            Keyword::Block => "__block",
            Keyword::BitInt => "_BitInt",
            Keyword::Accum => "_Accum",
            Keyword::Fract => "_Fract",
            Keyword::Saturated => "_Sat",
            Keyword::Typeof => "typeof",
            Keyword::TypeofUnqual => "typeof_unqual",
            Keyword::Constexpr => "constexpr",
            Keyword::Imaginary => "_Imaginary",
            Keyword::If => "if",
            Keyword::Else => "else",
            Keyword::While => "while",
            Keyword::Do => "do",
            Keyword::For => "for",
            Keyword::Switch => "switch",
            Keyword::Case => "case",
            Keyword::Default => "default",
            Keyword::Break => "break",
            Keyword::Continue => "continue",
            Keyword::Goto => "goto",
            Keyword::StaticAssert => "_Static_assert",
            Keyword::SehTry => "__try",
            Keyword::SehExcept => "__except",
            Keyword::SehFinally => "__finally",
            Keyword::SehLeave => "__leave",
            Keyword::Defer => "_Defer",
        }
    }
}

#[derive(Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct TokenText(Rc<str>);

impl TokenText {
    pub fn as_str(&self) -> &str {
        &self.0
    }
}

impl std::ops::Deref for TokenText {
    type Target = str;

    fn deref(&self) -> &str {
        &self.0
    }
}

impl std::fmt::Debug for TokenText {
    fn fmt(&self, formatter: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        std::fmt::Debug::fmt(&*self.0, formatter)
    }
}

impl std::fmt::Display for TokenText {
    fn fmt(&self, formatter: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        formatter.write_str(&self.0)
    }
}

impl From<String> for TokenText {
    fn from(text: String) -> Self {
        Self(text.into())
    }
}

impl From<&str> for TokenText {
    fn from(text: &str) -> Self {
        Self(text.into())
    }
}

impl From<TokenText> for String {
    fn from(text: TokenText) -> Self {
        text.0.to_string()
    }
}

impl PartialEq<str> for TokenText {
    fn eq(&self, other: &str) -> bool {
        &*self.0 == other
    }
}

impl PartialEq<&str> for TokenText {
    fn eq(&self, other: &&str) -> bool {
        &*self.0 == *other
    }
}

impl PartialEq<String> for TokenText {
    fn eq(&self, other: &String) -> bool {
        *self.0 == **other
    }
}

impl PartialEq<TokenText> for String {
    fn eq(&self, other: &TokenText) -> bool {
        **self == *other.0
    }
}

#[derive(Debug, Clone, PartialEq, Eq, Hash)]
pub enum Token {
    Keyword(Keyword),
    Sizeof,
    Alignof,
    GnuAlignof,
    Countof,
    Maxof,
    Minof,
    Ident(TokenText),
    IntLit(TokenText),
    FloatLit(TokenText),
    CharLit(TokenText, Rc<[u32]>),
    Utf8CharLit(TokenText, Rc<[u32]>),
    Utf16CharLit(TokenText, Rc<[u32]>),
    Utf32CharLit(TokenText, Rc<[u32]>),
    WideCharLit(TokenText, Rc<[u32]>),
    StringLit(TokenText),
    Utf8StringLit(TokenText),
    Utf16StringLit(TokenText),
    Utf32StringLit(TokenText),
    WideStringLit(TokenText),
    Comment(TokenText),
    Newline,
    LParen,
    RParen,
    LBrace,
    RBrace,
    LBracket,
    RBracket,
    Colon,
    ColonColon,
    Comma,
    Hash,
    HashHash,
    Star,
    Ellipsis,
    Semi,
    Equal,
    Dot,
    Plus,
    Minus,
    Slash,
    Percent,
    Bang,
    Tilde,
    Less,
    Greater,
    LessEqual,
    GreaterEqual,
    EqualEqual,
    NotEqual,
    Amp,
    Caret,
    Pipe,
    AndAnd,
    OrOr,
    ShiftLeft,
    ShiftRight,
    Question,
    Arrow,
    PlusPlus,
    MinusMinus,
    PlusEqual,
    MinusEqual,
    StarEqual,
    SlashEqual,
    PercentEqual,
    AmpEqual,
    PipeEqual,
    CaretEqual,
    ShiftLeftEqual,
    ShiftRightEqual,
}

impl Token {
    pub(crate) fn is_dollar_identifier(&self) -> bool {
        matches!(self, Self::Ident(name) if name.contains('$'))
    }

    pub fn integer_value_i128(&self) -> Option<i128> {
        let Token::IntLit(spelling) = self else {
            return None;
        };
        if Lexer::is_imaginary_integer(spelling) {
            return None;
        }
        let digits = crate::const_expr::integer_digits(spelling).replace('\'', "");
        let (radix, digits) = crate::const_expr::integer_radix(&digits);
        u128::from_str_radix(digits, radix)
            .ok()
            .and_then(|value| i128::try_from(value).ok())
    }

    pub fn integer_value(&self) -> Option<i64> {
        let Token::IntLit(spelling) = self else {
            return None;
        };
        if Lexer::is_imaginary_integer(spelling) {
            return None;
        }
        let digits = crate::const_expr::integer_digits(spelling).replace('\'', "");
        let (radix, digits) = crate::const_expr::integer_radix(&digits);
        u64::from_str_radix(digits, radix)
            .ok()
            .map(|value| value as i64)
    }

    pub fn float_value_bf16(&self) -> Option<u16> {
        self.apfloat_bits::<rustc_apfloat::ieee::BFloat>()
            .map(|bits| bits as u16)
    }

    pub fn float_value_f16(&self) -> Option<u16> {
        self.apfloat_bits::<rustc_apfloat::ieee::Half>()
            .map(|bits| bits as u16)
    }

    pub fn float_value_f32(&self) -> Option<f32> {
        self.apfloat_bits::<rustc_apfloat::ieee::Single>()
            .map(|bits| f32::from_bits(bits as u32))
    }

    pub fn float_value_f64(&self) -> Option<f64> {
        self.apfloat_bits::<rustc_apfloat::ieee::Double>()
            .map(|bits| f64::from_bits(bits as u64))
    }

    pub fn float_value_f80(&self) -> Option<u128> {
        self.apfloat_bits::<rustc_apfloat::ieee::X87DoubleExtended>()
    }

    pub fn float_value_f128(&self) -> Option<u128> {
        self.apfloat_bits::<rustc_apfloat::ieee::Quad>()
    }

    fn apfloat_bits<F: rustc_apfloat::Float>(&self) -> Option<u128> {
        let Token::FloatLit(spelling) = self else {
            return None;
        };
        F::from_str_r(spelling, rustc_apfloat::Round::NearestTiesToEven)
            .ok()
            .map(|parsed| parsed.value.to_bits())
    }
}

impl std::fmt::Display for Token {
    fn fmt(&self, formatter: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        formatter.write_str(&String::from(self))
    }
}

impl From<&Token> for String {
    fn from(token: &Token) -> Self {
        match token {
            Token::Sizeof => "sizeof".into(),
            Token::Alignof => "_Alignof".into(),
            Token::GnuAlignof => "__alignof__".into(),
            Token::Countof => "_Countof".into(),
            Token::Maxof => "_Maxof".into(),
            Token::Minof => "_Minof".into(),
            Token::Keyword(keyword) => <&str>::from(*keyword).into(),
            Token::Ident(name) => name.to_string(),
            Token::IntLit(value) => value.to_string(),
            Token::FloatLit(value) => value.to_string(),
            Token::CharLit(value, _) => format!("'{value}'"),
            Token::Utf8CharLit(value, _) => format!("u8'{value}'"),
            Token::Utf16CharLit(value, _) => format!("u'{value}'"),
            Token::Utf32CharLit(value, _) => format!("U'{value}'"),
            Token::WideCharLit(value, _) => format!("L'{value}'"),
            Token::StringLit(value) => format!("\"{value}\""),
            Token::Utf8StringLit(value) => format!("u8\"{value}\""),
            Token::Utf16StringLit(value) => format!("u\"{value}\""),
            Token::Utf32StringLit(value) => format!("U\"{value}\""),
            Token::WideStringLit(value) => format!("L\"{value}\""),
            Token::Comment(text) => text.to_string(),
            Token::Newline => "\n".into(),
            Token::LParen => "(".into(),
            Token::RParen => ")".into(),
            Token::LBrace => "{".into(),
            Token::RBrace => "}".into(),
            Token::LBracket => "[".into(),
            Token::RBracket => "]".into(),
            Token::Colon => ":".into(),
            Token::ColonColon => "::".into(),
            Token::Comma => ",".into(),
            Token::Hash => "#".into(),
            Token::HashHash => "##".into(),
            Token::Star => "*".into(),
            Token::Ellipsis => "...".into(),
            Token::Semi => ";".into(),
            Token::Equal => "=".into(),
            Token::Dot => ".".into(),
            Token::Plus => "+".into(),
            Token::Minus => "-".into(),
            Token::Slash => "/".into(),
            Token::Percent => "%".into(),
            Token::Bang => "!".into(),
            Token::Tilde => "~".into(),
            Token::Less => "<".into(),
            Token::Greater => ">".into(),
            Token::LessEqual => "<=".into(),
            Token::GreaterEqual => ">=".into(),
            Token::EqualEqual => "==".into(),
            Token::NotEqual => "!=".into(),
            Token::Amp => "&".into(),
            Token::Caret => "^".into(),
            Token::Pipe => "|".into(),
            Token::AndAnd => "&&".into(),
            Token::OrOr => "||".into(),
            Token::ShiftLeft => "<<".into(),
            Token::ShiftRight => ">>".into(),
            Token::Question => "?".into(),
            Token::Arrow => "->".into(),
            Token::PlusPlus => "++".into(),
            Token::MinusMinus => "--".into(),
            Token::PlusEqual => "+=".into(),
            Token::MinusEqual => "-=".into(),
            Token::StarEqual => "*=".into(),
            Token::SlashEqual => "/=".into(),
            Token::PercentEqual => "%=".into(),
            Token::AmpEqual => "&=".into(),
            Token::PipeEqual => "|=".into(),
            Token::CaretEqual => "^=".into(),
            Token::ShiftLeftEqual => "<<=".into(),
            Token::ShiftRightEqual => ">>=".into(),
        }
    }
}

const MULTI_CHAR_OPS: &[(&str, Token)] = &[
    ("<<=", Token::ShiftLeftEqual),
    (">>=", Token::ShiftRightEqual),
    ("...", Token::Ellipsis),
    ("<=", Token::LessEqual),
    (">=", Token::GreaterEqual),
    ("==", Token::EqualEqual),
    ("!=", Token::NotEqual),
    ("&&", Token::AndAnd),
    ("||", Token::OrOr),
    ("<<", Token::ShiftLeft),
    (">>", Token::ShiftRight),
    ("->", Token::Arrow),
    ("++", Token::PlusPlus),
    ("--", Token::MinusMinus),
    ("+=", Token::PlusEqual),
    ("-=", Token::MinusEqual),
    ("*=", Token::StarEqual),
    ("/=", Token::SlashEqual),
    ("%=", Token::PercentEqual),
    ("&=", Token::AmpEqual),
    ("|=", Token::PipeEqual),
    ("^=", Token::CaretEqual),
    ("##", Token::HashHash),
];

const DIGRAPHS: &[(&str, Token)] = &[
    ("%:%:", Token::HashHash),
    ("%:", Token::Hash),
    ("<:", Token::LBracket),
    (":>", Token::RBracket),
    ("<%", Token::LBrace),
    ("%>", Token::RBrace),
];

pub fn token_spelling(token: &Span<Token>) -> String {
    token
        .digraph
        .then(|| {
            DIGRAPHS
                .iter()
                .find(|(_, digraph)| *digraph == token.value)
                .map(|(spelling, _)| (*spelling).to_owned())
        })
        .flatten()
        .unwrap_or_else(|| String::from(&token.value))
}

const SINGLE_CHAR_OPS: &[(char, Token)] = &[
    ('(', Token::LParen),
    (')', Token::RParen),
    ('{', Token::LBrace),
    ('}', Token::RBrace),
    ('[', Token::LBracket),
    (']', Token::RBracket),
    (':', Token::Colon),
    (',', Token::Comma),
    ('#', Token::Hash),
    ('*', Token::Star),
    (';', Token::Semi),
    ('=', Token::Equal),
    ('.', Token::Dot),
    ('+', Token::Plus),
    ('-', Token::Minus),
    ('/', Token::Slash),
    ('%', Token::Percent),
    ('!', Token::Bang),
    ('~', Token::Tilde),
    ('<', Token::Less),
    ('>', Token::Greater),
    ('&', Token::Amp),
    ('^', Token::Caret),
    ('|', Token::Pipe),
    ('?', Token::Question),
];

pub trait TokenSpanExt {
    fn value_at(&self, index: usize) -> Option<&Token>;
    fn value_owned(&self, index: usize) -> Option<Token> {
        self.value_at(index).cloned()
    }
    fn values(&self) -> impl Iterator<Item = &Token>;
    fn scope_len_at(&self, index: usize) -> Option<usize> {
        match (self.value_at(index), self.value_at(index + 1)) {
            (Some(Token::ColonColon), _) => Some(1),
            (Some(Token::Colon), Some(Token::Colon)) => Some(2),
            _ => None,
        }
    }
    fn contains_value(&self, token: &Token) -> bool {
        self.values().any(|value| value == token)
    }
    fn as_tokens(&self) -> Vec<Token> {
        self.values().cloned().collect()
    }
}

impl TokenSpanExt for [Span<Token>] {
    fn value_at(&self, index: usize) -> Option<&Token> {
        self.get(index).map(|span| &span.value)
    }

    fn values(&self) -> impl Iterator<Item = &Token> {
        self.iter().map(|span| &span.value)
    }
}

#[derive(Debug, Clone)]
pub struct LineToken {
    pub token: Span<Token>,
    pub at_line_start: bool,
}

enum LexerSource<'a> {
    Ascii {
        text: std::borrow::Cow<'a, str>,
        start_offset: usize,
        splices: Vec<(usize, usize)>,
    },
    Decoded {
        chars: Vec<char>,
        byte_offsets: Vec<usize>,
        byte_ends: Vec<usize>,
    },
}

impl LexerSource<'_> {
    fn len(&self) -> usize {
        match self {
            Self::Ascii { text, .. } => text.len(),
            Self::Decoded { chars, .. } => chars.len(),
        }
    }

    fn ascii_byte_offset(start_offset: usize, splices: &[(usize, usize)], index: usize) -> usize {
        if splices.is_empty() {
            return start_offset + index;
        }
        let removed = match splices.binary_search_by_key(&index, |&(pos, _)| pos) {
            Ok(i) => splices[i].1,
            Err(0) => 0,
            Err(i) => splices[i - 1].1,
        };
        start_offset + index + removed
    }

    fn byte_offset(&self, index: usize) -> usize {
        match self {
            Self::Ascii {
                start_offset,
                splices,
                ..
            } => Self::ascii_byte_offset(*start_offset, splices, index),
            Self::Decoded { byte_offsets, .. } => byte_offsets[index],
        }
    }

    fn byte_end(&self, index: usize) -> usize {
        match self {
            Self::Ascii {
                start_offset,
                splices,
                ..
            } => Self::ascii_byte_offset(*start_offset, splices, index) + 1,
            Self::Decoded { byte_ends, .. } => byte_ends[index],
        }
    }

    fn char_at(&self, index: usize) -> Option<char> {
        match self {
            Self::Ascii { text, .. } => text.as_bytes().get(index).map(|&b| char::from(b)),
            Self::Decoded { chars, .. } => chars.get(index).copied(),
        }
    }

    fn char_at_unchecked_or_nul(&self, index: usize) -> char {
        self.char_at(index).unwrap_or('\0')
    }

    fn slice_token_text(&self, start: usize, end: usize) -> TokenText {
        match self {
            Self::Ascii { text, .. } => TokenText::from(&text[start..end]),
            Self::Decoded { chars, .. } => chars[start..end].iter().collect::<String>().into(),
        }
    }

    fn slice_cow(&self, start: usize, end: usize) -> std::borrow::Cow<'_, str> {
        match self {
            Self::Ascii { text, .. } => std::borrow::Cow::Borrowed(&text[start..end]),
            Self::Decoded { chars, .. } => {
                std::borrow::Cow::Owned(chars[start..end].iter().collect())
            }
        }
    }

    fn slice_string(&self, start: usize, end: usize) -> String {
        match self {
            Self::Ascii { text, .. } => text[start..end].to_owned(),
            Self::Decoded { chars, .. } => chars[start..end].iter().collect(),
        }
    }

    fn slice_eq(&self, a: usize, b: usize, len: usize) -> bool {
        match self {
            Self::Ascii { text, .. } => {
                let bytes = text.as_bytes();
                bytes.get(a..a + len) == bytes.get(b..b + len)
            }
            Self::Decoded { chars, .. } => chars.get(a..a + len) == chars.get(b..b + len),
        }
    }

    fn decode_escapes(&self, start: usize, end: usize) -> Vec<u32> {
        match self {
            Self::Ascii { text, .. } => {
                let bytes = &text.as_bytes()[start..end];
                if bytes.len() <= 16 {
                    let mut buf = ['\0'; 16];
                    for (slot, &b) in buf.iter_mut().zip(bytes) {
                        *slot = char::from(b);
                    }
                    Lexer::decode_escapes(&buf[..bytes.len()], 0, bytes.len())
                } else {
                    let chars: Vec<char> = bytes.iter().map(|&b| char::from(b)).collect();
                    Lexer::decode_escapes(&chars, 0, chars.len())
                }
            }
            Self::Decoded { chars, .. } => Lexer::decode_escapes(chars, start, end),
        }
    }

    fn is_all_ascii(&self) -> bool {
        match self {
            Self::Ascii { .. } => true,
            Self::Decoded { chars, .. } => chars.iter().all(char::is_ascii),
        }
    }
}

pub struct Lexer<'a> {
    file: FileId,
    base_offset: usize,
    source: LexerSource<'a>,
    pos: usize,
    mark: usize,
    line_starts: Option<Vec<bool>>,
    at_line_start: bool,
    space_before: bool,
    tokens: Vec<Span<Token>>,
    features: StandardFeatures,
}

impl<'a> Lexer<'a> {
    pub fn decoding(mut self, charset: Charset) -> Self {
        if matches!(charset, Charset::Utf8)
            || (matches!(charset, Charset::CodePage(_)) && self.source.is_all_ascii())
        {
            return self;
        }
        let (old_chars, old_offsets, old_ends) = match self.source {
            LexerSource::Ascii {
                text,
                start_offset,
                splices,
            } => {
                let len = text.len();
                let mut chars = Vec::with_capacity(len);
                let mut offsets = Vec::with_capacity(len + 1);
                let mut ends = Vec::with_capacity(len);
                for (index, &b) in text.as_bytes().iter().enumerate() {
                    let off = LexerSource::ascii_byte_offset(start_offset, &splices, index);
                    chars.push(char::from(b));
                    offsets.push(off);
                    ends.push(off + 1);
                }
                offsets.push(LexerSource::ascii_byte_offset(start_offset, &splices, len));
                (chars, offsets, ends)
            }
            LexerSource::Decoded {
                chars,
                byte_offsets,
                byte_ends,
            } => (chars, byte_offsets, byte_ends),
        };
        let mut chars = Vec::with_capacity(old_chars.len());
        let mut byte_offsets = Vec::with_capacity(old_offsets.len());
        let mut byte_ends = Vec::with_capacity(old_ends.len());
        for (index, &c) in old_chars.iter().enumerate() {
            let decoded = source_bytes(c)
                .into_iter()
                .map(|byte| charset.decode_byte(byte));
            for decoded in decoded {
                chars.push(decoded);
                byte_offsets.push(old_offsets[index]);
                byte_ends.push(old_ends[index]);
            }
        }
        byte_offsets.extend(old_offsets.last().copied());
        self.source = LexerSource::Decoded {
            chars,
            byte_offsets,
            byte_ends,
        };
        self
    }

    pub fn new(file: FileId, src: &'a str, features: StandardFeatures) -> Self {
        Self::with_offset(file, src, 0, features)
    }

    pub fn with_offset(
        file: FileId,
        src: &'a str,
        base_offset: usize,
        features: StandardFeatures,
    ) -> Self {
        let source = try_build_ascii_source(src, features).unwrap_or_else(|| {
            let mut chars = Vec::with_capacity(src.len());
            let mut byte_offsets = Vec::with_capacity(src.len() + 1);
            let mut byte_ends = Vec::with_capacity(src.len());
            let mut byte = if src.starts_with('\u{feff}') {
                '\u{feff}'.len_utf8()
            } else {
                0
            };
            while let Some((c, len)) = source_char(src, byte, features.trigraphs) {
                let splice_len = match c {
                    '\\' => splice_len(&src[byte + len..], features.whitespace_line_splice),
                    _ => 0,
                };
                if splice_len == 0 {
                    chars.push(c);
                    byte_offsets.push(byte);
                    byte_ends.push(byte + len);
                }
                byte += len + splice_len;
            }
            byte_offsets.push(src.len());
            LexerSource::Decoded {
                chars,
                byte_offsets,
                byte_ends,
            }
        });
        Self {
            file,
            base_offset,
            source,
            pos: 0,
            mark: 0,
            line_starts: None,
            at_line_start: true,
            space_before: false,
            tokens: Vec::new(),
            features,
        }
    }

    pub fn tokenize_lines(mut self) -> Vec<LineToken> {
        self.line_starts = Some(Vec::new());
        let starts = self.run();
        let tokens = std::mem::take(&mut self.tokens);
        tokens
            .into_iter()
            .zip(starts)
            .map(|(token, at_line_start)| LineToken {
                token,
                at_line_start,
            })
            .collect()
    }

    fn byte_of(&self, char_index: usize) -> usize {
        self.base_offset + self.source.byte_offset(char_index)
    }

    fn char_at(&self, index: usize) -> Option<char> {
        self.source.char_at(index)
    }

    fn peek(&self) -> Option<char> {
        self.peek_at(0)
    }

    fn peek_at(&self, offset: usize) -> Option<char> {
        self.char_at(self.pos + offset)
    }

    fn peek_str(&self, s: &str) -> bool {
        match &self.source {
            LexerSource::Ascii { text, .. } => text
                .as_bytes()
                .get(self.pos..)
                .is_some_and(|rest| rest.starts_with(s.as_bytes())),
            LexerSource::Decoded { chars, .. } => s
                .chars()
                .enumerate()
                .all(|(offset, c)| chars.get(self.pos + offset).copied() == Some(c)),
        }
    }

    fn try_consume(&mut self, s: &str) -> bool {
        if self.peek_str(s) {
            self.pos += match &self.source {
                LexerSource::Ascii { .. } => s.len(),
                LexerSource::Decoded { .. } => s.chars().count(),
            };
            true
        } else {
            false
        }
    }

    fn try_consume_digraph(&mut self) -> Option<Token> {
        if !self.features.digraphs {
            return None;
        }
        DIGRAPHS
            .iter()
            .find(|(digraph, _)| self.try_consume(digraph))
            .map(|(_, token)| token.clone())
    }

    fn try_consume_op(&mut self) -> Option<Token> {
        let first = self.peek()?;
        if self.features.scope_token && first == ':' && self.try_consume("::") {
            return Some(Token::ColonColon);
        }
        for (op, token) in MULTI_CHAR_OPS {
            if op.starts_with(first) && self.try_consume(op) {
                return Some(token.clone());
            }
        }
        None
    }

    fn current_loc(&self) -> Loc {
        let start = self.byte_of(self.mark);
        let end = match self.pos.checked_sub(1) {
            Some(last) if last >= self.mark => self.base_offset + self.source.byte_end(last),
            _ => start,
        };
        Loc::new(self.file, start, end - start)
    }

    fn emit(&mut self, token: Token) {
        let loc = self.current_loc();
        let leading_space = std::mem::take(&mut self.space_before);
        if let Some(starts) = &mut self.line_starts {
            starts.push(std::mem::take(&mut self.at_line_start));
        }
        self.tokens
            .push(Span::new(token, loc, loc).with_leading_space(leading_space));
    }

    pub fn tokenize(mut self) -> Vec<Span<Token>> {
        self.run();
        self.tokens
    }

    fn run(&mut self) -> Vec<bool> {
        let len = self.source.len();
        while self.pos < len {
            self.mark = self.pos;
            self.scan_one();
        }
        self.line_starts.take().unwrap_or_default()
    }

    fn scan_one(&mut self) {
        let i = self.pos;
        let len = self.source.len();
        let c = self.source.char_at_unchecked_or_nul(i);

        if c == '\n' && self.line_starts.is_some() {
            self.pos += 1;
            self.at_line_start = true;
            self.space_before = true;
        } else if c.is_whitespace() {
            self.pos += 1;
            self.space_before = true;
        } else if c == '/' && self.try_consume("//") {
            match &self.source {
                LexerSource::Ascii { text, .. } => {
                    let bytes = text.as_bytes();
                    while self.pos < bytes.len() && bytes[self.pos] != b'\n' {
                        self.pos += 1;
                    }
                }
                LexerSource::Decoded { chars, .. } => {
                    while chars.get(self.pos).is_some_and(|&c| c != '\n') {
                        self.pos += 1;
                    }
                }
            }
            let text = self.source.slice_token_text(i, self.pos);
            self.emit(Token::Comment(text));
            self.space_before = true;
        } else if c == '/' && self.try_consume("/*") {
            while self.pos < len && !self.peek_str("*/") {
                self.pos += 1;
            }
            self.pos = (self.pos + 2).min(len);
            let text = self.source.slice_token_text(i, self.pos);
            self.emit(Token::Comment(text));
            self.space_before = true;
        } else if c.is_ascii_digit()
            || (c == '.' && self.peek_at(1).is_some_and(|next| next.is_ascii_digit()))
        {
            self.pos = self.numeric_end(self.pos);
            let spelling = self.source.slice_cow(i, self.pos);
            let exponent: &[char] = if spelling.starts_with("0x") || spelling.starts_with("0X") {
                &['p', 'P']
            } else {
                &['e', 'E']
            };
            let is_float = if spelling.contains('.') || spelling.contains(exponent) {
                true
            } else {
                let digits = crate::const_expr::integer_digits(&spelling).replace('\'', "");
                let octal_prefix = digits
                    .get(..2)
                    .is_some_and(|p| p.eq_ignore_ascii_case("0o"));
                let (radix, digits) = crate::const_expr::integer_radix(&digits);
                !(!digits.is_empty()
                    && digits.chars().all(|digit| digit.is_digit(radix))
                    && (self.features.octal_prefix || !octal_prefix)
                    && self.microsoft_integer_accepted(&spelling))
            };
            let token_text = TokenText::from(spelling.as_ref());
            if is_float {
                self.emit(Token::FloatLit(token_text));
            } else {
                self.emit(Token::IntLit(token_text));
            }
        } else if matches!(c, 'R' | 'L' | 'u' | 'U')
            && let Some((prefix_len, value, end)) = self.raw_string_literal()
        {
            self.pos = end;
            self.emit(Self::string_token(c, prefix_len, value));
        } else if matches!(c, 'L' | 'u' | 'U')
            && let Some(prefix_len) = self.string_prefix_len()
        {
            let start = i + prefix_len;
            self.pos = self.literal_end(start, '"');
            let value = self.source.slice_token_text(start + 1, self.pos.min(len));
            self.pos = self.past_literal(self.pos);
            self.emit(Self::string_token_text(c, prefix_len, value));
        } else if matches!(c, 'L' | 'u' | 'U')
            && let Some(prefix_len) = self.char_prefix_len()
        {
            let start = i + prefix_len;
            let literal_close = self.literal_end(start, '\'').min(len);
            let value = self.source.slice_token_text(start + 1, literal_close);
            let decoded = self.source.decode_escapes(start + 1, literal_close);
            let token = match prefix_len {
                0 => Token::CharLit(value, decoded.into()),
                1 if c == 'u' => Token::Utf16CharLit(value, decoded.into()),
                1 if c == 'U' => Token::Utf32CharLit(value, decoded.into()),
                1 => Token::WideCharLit(value, decoded.into()),
                _ => Token::Utf8CharLit(value, decoded.into()),
            };
            self.pos = self.past_literal(literal_close);
            self.emit(token);
        } else if c == '\'' {
            let literal_close = self.literal_end(i, '\'').min(len);
            let value = self.source.slice_token_text(i + 1, literal_close);
            let decoded = self.source.decode_escapes(i + 1, literal_close);
            self.pos = self.past_literal(literal_close);
            self.emit(Token::CharLit(value, decoded.into()));
        } else if c == '"' {
            let literal_close = self.literal_end(i, '"');
            let value = self.source.slice_token_text(i + 1, literal_close.min(len));
            self.pos = self.past_literal(literal_close);
            self.emit(Token::StringLit(value));
        } else if c.is_ascii_alphabetic()
            || c == '_'
            || (c == '$' && self.features.dollars_in_identifiers)
            || self.identifier_utf8(c)
            || self.identifier_ucn_end(i).is_some()
        {
            if let LexerSource::Ascii { text, .. } = &self.source {
                let bytes = text.as_bytes();
                let dollars = self.features.dollars_in_identifiers;
                while let Some(&b) = bytes.get(self.pos) {
                    if b.is_ascii_alphanumeric() || b == b'_' || (b == b'$' && dollars) {
                        self.pos += 1;
                    } else {
                        break;
                    }
                }
                if bytes.get(self.pos) != Some(&b'\\')
                    || self.identifier_ucn_end(self.pos).is_none()
                {
                    let word = TokenText::from(&text[i..self.pos]);
                    self.emit(Token::Ident(word));
                    return;
                }
            }
            let mut word = self.source.slice_string(i, self.pos);
            while let Some(c) = self.source.char_at(self.pos) {
                if c.is_ascii_alphanumeric()
                    || c == '_'
                    || (c == '$' && self.features.dollars_in_identifiers)
                    || self.identifier_utf8(c)
                {
                    word.push(c);
                    self.pos += 1;
                } else if let Some(end) = self.identifier_ucn_end(self.pos) {
                    let start = self.pos;
                    match self.source.decode_escapes(start, end)[..] {
                        [value] => match char::from_u32(value) {
                            Some(decoded) => word.push(decoded),
                            None => word.push_str(&self.source.slice_cow(start, end)),
                        },
                        _ => word.push_str(&self.source.slice_cow(start, end)),
                    }
                    self.pos = end;
                } else {
                    break;
                }
            }
            self.emit(Token::Ident(word.into()));
        } else if matches!(c, '<' | ':' | '%')
            && let Some(token) = self.try_consume_digraph()
        {
            self.emit(token);
            if let Some(last) = self.tokens.last_mut() {
                last.digraph = true;
            }
        } else if let Some(token) = self.try_consume_op() {
            self.emit(token);
        } else {
            let token = SINGLE_CHAR_OPS
                .iter()
                .find(|(ch, _)| *ch == c)
                .map(|(_, token)| token.clone())
                .unwrap_or_else(|| Token::Ident(c.to_string().into()));
            self.pos += 1;
            self.emit(token);
        }
    }

    fn numeric_end(&self, start: usize) -> usize {
        let mut i = start;
        while let Some(c) = self.source.char_at(i) {
            let next = self.source.char_at(i + 1);
            if matches!(c, 'e' | 'E' | 'p' | 'P') && matches!(next, Some('+' | '-')) {
                i += 2;
            } else if c.is_ascii_alphanumeric() || c == '_' || c == '.' || self.identifier_utf8(c) {
                i += 1;
            } else if let Some(end) = self.identifier_ucn_end(i) {
                i = end;
            } else if c == '\''
                && self.features.digit_separators
                && next.is_some_and(|next| next.is_ascii_alphanumeric())
            {
                i += 2;
            } else {
                break;
            }
        }
        i
    }

    fn string_prefix_len(&self) -> Option<usize> {
        self.literal_prefix_len('"')
    }

    fn string_token(first: char, prefix_len: usize, value: String) -> Token {
        Self::string_token_text(first, prefix_len, value.into())
    }

    fn string_token_text(first: char, prefix_len: usize, value: TokenText) -> Token {
        match prefix_len {
            0 => Token::StringLit(value),
            1 if first == 'u' => Token::Utf16StringLit(value),
            1 if first == 'U' => Token::Utf32StringLit(value),
            1 => Token::WideStringLit(value),
            _ => Token::Utf8StringLit(value),
        }
    }

    fn raw_string_literal(&self) -> Option<(usize, String, usize)> {
        if !self.features.raw_string_literals {
            return None;
        }
        let unicode = self.features.unicode_literal_prefixes.is_accepted();
        let prefix_len = [
            ("u8", "u8R\"", unicode),
            ("u", "uR\"", unicode),
            ("U", "UR\"", unicode),
            ("L", "LR\"", true),
            ("", "R\"", true),
        ]
        .into_iter()
        .find(|(_, marker, accepted)| *accepted && self.peek_str(marker))?
        .0
        .len();
        let open = self.pos + prefix_len + 2;
        let delimiter_len = (open..)
            .take_while(|&i| {
                self.char_at(i)
                    .is_some_and(|c| !matches!(c, '(' | ')' | '\\' | '"') && !c.is_whitespace())
            })
            .count();
        if delimiter_len > 16 || self.char_at(open + delimiter_len) != Some('(') {
            return None;
        }
        let body = open + delimiter_len + 1;
        let len = self.source.len();
        let close = (body..len).find(|&i| {
            self.char_at(i) == Some(')')
                && self.source.slice_eq(i + 1, open, delimiter_len)
                && self.char_at(i + 1 + delimiter_len) == Some('"')
        })?;
        let mut value = String::new();
        for idx in body..close {
            match self.source.char_at_unchecked_or_nul(idx) {
                '\\' => value.push_str("\\\\"),
                '"' => value.push_str("\\\""),
                '\n' => value.push_str("\\n"),
                c => value.push(c),
            }
        }
        Some((prefix_len, value, close + delimiter_len + 2))
    }

    fn char_prefix_len(&self) -> Option<usize> {
        self.literal_prefix_len('\'')
    }

    fn literal_prefix_len(&self, quote: char) -> Option<usize> {
        if self.peek() == Some(quote) {
            return Some(0);
        }
        let unicode = self.features.unicode_literal_prefixes.is_accepted();
        if self.peek_str("u8") {
            let accepted = match quote {
                '\'' => self.features.u8_character_constant.is_accepted(),
                _ => unicode,
            };
            return (accepted && self.peek_at(2) == Some(quote)).then_some(2);
        }
        if matches!(self.peek(), Some('u' | 'U')) {
            return (unicode && self.peek_at(1) == Some(quote)).then_some(1);
        }
        if self.peek() == Some('L') {
            return (self.peek_at(1) == Some(quote)).then_some(1);
        }
        None
    }

    fn literal_end(&self, start: usize, delimiter: char) -> usize {
        let len = self.source.len();
        let mut i = start + 1;
        while i < len {
            let c = self.source.char_at_unchecked_or_nul(i);
            if c == '\\' {
                i = self.universal_character_name_end(i).max(i + 2);
            } else if c == delimiter || c == '\n' {
                break;
            } else {
                i += 1;
            }
        }
        i
    }

    fn past_literal(&self, close: usize) -> usize {
        match self.char_at(close) {
            Some('\n') | None => close,
            Some(_) => close + 1,
        }
    }

    fn identifier_utf8(&self, c: char) -> bool {
        self.features.identifier_utf8 && !c.is_ascii() && raw_byte_for_char(c).is_none()
    }

    fn identifier_ucn_end(&self, at: usize) -> Option<usize> {
        if !self.features.identifier_ucns || self.char_at(at) != Some('\\') {
            return None;
        }
        let hex_run = |from: usize| {
            (from..)
                .take_while(|&i| self.char_at(i).is_some_and(|c| c.is_ascii_hexdigit()))
                .count()
        };
        match (self.char_at(at + 1), self.char_at(at + 2)) {
            (Some('u'), Some('{')) => {
                let digits = hex_run(at + 3);
                (digits > 0 && self.char_at(at + 3 + digits) == Some('}'))
                    .then_some(at + 4 + digits)
            }
            (Some('N'), Some('{')) => {
                let end = self.universal_character_name_end(at);
                (self.char_at(end - 1) == Some('}')).then_some(end)
            }
            (Some('u'), _) => (hex_run(at + 2) >= 4).then_some(at + 6),
            (Some('U'), _) => (hex_run(at + 2) >= 8).then_some(at + 10),
            _ => None,
        }
    }

    fn universal_character_name_end(&self, at: usize) -> usize {
        let len = self.source.len();
        match (self.char_at(at + 1), self.char_at(at + 2)) {
            (Some('u' | 'o' | 'x' | 'N'), Some('{')) => {
                let mut end = at + 3;
                while self.char_at(end).is_some_and(|c| c != '}') {
                    end += 1;
                }
                end.saturating_add(1).min(len)
            }
            (Some('u'), _) => (at + 6).min(len),
            (Some('U'), _) => (at + 10).min(len),
            _ => (at + 2).min(len),
        }
    }

    pub(crate) fn is_imaginary_integer(spelling: &str) -> bool {
        MicrosoftIntegerSuffix::from_spelling(spelling).is_none()
            && spelling.contains(['i', 'I', 'j', 'J'])
    }

    fn microsoft_integer_accepted(&self, spelling: &str) -> bool {
        match (
            MicrosoftIntegerSuffix::from_spelling(spelling),
            self.features.microsoft_integer_literals,
        ) {
            (None, _) => true,
            (Some(_), MicrosoftIntegerLiterals::Rejected) => false,
            (Some((MicrosoftIntegerSuffix::Int128, _)), literals) => {
                literals == MicrosoftIntegerLiterals::Checked { int128: true }
            }
            (Some(_), _) => true,
        }
    }

    pub(crate) fn decode_escapes(chars: &[char], start: usize, end: usize) -> Vec<u32> {
        Self::decode_source_units(chars, start, end)
            .into_iter()
            .map(SourceUnit::value)
            .collect()
    }

    pub(crate) fn decode_source_units(chars: &[char], start: usize, end: usize) -> Vec<SourceUnit> {
        let mut units = Vec::new();
        let mut i = start;
        while i < end {
            let (unit, next) = Self::decode_char_escape(chars, i, end);
            units.push(unit);
            i = next;
        }
        units
    }

    fn char_in(chars: &[char], i: usize, end: usize) -> Option<char> {
        (i < end).then(|| chars[i])
    }

    fn decode_char_escape(chars: &[char], i: usize, end: usize) -> (SourceUnit, usize) {
        if chars[i] != '\\' {
            return match raw_byte_for_char(chars[i]) {
                Some(byte) => (SourceUnit::CodeUnit(u32::from(byte)), i + 1),
                None => (SourceUnit::Character(chars[i] as u32), i + 1),
            };
        }
        let j = i + 1;
        if Self::char_in(chars, j, end) == Some('N')
            && Self::char_in(chars, j + 1, end) == Some('{')
        {
            let close = (j + 2..end).find(|&k| chars[k] == '}');
            let named = close.and_then(|close| {
                let name: String = chars[j + 2..close].iter().collect();
                unicode_names2::character(&name).map(|c| (c, close + 1))
            });
            if let Some((c, next)) = named {
                return (SourceUnit::Character(c as u32), next);
            }
        }
        if matches!(Self::char_in(chars, j, end), Some('o' | 'x' | 'u'))
            && Self::char_in(chars, j + 1, end) == Some('{')
        {
            let radix = if chars[j] == 'o' {
                EscapeRadix::Octal
            } else {
                EscapeRadix::Hex
            };
            let (escape, mut next) = Self::numeric_escape(chars, j + 2, end, radix, usize::MAX);
            if Self::char_in(chars, next, end) == Some('}') {
                next += 1;
            }
            let unit = if chars[j] == 'u' {
                SourceUnit::Character(escape.value)
            } else {
                SourceUnit::Escape(escape)
            };
            return (unit, next);
        }
        let (value, next) = match Self::char_in(chars, j, end) {
            Some('n') => (0x0A, j + 1),
            Some('t') => (0x09, j + 1),
            Some('r') => (0x0D, j + 1),
            Some('a') => (0x07, j + 1),
            Some('b') => (0x08, j + 1),
            Some('f') => (0x0C, j + 1),
            Some('v') => (0x0B, j + 1),
            Some('e') => (0x1B, j + 1),
            Some('\\') => (0x5C, j + 1),
            Some('\'') => (0x27, j + 1),
            Some('"') => (0x22, j + 1),
            Some('?') => (0x3F, j + 1),
            Some('x') => {
                let (escape, next) =
                    Self::numeric_escape(chars, j + 1, end, EscapeRadix::Hex, usize::MAX);
                return (SourceUnit::Escape(escape), next);
            }
            Some('u') => Self::universal_char_escape(chars, j + 1, end, 4),
            Some('U') => Self::universal_char_escape(chars, j + 1, end, 8),
            Some(digit) if digit.is_digit(8) => {
                let (escape, next) = Self::numeric_escape(chars, j, end, EscapeRadix::Octal, 3);
                return (SourceUnit::Escape(escape), next);
            }
            Some(other) => (other as u32, j + 1),
            None => (0, j),
        };
        (SourceUnit::Character(value), next)
    }

    fn universal_char_escape(
        chars: &[char],
        start: usize,
        end: usize,
        max_digits: usize,
    ) -> (u32, usize) {
        let (escape, next) = Self::numeric_escape(chars, start, end, EscapeRadix::Hex, max_digits);
        (escape.value, next)
    }

    fn numeric_escape(
        chars: &[char],
        start: usize,
        end: usize,
        radix: EscapeRadix,
        max_digits: usize,
    ) -> (NumericEscape, usize) {
        let base = match radix {
            EscapeRadix::Octal => 8,
            EscapeRadix::Hex => 16,
        };
        let mut e = start;
        let mut escape = NumericEscape {
            value: 0,
            radix,
            exceeds_u32: false,
        };
        while e - start < max_digits
            && let Some(digit) = Self::char_in(chars, e, end).and_then(|c| c.to_digit(base))
        {
            let next = escape
                .value
                .checked_mul(base)
                .and_then(|v| v.checked_add(digit));
            escape.exceeds_u32 |= next.is_none();
            escape.value = escape.value.wrapping_mul(base).wrapping_add(digit);
            e += 1;
        }
        (escape, e)
    }
}

fn try_build_ascii_source(src: &str, features: StandardFeatures) -> Option<LexerSource<'_>> {
    let start_offset = if src.starts_with('\u{feff}') {
        '\u{feff}'.len_utf8()
    } else {
        0
    };
    let bytes = src.as_bytes();
    let mut i = start_offset;
    let mut copy_start = start_offset;
    let mut buf: Option<String> = None;
    let mut splices: Vec<(usize, usize)> = Vec::new();
    let mut removed = 0usize;
    while i < bytes.len() {
        let b = bytes[i];
        if b >= 0x80 {
            return None;
        }
        if features.trigraphs
            && b == b'?'
            && bytes.get(i + 1) == Some(&b'?')
            && matches!(
                bytes.get(i + 2),
                Some(b'=' | b'(' | b'/' | b')' | b'\'' | b'<' | b'!' | b'>' | b'-')
            )
        {
            return None;
        }
        if b == b'\\' {
            let len = splice_len(&src[i + 1..], features.whitespace_line_splice);
            if len > 0 {
                let out =
                    buf.get_or_insert_with(|| String::with_capacity(bytes.len() - start_offset));
                out.push_str(&src[copy_start..i]);
                removed += 1 + len;
                let compact_pos = out.len();
                if let Some(last) = splices.last_mut().filter(|(pos, _)| *pos == compact_pos) {
                    last.1 = removed;
                } else {
                    splices.push((compact_pos, removed));
                }
                i += 1 + len;
                copy_start = i;
                continue;
            }
        }
        i += 1;
    }
    let text = match buf {
        Some(mut out) => {
            out.push_str(&src[copy_start..]);
            std::borrow::Cow::Owned(out)
        }
        None => std::borrow::Cow::Borrowed(&src[start_offset..]),
    };
    Some(LexerSource::Ascii {
        text,
        start_offset,
        splices,
    })
}

fn splice_len(after_backslash: &str, whitespace_line_splice: bool) -> usize {
    let whitespace = if whitespace_line_splice {
        after_backslash
            .bytes()
            .take_while(|byte| matches!(byte, b' ' | b'\t' | b'\x0b' | b'\x0c'))
            .count()
    } else {
        0
    };
    let rest = &after_backslash[whitespace..];
    if rest.starts_with('\n') {
        whitespace + 1
    } else if rest.starts_with("\r\n") {
        whitespace + 2
    } else {
        0
    }
}

fn source_bytes(c: char) -> Vec<u8> {
    match raw_byte_for_char(c) {
        Some(byte) => vec![byte],
        None => c.to_string().into_bytes(),
    }
}

fn source_char(src: &str, byte: usize, trigraphs: bool) -> Option<(char, usize)> {
    let rest = &src[byte..];
    let replacement = match rest.as_bytes() {
        [b'?', b'?', third, ..] if trigraphs => match third {
            b'=' => Some('#'),
            b'(' => Some('['),
            b'/' => Some('\\'),
            b')' => Some(']'),
            b'\'' => Some('^'),
            b'<' => Some('{'),
            b'!' => Some('|'),
            b'>' => Some('}'),
            b'-' => Some('~'),
            _ => None,
        },
        _ => None,
    };
    match replacement {
        Some(c) => Some((c, 3)),
        None => rest.chars().next().map(|c| (c, c.len_utf8())),
    }
}

pub fn keyword_token(word: &str, features: &StandardFeatures) -> Option<Token> {
    Some(match word {
        "sizeof" => Token::Sizeof,
        "_Alignof" => Token::Alignof,
        "__alignof" | "__alignof__" => Token::GnuAlignof,
        "alignof" if features.keyword_alignof.is_accepted() => Token::Alignof,
        "_Countof" if features.keyword_countof => Token::Countof,
        "_Maxof" if features.keyword_type_limits => Token::Maxof,
        "_Minof" if features.keyword_type_limits => Token::Minof,
        "_Bool" => Token::Keyword(Keyword::Bool),
        "bool" if features.keyword_bool_true_false.is_accepted() => Token::Keyword(Keyword::Bool),
        "__bf16" => Token::Keyword(Keyword::BFloat16),
        "char" => Token::Keyword(Keyword::Char),
        "double" => Token::Keyword(Keyword::Double),
        "float" => Token::Keyword(Keyword::Float),
        "_Float16" if features.keyword_float16.is_accepted() => Token::Keyword(Keyword::Float16),
        "__fp16" => Token::Keyword(Keyword::Fp16),
        "_Float32" if features.gnu_floating_keywords => Token::Keyword(Keyword::Float32),
        "_Float64" if features.gnu_floating_keywords => Token::Keyword(Keyword::Float64),
        "_Float32x" if features.gnu_floating_keywords => Token::Keyword(Keyword::Float32x),
        "_Float64x" if features.gnu_floating_keywords => Token::Keyword(Keyword::Float64x),
        "_Float128" if features.gnu_floating_keywords => Token::Keyword(Keyword::Float128),
        "__float128" => Token::Keyword(Keyword::Float128Ext),
        "__float80" if features.keyword_float80 => Token::Keyword(Keyword::Float80),
        "_Decimal32" if features.decimal_floating_point.is_accepted() => {
            Token::Keyword(Keyword::Decimal32)
        }
        "_Decimal64" if features.decimal_floating_point.is_accepted() => {
            Token::Keyword(Keyword::Decimal64)
        }
        "_Decimal64x" if features.decimal_floating_point.is_accepted() => {
            Token::Keyword(Keyword::Decimal64x)
        }
        "_Decimal128" if features.decimal_floating_point.is_accepted() => {
            Token::Keyword(Keyword::Decimal128)
        }
        "int" => Token::Keyword(Keyword::Int),
        "long" => Token::Keyword(Keyword::Long),
        "return" => Token::Keyword(Keyword::Return),
        "short" => Token::Keyword(Keyword::Short),
        "signed" | "__signed" | "__signed__" => Token::Keyword(Keyword::Signed),
        "typedef" => Token::Keyword(Keyword::Typedef),
        "unsigned" | "__unsigned" | "__unsigned__" => Token::Keyword(Keyword::Unsigned),
        "void" => Token::Keyword(Keyword::Void),
        "_Complex" | "__complex__" | "__complex" => Token::Keyword(Keyword::Complex),
        "struct" => Token::Keyword(Keyword::Struct),
        "union" => Token::Keyword(Keyword::Union),
        "enum" => Token::Keyword(Keyword::Enum),
        "const" | "__const" | "__const__" => Token::Keyword(Keyword::Const),
        "volatile" | "__volatile" | "__volatile__" => Token::Keyword(Keyword::Volatile),
        "restrict" if features.keyword_restrict.is_accepted() => Token::Keyword(Keyword::Restrict),
        "_Atomic" => Token::Keyword(Keyword::Atomic),
        "extern" => Token::Keyword(Keyword::Extern),
        "static" => Token::Keyword(Keyword::Static),
        "auto" => Token::Keyword(Keyword::Auto),
        "register" => Token::Keyword(Keyword::Register),
        "__inline" | "__inline__" => Token::Keyword(Keyword::Inline),
        "__forceinline" if features.microsoft_extensions => Token::Keyword(Keyword::ForceInline),
        "__unaligned" if features.microsoft_extensions => Token::Keyword(Keyword::Unaligned),
        "__try" if features.microsoft_extensions => Token::Keyword(Keyword::SehTry),
        "__except" if features.microsoft_extensions => Token::Keyword(Keyword::SehExcept),
        "__finally" if features.microsoft_extensions => Token::Keyword(Keyword::SehFinally),
        "__leave" if features.microsoft_extensions => Token::Keyword(Keyword::SehLeave),
        "__ptr32" if features.microsoft_extensions => Token::Keyword(Keyword::Ptr32),
        "__ptr64" if features.microsoft_extensions => Token::Keyword(Keyword::Ptr64),
        "__sptr" if features.microsoft_extensions => Token::Keyword(Keyword::Sptr),
        "__uptr" if features.microsoft_extensions => Token::Keyword(Keyword::Uptr),
        "__seg_fs" if features.x86_segment_keywords => Token::Keyword(Keyword::SegFs),
        "__seg_gs" if features.x86_segment_keywords => Token::Keyword(Keyword::SegGs),
        "_Nonnull" if features.nullability_keywords => Token::Keyword(Keyword::Nonnull),
        "_Nullable" if features.nullability_keywords => Token::Keyword(Keyword::Nullable),
        "_Null_unspecified" if features.nullability_keywords => {
            Token::Keyword(Keyword::NullUnspecified)
        }
        "_Nullable_result" if features.nullability_keywords => {
            Token::Keyword(Keyword::NullableResult)
        }
        "inline" if features.keyword_inline.is_accepted() => Token::Keyword(Keyword::Inline),
        "__int128" => Token::Keyword(Keyword::Int128),
        "__int8" | "_int8" if features.microsoft_extensions => Token::Keyword(Keyword::Char),
        "__int16" | "_int16" if features.microsoft_extensions => Token::Keyword(Keyword::Short),
        "__int32" | "_int32" if features.microsoft_extensions => Token::Keyword(Keyword::Int),
        "__int64" | "_int64" if features.microsoft_extensions => Token::Keyword(Keyword::Int64),
        "_Noreturn" if features.c11_keywords => Token::Keyword(Keyword::Noreturn),
        "__block" if features.blocks => Token::Keyword(Keyword::Block),
        "_Defer" if features.defer_ts => Token::Keyword(Keyword::Defer),
        "_Thread_local" if features.c11_keywords => Token::Keyword(Keyword::ThreadLocal),
        "__thread" => Token::Keyword(Keyword::ThreadLocal),
        "thread_local" if features.keyword_thread_local.is_accepted() => {
            Token::Keyword(Keyword::ThreadLocal)
        }
        "__restrict" | "__restrict__" => Token::Keyword(Keyword::Restrict),
        "_BitInt" => Token::Keyword(Keyword::BitInt),
        "_Accum" if features.fixed_point_keywords => Token::Keyword(Keyword::Accum),
        "_Fract" if features.fixed_point_keywords => Token::Keyword(Keyword::Fract),
        "_Sat" if features.fixed_point_keywords => Token::Keyword(Keyword::Saturated),
        "__typeof" | "__typeof__" => Token::Keyword(Keyword::Typeof),
        "typeof" if features.keyword_typeof.is_accepted() => Token::Keyword(Keyword::Typeof),
        "__typeof_unqual" | "__typeof_unqual__" => Token::Keyword(Keyword::TypeofUnqual),
        "typeof_unqual" if features.keyword_typeof_unqual.is_accepted() => {
            Token::Keyword(Keyword::TypeofUnqual)
        }
        "constexpr" if features.keyword_constexpr.is_accepted() => {
            Token::Keyword(Keyword::Constexpr)
        }
        "_Imaginary" => Token::Keyword(Keyword::Imaginary),
        "if" => Token::Keyword(Keyword::If),
        "else" => Token::Keyword(Keyword::Else),
        "while" => Token::Keyword(Keyword::While),
        "do" => Token::Keyword(Keyword::Do),
        "for" => Token::Keyword(Keyword::For),
        "switch" => Token::Keyword(Keyword::Switch),
        "case" => Token::Keyword(Keyword::Case),
        "default" => Token::Keyword(Keyword::Default),
        "break" => Token::Keyword(Keyword::Break),
        "continue" => Token::Keyword(Keyword::Continue),
        "goto" => Token::Keyword(Keyword::Goto),
        "_Static_assert" if features.c11_keywords => Token::Keyword(Keyword::StaticAssert),
        "static_assert" if features.keyword_static_assert.is_accepted() => {
            Token::Keyword(Keyword::StaticAssert)
        }
        _ => return None,
    })
}
