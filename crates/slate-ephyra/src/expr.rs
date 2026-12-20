use crate::config::{CaseConfig, Flavor};
use ephyra::source::Source;
use serde::{Deserialize, Serialize};
use std::fmt::Write as _;

#[derive(Clone, Copy, Debug, PartialEq, Eq, Hash, Serialize, Deserialize)]
pub enum IntTy {
    Bool,
    Char,
    SChar,
    UChar,
    Short,
    UShort,
    Int,
    UInt,
    Long,
    ULong,
    LLong,
    ULLong,
    Int128,
    UInt128,
    Enum(u8),
    BitInt(u16, bool),
}

impl IntTy {
    fn spell(self) -> String {
        match self {
            Self::Bool => "_Bool".into(),
            Self::Char => "char".into(),
            Self::SChar => "signed char".into(),
            Self::UChar => "unsigned char".into(),
            Self::Short => "short".into(),
            Self::UShort => "unsigned short".into(),
            Self::Int => "int".into(),
            Self::UInt => "unsigned".into(),
            Self::Long => "long".into(),
            Self::ULong => "unsigned long".into(),
            Self::LLong => "long long".into(),
            Self::ULLong => "unsigned long long".into(),
            Self::Int128 => "__int128".into(),
            Self::UInt128 => "unsigned __int128".into(),
            Self::Enum(index) => format!("enum E{index}"),
            Self::BitInt(width, true) => format!("unsigned _BitInt({width})"),
            Self::BitInt(width, false) => format!("_BitInt({width})"),
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq, Hash, Serialize, Deserialize)]
pub enum Radix {
    Dec,
    Hex,
    Oct,
    Bin,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq, Hash, Serialize, Deserialize)]
pub enum Suffix {
    None,
    U,
    L,
    Ul,
    Ll,
    Ull,
    I64,
    Ui64,
    Wb,
    Uwb,
}

impl Suffix {
    fn spell(self) -> &'static str {
        match self {
            Self::None => "",
            Self::U => "u",
            Self::L => "l",
            Self::Ul => "ul",
            Self::Ll => "ll",
            Self::Ull => "ull",
            Self::I64 => "i64",
            Self::Ui64 => "ui64",
            Self::Wb => "wb",
            Self::Uwb => "uwb",
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq, Hash, Serialize, Deserialize)]
pub enum CharPrefix {
    None,
    Wide,
    U16,
    U32,
    U8,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq, Hash, Serialize, Deserialize)]
pub enum CharItem {
    Ascii(u8),
    Hex(u32),
    Oct(u16),
}

#[derive(Clone, Debug, PartialEq, Eq, Hash, Serialize, Deserialize)]
pub enum Lit {
    Int {
        value: u64,
        radix: Radix,
        suffix: Suffix,
    },
    Char {
        prefix: CharPrefix,
        items: Vec<CharItem>,
    },
}

#[derive(Clone, Copy, Debug, PartialEq, Eq, Hash, Serialize, Deserialize)]
pub enum UnOp {
    Neg,
    Plus,
    BitNot,
    LNot,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq, Hash, Serialize, Deserialize)]
pub enum BinOp {
    Add,
    Sub,
    Mul,
    Div,
    Rem,
    Shl,
    Shr,
    Lt,
    Gt,
    Le,
    Ge,
    Eq,
    Ne,
    And,
    Or,
    Xor,
    LAnd,
    LOr,
}

impl BinOp {
    fn spell(self) -> &'static str {
        match self {
            Self::Add => "+",
            Self::Sub => "-",
            Self::Mul => "*",
            Self::Div => "/",
            Self::Rem => "%",
            Self::Shl => "<<",
            Self::Shr => ">>",
            Self::Lt => "<",
            Self::Gt => ">",
            Self::Le => "<=",
            Self::Ge => ">=",
            Self::Eq => "==",
            Self::Ne => "!=",
            Self::And => "&",
            Self::Or => "|",
            Self::Xor => "^",
            Self::LAnd => "&&",
            Self::LOr => "||",
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq, Hash, Serialize, Deserialize)]
pub enum Builtin {
    Popcount,
    PopcountLl,
    Parity,
    Bswap16,
    Bswap32,
    Bswap64,
    Ffs,
    FfsLl,
}

