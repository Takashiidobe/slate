#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Radix {
    Decimal,
    Hex,
    Octal,
    Binary,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum IntegerSizeSuffix {
    None,
    Long,
    LongLong,
    BitInt,
    Microsoft(MicrosoftIntegerSuffix),
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum MicrosoftIntegerSuffix {
    Int8,
    Int16,
    Int32,
    Int64,
    Int128,
}

impl MicrosoftIntegerSuffix {
    pub fn width(self) -> u32 {
        match self {
            Self::Int8 => 8,
            Self::Int16 => 16,
            Self::Int32 => 32,
            Self::Int64 => 64,
            Self::Int128 => 128,
        }
    }

    pub fn from_spelling(spelling: &str) -> Option<(Self, usize)> {
        let lower = spelling.to_ascii_lowercase();
        let (suffix, digits) = [
            (Self::Int8, "i8"),
            (Self::Int16, "i16"),
            (Self::Int32, "i32"),
            (Self::Int64, "i64"),
            (Self::Int128, "i128"),
        ]
        .into_iter()
        .find(|(_, digits)| lower.ends_with(digits))?;
        let start = lower.len() - digits.len();
        let start = start - usize::from(lower[..start].ends_with('u'));
        Some((suffix, start))
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct IntegerSuffix {
    pub unsigned: bool,
    pub size: IntegerSizeSuffix,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum FloatRadix {
    Decimal,
    Hex,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum FloatSuffix {
    None,
    F,
    L,
    BF16,
    F16,
    F32,
    F64,
    F128,
    F32x,
    F64x,
    Q,
    W,
    DecimalF32,
    DecimalF64,
    DecimalF64x,
    DecimalF128,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Encoding {
    Plain,
    Utf8,
    Utf16,
    Utf32,
    Wide,
}

impl Encoding {
    pub fn unit_width(self, wchar_width: u32) -> u32 {
        match self {
            Encoding::Plain | Encoding::Utf8 => 8,
            Encoding::Utf16 => 16,
            Encoding::Utf32 => 32,
            Encoding::Wide => wchar_width,
        }
    }
}

pub fn integer_radix(digits: &str) -> (u32, &str) {
    match digits.get(..2).map(str::to_ascii_lowercase).as_deref() {
        Some("0x") => (16, &digits[2..]),
        Some("0b") => (2, &digits[2..]),
        Some("0o") => (8, &digits[2..]),
        _ if digits.len() > 1 && digits.starts_with('0') => (8, &digits[1..]),
        _ => (10, digits),
    }
}

pub fn integer_digits(spelling: &str) -> String {
    if let Some((_, start)) = MicrosoftIntegerSuffix::from_spelling(spelling) {
        return spelling[..start].to_string();
    }
    let mut end = spelling.len();
    let bytes = spelling.as_bytes();
    loop {
        let previous = end;
        if end >= 2 && bytes[end - 2..end].eq_ignore_ascii_case(b"wb") {
            end -= 2;
        }
        while end > 0
            && matches!(
                bytes[end - 1],
                b'u' | b'U' | b'l' | b'L' | b'w' | b'W' | b'i' | b'I' | b'j' | b'J'
            )
        {
            end -= 1;
        }
        if end == previous {
            break;
        }
    }
    spelling[..end].to_string()
}