impl Builtin {
    fn spell(self) -> &'static str {
        match self {
            Self::Popcount => "__builtin_popcount",
            Self::PopcountLl => "__builtin_popcountll",
            Self::Parity => "__builtin_parity",
            Self::Bswap16 => "__builtin_bswap16",
            Self::Bswap32 => "__builtin_bswap32",
            Self::Bswap64 => "__builtin_bswap64",
            Self::Ffs => "__builtin_ffs",
            Self::FfsLl => "__builtin_ffsll",
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq, Hash, Serialize, Deserialize)]
pub enum Align {
    Keyword,
    Gnu,
    Msvc,
}

#[derive(Clone, Debug, PartialEq, Eq, Hash, Serialize, Deserialize)]
pub enum Expr {
    Lit(Lit),
    EnumConst(u8, u8),
    Cast(IntTy, Box<Expr>),
    Unary(UnOp, Box<Expr>),
    Binary(BinOp, Box<Expr>, Box<Expr>),
    Cond(Box<Expr>, Box<Expr>, Box<Expr>),
    SizeofTy(IntTy),
    SizeofValue(Box<Expr>),
    AlignofTy(Align, IntTy),
    Builtin(Builtin, Box<Expr>),
}

#[derive(Clone, Debug, PartialEq, Eq, Hash, Serialize, Deserialize)]
pub struct EnumDecl {
    pub underlying: Option<IntTy>,
    pub values: Vec<Option<Expr>>,
}

#[derive(Clone, Debug, Default, PartialEq, Eq, Hash, Serialize, Deserialize)]
pub struct Prelude {
    pub enums: Vec<EnumDecl>,
}

impl Expr {
    pub fn render(&self, out: &mut String) {
        match self {
            Self::Lit(Lit::Int {
                value,
                radix,
                suffix,
            }) => {
                let _ = match radix {
                    Radix::Dec => write!(out, "{value}"),
                    Radix::Hex => write!(out, "0x{value:x}"),
                    Radix::Oct if *value == 0 => write!(out, "0"),
                    Radix::Oct => write!(out, "0{value:o}"),
                    Radix::Bin => write!(out, "0b{value:b}"),
                };
                out.push_str(suffix.spell());
            }
            Self::Lit(Lit::Char { prefix, items }) => {
                out.push_str(match prefix {
                    CharPrefix::None => "",
                    CharPrefix::Wide => "L",
                    CharPrefix::U16 => "u",
                    CharPrefix::U32 => "U",
                    CharPrefix::U8 => "u8",
                });
                out.push('\'');
                for item in items {
                    let _ = match item {
                        CharItem::Ascii(byte) => write!(out, "{}", char::from(*byte)),
                        CharItem::Hex(value) => write!(out, "\\x{value:x}"),
                        CharItem::Oct(value) => write!(out, "\\{value:o}"),
                    };
                }
                out.push('\'');
            }
            Self::EnumConst(decl, index) => {
                let _ = write!(out, "E{decl}_{index}");
            }
            Self::Cast(ty, inner) => {
                let _ = write!(out, "({})", ty.spell());
                paren(inner, out);
            }
            Self::Unary(op, inner) => {
                out.push_str(match op {
                    UnOp::Neg => "-",
                    UnOp::Plus => "+",
                    UnOp::BitNot => "~",
                    UnOp::LNot => "!",
                });
                paren(inner, out);
            }
            Self::Binary(op, left, right) => {
                paren(left, out);
                let _ = write!(out, " {} ", op.spell());
                paren(right, out);
            }
            Self::Cond(cond, then, otherwise) => {
                paren(cond, out);
                out.push_str(" ? ");
                paren(then, out);
                out.push_str(" : ");
                paren(otherwise, out);
            }
            Self::SizeofTy(ty) => {
                let _ = write!(out, "sizeof({})", ty.spell());
            }
            Self::SizeofValue(inner) => {
                out.push_str("sizeof");
                paren(inner, out);
            }
            Self::AlignofTy(align, ty) => {
                let keyword = match align {
                    Align::Keyword => "_Alignof",
                    Align::Gnu => "__alignof__",
                    Align::Msvc => "__alignof",
                };
                let _ = write!(out, "{keyword}({})", ty.spell());
            }
            Self::Builtin(builtin, inner) => {
                out.push_str(builtin.spell());
                paren(inner, out);
            }
        }
    }

    pub fn text(&self) -> String {
        let mut out = String::new();
        self.render(&mut out);
        out
    }

    pub fn size(&self) -> usize {
        1 + self
            .children()
            .iter()
            .map(|child| child.size())
            .sum::<usize>()
    }

    fn children(&self) -> Vec<&Expr> {
        match self {
            Self::Lit(_) | Self::EnumConst(..) | Self::SizeofTy(_) | Self::AlignofTy(..) => {
                Vec::new()
            }
            Self::Cast(_, inner)
            | Self::Unary(_, inner)
            | Self::SizeofValue(inner)
            | Self::Builtin(_, inner) => vec![inner],
            Self::Binary(_, left, right) => vec![left, right],
            Self::Cond(cond, then, otherwise) => vec![cond, then, otherwise],
        }
    }

    pub fn enums(&self, out: &mut Vec<u8>) {
        match self {
            Self::EnumConst(decl, _)
            | Self::SizeofTy(IntTy::Enum(decl))
            | Self::AlignofTy(_, IntTy::Enum(decl)) => out.push(*decl),
            Self::Cast(IntTy::Enum(decl), _) => out.push(*decl),
            _ => {}
        }
        for child in self.children() {
            child.enums(out);
        }
    }

    pub fn shape(&self) -> String {
        match self {
            Self::Lit(Lit::Int { suffix, .. }) => format!("int{}", suffix.spell()),
            Self::Lit(Lit::Char { prefix, items }) => format!("{prefix:?}char{}", items.len()),
            Self::EnumConst(..) => "enumconst".into(),
            Self::Cast(ty, inner) => format!("({ty:?}){}", inner.shape()),
            Self::Unary(op, inner) => format!("{op:?}({})", inner.shape()),
            Self::Binary(op, left, right) => {
                format!("({} {} {})", left.shape(), op.spell(), right.shape())
            }
            Self::Cond(cond, then, otherwise) => {
                format!(
                    "({} ? {} : {})",
                    cond.shape(),
                    then.shape(),
                    otherwise.shape()
                )
            }
            Self::SizeofTy(ty) => format!("sizeof({ty:?})"),
            Self::SizeofValue(inner) => format!("sizeof({})", inner.shape()),
            Self::AlignofTy(align, ty) => format!("{align:?}alignof({ty:?})"),
            Self::Builtin(builtin, inner) => format!("{builtin:?}({})", inner.shape()),
        }
    }

    pub fn shrink(&self) -> Vec<Expr> {
        let mut out = Vec::new();
        for child in self.children() {
            out.push(child.clone());
        }
        match self {
            Self::Lit(Lit::Int {
                value,
                radix,
                suffix,
            }) => {
                for smaller in [0, 1, value / 2, value - value.min(&1)] {
                    if smaller < *value {
                        out.push(int(smaller, *radix, *suffix));
                    }
                }
                if *radix != Radix::Dec {
                    out.push(int(*value, Radix::Dec, *suffix));
                }
                if *suffix != Suffix::None {
                    out.push(int(*value, *radix, Suffix::None));
                }
            }
            Self::Lit(Lit::Char { prefix, items }) => {
                if items.len() > 1 {
                    for skip in 0..items.len() {
                        let mut fewer = items.clone();
                        fewer.remove(skip);
                        out.push(Self::Lit(Lit::Char {
                            prefix: *prefix,
                            items: fewer,
                        }));
                    }
                }
                if *prefix != CharPrefix::None {
                    out.push(Self::Lit(Lit::Char {
                        prefix: CharPrefix::None,
                        items: items.clone(),
                    }));
                }
            }
            Self::Cast(ty, inner) => {
                for smaller in inner.shrink() {
                    out.push(Self::Cast(*ty, Box::new(smaller)));
                }
            }
            Self::Unary(op, inner) => {
                for smaller in inner.shrink() {
                    out.push(Self::Unary(*op, Box::new(smaller)));
                }
            }
            Self::SizeofValue(inner) => {
                for smaller in inner.shrink() {
                    out.push(Self::SizeofValue(Box::new(smaller)));
                }
            }
            Self::Builtin(builtin, inner) => {
                for smaller in inner.shrink() {
                    out.push(Self::Builtin(*builtin, Box::new(smaller)));
                }
            }
            Self::Binary(op, left, right) => {
                for smaller in left.shrink() {
                    out.push(Self::Binary(*op, Box::new(smaller), right.clone()));
                }
                for smaller in right.shrink() {
                    out.push(Self::Binary(*op, left.clone(), Box::new(smaller)));
                }
            }
            Self::Cond(cond, then, otherwise) => {
                for smaller in cond.shrink() {
                    out.push(Self::Cond(
                        Box::new(smaller),
                        then.clone(),
                        otherwise.clone(),
                    ));
                }
                for smaller in then.shrink() {
                    out.push(Self::Cond(
                        cond.clone(),
                        Box::new(smaller),
                        otherwise.clone(),
                    ));
                }
                for smaller in otherwise.shrink() {
                    out.push(Self::Cond(cond.clone(), then.clone(), Box::new(smaller)));
                }
            }
            Self::EnumConst(..) | Self::SizeofTy(_) | Self::AlignofTy(..) => {}
        }
        out
    }
}

fn paren(expr: &Expr, out: &mut String) {
    out.push('(');
    expr.render(out);
    out.push(')');
}

fn int(value: u64, radix: Radix, suffix: Suffix) -> Expr {
    Expr::Lit(Lit::Int {
        value,
        radix,
        suffix,
    })
}

pub struct Context<'a> {
    pub config: &'a CaseConfig,
    pub prelude: &'a Prelude,
}

impl Context<'_> {
    fn gnu(&self) -> bool {
        self.config.flavor != Flavor::Msvc
    }

    fn types(&self) -> Vec<IntTy> {
        let mut types = vec![
            IntTy::Bool,
            IntTy::Char,
            IntTy::SChar,
            IntTy::UChar,
            IntTy::Short,
            IntTy::UShort,
            IntTy::Int,
            IntTy::UInt,
            IntTy::Long,
            IntTy::ULong,
            IntTy::LLong,
            IntTy::ULLong,
        ];
        if self.gnu() && self.config.target().int128 {
            types.extend([IntTy::Int128, IntTy::UInt128]);
        }
        types.extend((0..self.prelude.enums.len()).map(|index| IntTy::Enum(index as u8)));
        types
    }

    fn int_ty(&self, g: &mut Source) -> IntTy {
        if self.gnu() && g.bool_with(0.05) {
            let unsigned = g.bool();
            let width = *g.pick(&[
                2u16, 3, 7, 8, 9, 15, 16, 17, 31, 32, 33, 63, 64, 65, 127, 128,
            ]);
            return IntTy::BitInt(width.max(1 + u16::from(!unsigned)), unsigned);
        }
        let types = self.types();
        types[g.index(types.len())]
    }

    fn literal(&self, g: &mut Source) -> Expr {
        if g.bool_with(0.2) {
            return self.char_literal(g);
        }
        const EDGES: &[u64] = &[
            0,
            1,
            2,
            7,
            8,
            31,
            32,
            63,
            64,
            127,
            128,
            255,
            256,
            32767,
            32768,
            65535,
            65536,
            0x7fff_ffff,
            0x8000_0000,
            0xffff_ffff,
            0x1_0000_0000,
            0x7fff_ffff_ffff_ffff,
            0x8000_0000_0000_0000,
            u64::MAX,
        ];
        let value = match g.int(0u8..=9) {
            0..=4 => *g.pick(EDGES),
            5..=7 => g.int(0u64..=300),
            _ => g.int(..),
        };
        let radix = match g.int(0u8..=9) {
            0..=5 => Radix::Dec,
            6 | 7 => Radix::Hex,
            8 => Radix::Oct,
            _ if self.gnu() => Radix::Bin,
            _ => Radix::Hex,
        };
        let suffix = match g.int(0u8..=19) {
            0..=9 => Suffix::None,
            10 | 11 => Suffix::U,
            12 => Suffix::L,
            13 => Suffix::Ul,
            14 => Suffix::Ll,
            15 => Suffix::Ull,
            16 if !self.gnu() || self.config.has("-fms-extensions") => Suffix::I64,
            17 if !self.gnu() => Suffix::Ui64,
            18 if self.gnu() => Suffix::Wb,
            19 if self.gnu() => Suffix::Uwb,
            _ => Suffix::None,
        };
        int(value, radix, suffix)
    }

    fn char_literal(&self, g: &mut Source) -> Expr {
        let year = self.config.std_year();
        let prefix = match g.int(0u8..=9) {
            7 if year >= 2011 => CharPrefix::U16,
            8 if year >= 2011 => CharPrefix::U32,
            9 if year >= 2023 => CharPrefix::U8,
            5..=9 => CharPrefix::Wide,
            _ => CharPrefix::None,
        };
        let count = if prefix == CharPrefix::None && g.bool_with(0.25) {
            g.int(2usize..=4)
        } else {
            1
        };
        let items = (0..count)
            .map(|_| match g.int(0u8..=3) {
                0 => CharItem::Ascii(*g.pick(b"aAzZ09 +~")),
                1 => CharItem::Hex(
                    *g.pick(&[0x7f, 0x80, 0xff, 0x100, 0x7fff, 0x8000, 0xffff, 0x10ffff]),
                ),
                2 => CharItem::Oct(*g.pick(&[0, 7, 0o177, 0o200, 0o377])),
                _ => CharItem::Hex(g.int(0u32..=0xff)),
            })
            .collect();
        Expr::Lit(Lit::Char { prefix, items })
    }

    fn align(&self, g: &mut Source) -> Align {
        if !self.gnu() {
            Align::Msvc
        } else if g.bool() {
            Align::Gnu
        } else {
            Align::Keyword
        }
    }

    fn leaf(&self, g: &mut Source) -> Expr {
        let enums = &self.prelude.enums;
        match g.int(0u8..=19) {
            0..=13 => self.literal(g),
            14 | 15 if !enums.is_empty() => {
                let decl = g.index(enums.len());
                let index = g.index(enums[decl].values.len());
                Expr::EnumConst(decl as u8, index as u8)
            }
            16 | 17 => Expr::SizeofTy(self.int_ty(g)),
            18 => Expr::AlignofTy(self.align(g), self.int_ty(g)),
            _ => self.literal(g),
        }
    }

    pub fn expr(&self, g: &mut Source, depth: u32) -> Expr {
        if depth == 0 || g.bool_with(0.25) {
            return self.leaf(g);
        }
        let next = depth - 1;
        match g.int(0u8..=19) {
            0..=5 => Expr::Cast(self.int_ty(g), Box::new(self.expr(g, next))),
            6..=7 => {
                let op = *g.pick(&[UnOp::Neg, UnOp::Plus, UnOp::BitNot, UnOp::LNot]);
                Expr::Unary(op, Box::new(self.expr(g, next)))
            }
            8..=15 => {
                let op = *g.pick(&[
                    BinOp::Add,
                    BinOp::Sub,
                    BinOp::Mul,
                    BinOp::Div,
                    BinOp::Rem,
                    BinOp::Shl,
                    BinOp::Shr,
                    BinOp::Lt,
                    BinOp::Gt,
                    BinOp::Le,
                    BinOp::Ge,
                    BinOp::Eq,
                    BinOp::Ne,
                    BinOp::And,
                    BinOp::Or,
                    BinOp::Xor,
                    BinOp::LAnd,
                    BinOp::LOr,
                ]);
                let left = self.expr(g, next);
                let right = match op {
                    BinOp::Shl | BinOp::Shr if g.bool_with(0.8) => {
                        int(g.int(0u64..=70), Radix::Dec, Suffix::None)
                    }
                    BinOp::Div | BinOp::Rem if g.bool_with(0.6) => int(
                        *g.pick(&[1u64, 2, 3, 7, 255, 0xffff_ffff]),
                        Radix::Dec,
                        Suffix::None,
                    ),
                    _ => self.expr(g, next),
                };
                Expr::Binary(op, Box::new(left), Box::new(right))
            }
            16 | 17 => Expr::Cond(
                Box::new(self.expr(g, next)),
                Box::new(self.expr(g, next)),
                Box::new(self.expr(g, next)),
            ),
            18 => Expr::SizeofValue(Box::new(self.expr(g, next))),
            _ if self.gnu() => {
                let builtin = *g.pick(&[
                    Builtin::Popcount,
                    Builtin::PopcountLl,
                    Builtin::Parity,
                    Builtin::Bswap16,
                    Builtin::Bswap32,
                    Builtin::Bswap64,
                    Builtin::Ffs,
                    Builtin::FfsLl,
                ]);
                Expr::Builtin(builtin, Box::new(self.expr(g, next)))
            }
            _ => Expr::Cast(self.int_ty(g), Box::new(self.expr(g, next))),
        }
    }
}

pub fn prelude(g: &mut Source, config: &CaseConfig) -> Prelude {
    let count = g.int(0usize..=3);
    let empty = Prelude::default();
    let context = Context {
        config,
        prelude: &empty,
    };
    let enums = (0..count)
        .map(|_| {
            let underlying =
                (config.std_year() >= 2023 && config.flavor != Flavor::Msvc && g.bool_with(0.3))
                    .then(|| {
                        *g.pick(&[
                            IntTy::Bool,
                            IntTy::UChar,
                            IntTy::SChar,
                            IntTy::Short,
                            IntTy::UInt,
                            IntTy::LLong,
                            IntTy::ULLong,
                        ])
                    });
            let values = (0..g.int(1usize..=3))
                .map(|_| g.bool_with(0.7).then(|| context.literal(g)))
                .collect();
            EnumDecl { underlying, values }
        })
        .collect();
    Prelude { enums }
}

pub fn render_prelude(prelude: &Prelude, keep: Option<&[u8]>, out: &mut String) -> usize {
    let mut lines = 0;
    for (index, decl) in prelude.enums.iter().enumerate() {
        if keep.is_some_and(|keep| !keep.contains(&(index as u8))) {
            continue;
        }
        let _ = write!(out, "enum E{index}");
        if let Some(underlying) = decl.underlying {
            let _ = write!(out, " : {}", underlying.spell());
        }
        out.push_str(" { ");
        for (position, value) in decl.values.iter().enumerate() {
            let _ = write!(out, "E{index}_{position}");
            if let Some(value) = value {
                out.push_str(" = ");
                value.render(out);
            }
            out.push_str(", ");
        }
        out.push_str("};\n");
        lines += 1;
    }
    lines
}

pub fn check_line(index: usize, expr: &Expr, out: &mut String) {
    let text = expr.text();
    let _ = writeln!(
        out,
        "const unsigned long long v_{index} = (unsigned long long)({text}); const int k_{index} = (int)sizeof({text}) * 2 + (({text}) * 0 - 1 < 0);"
    );
}

pub fn render_slate(prelude: &Prelude, checks: &[Expr]) -> String {
    let mut source = String::new();
    render_prelude(prelude, None, &mut source);
    for (index, expr) in checks.iter().enumerate() {
        let _ = writeln!(
            source,
            "const unsigned long long v_{index} = ({});",
            expr.text()
        );
    }
    source
}
