use foldhash::HashMap;
use num_bigint::BigInt;
use slate_ir::{self as ir, Callee, ConversionKind, Place, PlaceKind, Value, ValueKind};
use slate_parser::ast::NodeId;
use slate_parser::sema::fold_integer;

use crate::identity::Known;
use crate::nonnegative_integer_constant;
use crate::program::{Program, UnitId};
use crate::stdout::{PrintStream, RustPrinting, StreamPrinting, print_streams, read_stream};

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct PrintfFormat {
    pub stream: PrintStream,
    pub arguments: Vec<usize>,
    pub pieces: Vec<PrintfPiece>,
}

impl PrintfFormat {
    pub fn prints_bytes(&self) -> bool {
        self.pieces.iter().any(|piece| {
            matches!(
                piece,
                PrintfPiece::Text(PrintfText {
                    text: PrintedText::Pointer | PrintedText::Byte,
                    ..
                })
            )
        })
    }

    pub(crate) fn named_strings(&self) -> Vec<ir::BindingId> {
        self.pieces
            .iter()
            .filter_map(|piece| match piece {
                PrintfPiece::Text(text) => Some(text.text.leaves()),
                PrintfPiece::Literal(_) | PrintfPiece::Integer(_) => None,
            })
            .flatten()
            .filter_map(|(binding, _)| binding)
            .collect()
    }
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum PrintfPiece {
    Literal(String),
    Integer(PrintfInteger),
    Text(PrintfText),
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct PrintfText {
    pub left: bool,
    pub width: u16,
    pub precision: Option<u16>,
    pub text: PrintedText,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum PrintedText {
    Constant(String),
    Named {
        binding: ir::BindingId,
        text: String,
    },
    Choice(Box<PrintedText>, Box<PrintedText>),
    Pointer,
    Byte,
}

impl PrintedText {
    fn leaves(&self) -> Vec<(Option<ir::BindingId>, &str)> {
        match self {
            Self::Constant(text) => vec![(None, text)],
            Self::Named { binding, text } => vec![(Some(*binding), text)],
            Self::Choice(then_text, else_text) => {
                let mut leaves = then_text.leaves();
                leaves.extend(else_text.leaves());
                leaves
            }
            Self::Pointer | Self::Byte => Vec::new(),
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum PrintfRadix {
    Decimal,
    LowerHex,
    UpperHex,
    Octal,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct PrintfInteger {
    pub radix: PrintfRadix,
    pub left: bool,
    pub plus: bool,
    pub zero: bool,
    pub width: u16,
    pub cast: Option<ir::NumericType>,
}

pub(crate) fn analyze(
    program: &Program<'_>,
    unit: UnitId,
    callees: &HashMap<ir::BindingId, Known>,
    printers: &HashMap<ir::BindingId, Known>,
    literals: &HashMap<ir::BindingId, Vec<u8>>,
    strings: &HashMap<ir::BindingId, Vec<u8>>,
    printing: StreamPrinting,
) -> HashMap<NodeId, PrintfFormat> {
    struct Calls<'a, 'm> {
        program: &'a Program<'m>,
        unit: UnitId,
        module: &'a ir::Module,
        callees: &'a HashMap<ir::BindingId, Known>,
        printers: &'a HashMap<ir::BindingId, Known>,
        literals: &'a HashMap<ir::BindingId, Vec<u8>>,
        strings: &'a HashMap<ir::BindingId, Vec<u8>>,
        printing: StreamPrinting,
        streams: &'a HashMap<ir::BindingId, PrintStream>,
        formats: HashMap<NodeId, PrintfFormat>,
    }

    impl ir::ReadVisitor for Calls<'_, '_> {
        fn statement(&mut self, statement: &ir::Statement) {
            let ir::Statement::Expression(call) = statement else {
                return;
            };
            let ValueKind::Call {
                callee: Callee::Direct(callee),
                arguments,
                ..
            } = &call.node.value
            else {
                return;
            };
            if let Some(plan) = self.print(callee, arguments) {
                self.formats.insert(call.node.id, plan);
            }
        }
    }

    impl Calls<'_, '_> {
        fn stream(&self, value: &Value) -> Option<PrintStream> {
            (!is_macro_argument(value, &self.module.macro_values))
                .then(|| read_stream(value, self.streams))?
        }

        fn literal(&self, value: &Value) -> Option<&[u8]> {
            let id = literal_binding(value, &self.module.macro_values)?;
            self.literals.get(&id).map(Vec::as_slice)
        }

        fn string(&self, value: &Value) -> Option<PrintedText> {
            if is_macro_argument(value, &self.module.macro_values) {
                return None;
            }
            match &value.node.value {
                ValueKind::Copy { operand, .. }
                | ValueKind::Convert {
                    kind: ConversionKind::PointerCast,
                    operand,
                    ..
                } => self.string(operand),
                ValueKind::ArrayDecay { place, .. }
                | ValueKind::Read {
                    place,
                    ordering: None,
                } => {
                    let PlaceKind::Binding(binding) = place.kind else {
                        return None;
                    };
                    if let Some(literal) = self.literals.get(&binding) {
                        let text = literal.split(|&byte| byte == 0).next()?;
                        return Some(PrintedText::Constant(utf8(text)?));
                    }
                    let text = self.strings.get(&binding)?;
                    Some(PrintedText::Named {
                        binding,
                        text: utf8(text).filter(|_| !text.contains(&0))?,
                    })
                }
                ValueKind::Conditional {
                    then_value,
                    else_value,
                    ..
                } => Some(PrintedText::Choice(
                    Box::new(self.string(then_value)?),
                    Box::new(self.string(else_value)?),
                )),
                #[expect(
                    slate::sensitive_wildcard,
                    reason = "only constant strings are known to be UTF-8"
                )]
                _ => None,
            }
        }

        fn character(&self, value: &Value) -> Option<PrintedText> {
            let macro_values = &self.module.macro_values;
            if let Some(character) = ascii_character(value, macro_values) {
                return Some(PrintedText::Constant(character.to_string()));
            }
            match &value.node.value {
                ValueKind::Conditional {
                    then_value,
                    else_value,
                    ..
                } if !is_macro_argument(value, macro_values) => Some(PrintedText::Choice(
                    Box::new(self.character(then_value)?),
                    Box::new(self.character(else_value)?),
                )),
                #[expect(
                    slate::sensitive_wildcard,
                    reason = "only constant characters are known to be ASCII"
                )]
                _ => None,
            }
        }

        fn format(&self, format: &Value, first: usize, arguments: &[Value]) -> Option<Pieces> {
            let bytes = self.literal(format).filter(|bytes| !bytes.contains(&0))?;
            let mut rest = std::str::from_utf8(bytes).ok()?;
            let mut arguments = arguments.iter().enumerate().skip(first);
            let mut pieces = Pieces::default();
            while let Some((text, conversion)) = rest.split_once('%') {
                pieces.literal(text);
                if let Some(after) = conversion.strip_prefix('%') {
                    pieces.literal("%");
                    rest = after;
                    continue;
                }
                let specification = specification(conversion)?;
                let (index, argument) = arguments.next()?;
                match specification.conversion {
                    's' => self.print_string(&mut pieces, index, &specification, argument)?,
                    'c' if specification.precision.is_none() => {
                        self.print_character(&mut pieces, index, &specification, argument)?;
                    }
                    _ => pieces.argument(
                        index,
                        PrintfPiece::Integer(integer_conversion(
                            &specification,
                            argument,
                            self.program,
                            self.unit,
                        )?),
                    ),
                }
                rest = specification.rest;
            }
            pieces.literal(rest);
            arguments.next().is_none().then_some(pieces)
        }

        fn print_string(
            &self,
            pieces: &mut Pieces,
            index: usize,
            specification: &Specification<'_>,
            argument: &Value,
        ) -> Option<()> {
            self.string(argument)
                .and_then(|text| pieces.text(index, specification, text))
                .or_else(|| {
                    self.points_to_bytes(argument)
                        .then(|| pieces.text(index, specification, PrintedText::Pointer))?
                })
        }

        fn print_character(
            &self,
            pieces: &mut Pieces,
            index: usize,
            specification: &Specification<'_>,
            argument: &Value,
        ) -> Option<()> {
            if let Some(text) = self.character(argument) {
                return pieces.text(index, specification, text);
            }
            let range = self.program.integer_type(self.unit, &argument.ty)?;
            (range.width == self.module.target.int_width)
                .then(|| pieces.text(index, specification, PrintedText::Byte))?
        }

        fn points_to_bytes(&self, value: &Value) -> bool {
            match self.program.resolve(self.unit, &value.ty) {
                ir::Type::Pointer { pointee, .. } => {
                    match self.program.resolve(self.unit, pointee) {
                        ir::Type::Void => true,
                        pointee => self
                            .program
                            .integer_type(self.unit, pointee)
                            .is_some_and(|range| range.width == 8),
                    }
                }
                #[expect(
                    slate::sensitive_wildcard,
                    reason = "only a pointer can be printed as a string"
                )]
                _ => false,
            }
        }

        fn whole_string(&self, argument: &Value, end: &str) -> Option<Pieces> {
            let mut pieces = Pieces::default();
            self.print_string(&mut pieces, 0, &Specification::default(), argument)?;
            pieces.literal(end);
            Some(pieces)
        }

        fn whole_character(&self, argument: &Value) -> Option<Pieces> {
            let mut pieces = Pieces::default();
            self.print_character(&mut pieces, 0, &Specification::default(), argument)?;
            Some(pieces)
        }

        fn print(&self, callee: &ir::BindingId, arguments: &[Value]) -> Option<PrintfFormat> {
            let (
                stream,
                Pieces {
                    arguments: printed,
                    pieces,
                },
            ) = match (self.printers.get(callee)?, arguments) {
                (Known::Printf, [format, ..]) => {
                    (PrintStream::Stdout, self.format(format, 1, arguments)?)
                }
                (Known::FPrintf, [stream, format, ..]) => {
                    (self.stream(stream)?, self.format(format, 2, arguments)?)
                }
                (Known::FPuts, [text, stream]) => {
                    (self.stream(stream)?, self.whole_string(text, "")?)
                }
                (Known::Puts, [text]) => (PrintStream::Stdout, self.whole_string(text, "\n")?),
                (Known::PutChar, [character]) => {
                    (PrintStream::Stdout, self.whole_character(character)?)
                }
                _ => return None,
            };
            let values = || printed.iter().map(|&index| &arguments[index]);
            let printing = self.printing.of(stream);
            let order_lost = printing == RustPrinting::AfterFlush
                && values().any(|value| may_print(value, self.callees));
            let borrowed = pieces
                .iter()
                .filter(|piece| !matches!(piece, PrintfPiece::Literal(_)))
                .zip(values())
                .filter(|(piece, _)| matches!(piece, PrintfPiece::Integer(_)));
            let unaligned = borrowed
                .into_iter()
                .any(|(_, value)| self.program.reads_unaligned_place(self.unit, value));
            (printing != RustPrinting::Never && !order_lost && !unaligned).then_some(PrintfFormat {
                stream,
                arguments: printed,
                pieces,
            })
        }
    }

    if printers.is_empty() {
        return HashMap::default();
    }
    let module = program.unit(unit).module;
    let streams = print_streams(module);
    let mut calls = Calls {
        program,
        unit,
        module,
        callees,
        printers,
        literals,
        strings,
        printing,
        streams: &streams,
        formats: HashMap::default(),
    };
    ir::walk_module_ref(module, &mut calls);
    calls.formats
}

fn may_print(value: &Value, callees: &HashMap<ir::BindingId, Known>) -> bool {
    struct Calls<'a> {
        callees: &'a HashMap<ir::BindingId, Known>,
        found: bool,
    }

    impl ir::ReadVisitor for Calls<'_> {
        fn value(&mut self, value: &Value) {
            if let ValueKind::Call { callee, .. } = &value.node.value {
                self.found |= match callee {
                    Callee::Direct(id) => self
                        .callees
                        .get(id)
                        .is_none_or(|known| known.writes_stdout()),
                    Callee::Indirect(_) => true,
                };
            }
        }
    }

    let mut calls = Calls {
        callees,
        found: false,
    };
    ir::walk_value_ref(value, &mut calls);
    calls.found
}

fn is_macro_argument(value: &Value, macro_values: &ir::MacroValues) -> bool {
    macro_values.get(&value.node.id).is_some_and(|wraps| {
        wraps
            .iter()
            .any(|wrap| matches!(wrap, ir::MacroWrap::Argument { .. }))
    })
}

fn ascii_character(value: &Value, macro_values: &ir::MacroValues) -> Option<char> {
    struct Arguments<'a> {
        macro_values: &'a ir::MacroValues,
        found: bool,
    }

    impl ir::ReadVisitor for Arguments<'_> {
        fn value(&mut self, value: &Value) {
            self.found |= is_macro_argument(value, self.macro_values);
        }
    }

    let printed = u8::try_from(fold_integer(value)? & BigInt::from(0xff)).ok()?;
    let mut arguments = Arguments {
        macro_values,
        found: false,
    };
    ir::walk_value_ref(value, &mut arguments);
    (printed.is_ascii() && !arguments.found).then_some(printed.into())
}

fn literal_binding(value: &Value, macro_values: &ir::MacroValues) -> Option<ir::BindingId> {
    if is_macro_argument(value, macro_values) {
        return None;
    }
    match &value.node.value {
        ValueKind::ArrayDecay { place, .. } => match place.kind {
            PlaceKind::Binding(id) => Some(id),
            _ => None,
        },
        ValueKind::Copy { operand, .. }
        | ValueKind::Convert {
            kind: ConversionKind::PointerCast,
            operand,
            ..
        } => literal_binding(operand, macro_values),
        #[expect(
            slate::sensitive_wildcard,
            reason = "only direct string literals are formats"
        )]
        _ => None,
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
struct IntegerRange {
    width: u32,
    signed: bool,
}

impl IntegerRange {
    fn holds(self, other: Self) -> bool {
        match (self.signed, other.signed) {
            (true, false) => self.width > other.width,
            (false, true) => false,
            (true, true) | (false, false) => self.width >= other.width,
        }
    }
}

#[derive(Default)]
struct Specification<'f> {
    left: bool,
    plus: bool,
    zero: bool,
    width: u16,
    precision: Option<u16>,
    length: &'f str,
    conversion: char,
    rest: &'f str,
}

fn take_number(text: &str) -> Option<(u16, &str)> {
    let digits = text.len() - text.trim_start_matches(|c: char| c.is_ascii_digit()).len();
    let (number, rest) = text.split_at(digits);
    let value = if number.is_empty() {
        0
    } else {
        number.parse().ok()?
    };
    Some((value, rest))
}

fn specification(text: &str) -> Option<Specification<'_>> {
    let after_flags = text.trim_start_matches(['-', '+', '0']);
    let flags = &text[..text.len() - after_flags.len()];
    let (width, rest) = take_number(after_flags)?;
    let (precision, rest) = match rest.strip_prefix('.') {
        Some(rest) => take_number(rest).map(|(value, rest)| (Some(value), rest))?,
        None => (None, rest),
    };
    let length = ["hh", "h", "ll", "l", "j", "z", "t"]
        .into_iter()
        .find(|length| rest.starts_with(length))
        .unwrap_or("");
    let mut rest = rest[length.len()..].chars();
    Some(Specification {
        left: flags.contains('-'),
        plus: flags.contains('+'),
        zero: flags.contains('0'),
        width,
        precision,
        length,
        conversion: rest.next()?,
        rest: rest.as_str(),
    })
}

fn integer_conversion(
    specification: &Specification<'_>,
    argument: &Value,
    program: &Program<'_>,
    unit: UnitId,
) -> Option<PrintfInteger> {
    let (radix, signed) = match specification.conversion {
        'd' | 'i' => (PrintfRadix::Decimal, true),
        'u' => (PrintfRadix::Decimal, false),
        'x' => (PrintfRadix::LowerHex, false),
        'X' => (PrintfRadix::UpperHex, false),
        'o' => (PrintfRadix::Octal, false),
        _ => return None,
    };
    let target = &program.unit(unit).module.target;
    let (passed, printed) = match specification.length {
        "hh" => (target.int_width, 8),
        "h" => (target.int_width, target.short_width),
        "" => (target.int_width, target.int_width),
        "l" => (target.long_width, target.long_width),
        "ll" => (target.long_long_width, target.long_long_width),
        "j" => (64, 64),
        _ => (target.pointer_width, target.pointer_width),
    };
    if program.integer_type(unit, &argument.ty)?.width != passed || specification.plus && !signed {
        return None;
    }
    let zero = specification.zero && !specification.left;
    let (zero, width) = match specification.precision {
        None => (zero, specification.width),
        Some(1) => (false, specification.width),
        Some(precision) if !signed && precision > 1 && specification.width <= precision => {
            (true, precision)
        }
        Some(_) => return None,
    };
    let printed = IntegerRange {
        width: printed,
        signed,
    };
    let exact = radix != PrintfRadix::Decimal && printed.width == passed
        || printed.holds(program.integer_range(unit, argument)?)
        || nonnegative_integer_constant(argument)
            .is_some_and(|value| value < 1 << (printed.width - 1));
    Some(PrintfInteger {
        radix,
        left: specification.left && !zero,
        plus: specification.plus,
        zero,
        width,
        cast: (!exact).then(|| ir::NumericType::integer(printed.width, signed)),
    })
}

#[derive(Default)]
struct Pieces {
    arguments: Vec<usize>,
    pieces: Vec<PrintfPiece>,
}

impl Pieces {
    fn literal(&mut self, text: &str) {
        if text.is_empty() {
            return;
        }
        if let Some(PrintfPiece::Literal(literal)) = self.pieces.last_mut() {
            literal.push_str(text);
        } else {
            self.pieces.push(PrintfPiece::Literal(text.to_owned()));
        }
    }

    fn argument(&mut self, index: usize, piece: PrintfPiece) {
        self.arguments.push(index);
        self.pieces.push(piece);
    }

    fn text(
        &mut self,
        index: usize,
        specification: &Specification<'_>,
        text: PrintedText,
    ) -> Option<()> {
        if specification.plus || specification.zero || !specification.length.is_empty() {
            return None;
        }
        let width = specification.width;
        let mut precision = specification.precision;
        let text = match text {
            PrintedText::Constant(text) => {
                let shown = precision.take().map_or(text.len(), usize::from);
                let text = text.get(..shown.min(text.len()))?;
                if usize::from(width) <= text.len() {
                    self.literal(text);
                    return Some(());
                }
                PrintedText::Constant(text.to_owned())
            }
            text @ (PrintedText::Named { .. }
            | PrintedText::Choice(..)
            | PrintedText::Pointer
            | PrintedText::Byte) => text,
        };
        let counts_bytes = width > 0 || precision.is_some();
        if counts_bytes && !text.leaves().iter().all(|(_, text)| text.is_ascii()) {
            return None;
        }
        self.argument(
            index,
            PrintfPiece::Text(PrintfText {
                left: specification.left,
                width,
                precision,
                text,
            }),
        );
        Some(())
    }
}

fn utf8(bytes: &[u8]) -> Option<String> {
    std::str::from_utf8(bytes).ok().map(str::to_owned)
}

impl Program<'_> {
    fn integer_type(&self, unit: UnitId, ty: &ir::Type) -> Option<IntegerRange> {
        match self.resolve(unit, ty) {
            ir::Type::Bool => Some(IntegerRange {
                width: 1,
                signed: false,
            }),
            ir::Type::Numeric(ir::NumericType::Integer {
                width,
                signed,
                bit_precise: false,
            }) => Some(IntegerRange {
                width: *width,
                signed: *signed,
            }),
            #[expect(
                slate::sensitive_wildcard,
                reason = "printf integer conversions only take standard integer types"
            )]
            _ => None,
        }
    }

    fn integer_range(&self, unit: UnitId, value: &Value) -> Option<IntegerRange> {
        let own = self.integer_type(unit, &value.ty)?;
        let operand = match &value.node.value {
            ValueKind::Convert { operand, .. } | ValueKind::Copy { operand, .. } => {
                self.integer_range(unit, operand)
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "other values can take any value of their type"
            )]
            _ => None,
        };
        Some(operand.filter(|&range| own.holds(range)).unwrap_or(own))
    }

    fn reads_unaligned_place(&self, unit: UnitId, value: &Value) -> bool {
        match &value.node.value {
            ValueKind::Read { place, .. } => self.place_may_be_unaligned(unit, place),
            ValueKind::Copy { operand, .. } | ValueKind::Convert { operand, .. } => {
                self.reads_unaligned_place(unit, operand)
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "other values are computed by value"
            )]
            _ => false,
        }
    }

    fn place_may_be_unaligned(&self, unit: UnitId, place: &Place) -> bool {
        place.access.align.is_some()
            || match &place.kind {
                PlaceKind::Field {
                    base,
                    index,
                    bits: None,
                } => {
                    !self.field_aligned(unit, &base.ty, *index)
                        || self.place_may_be_unaligned(unit, base)
                }
                PlaceKind::ComplexPart { base, .. } => self.place_may_be_unaligned(unit, base),
                PlaceKind::Index { base, .. } | PlaceKind::Deref(base) => {
                    self.points_into_unaligned_place(unit, base)
                }
                PlaceKind::Binding(_)
                | PlaceKind::Field { bits: Some(_), .. }
                | PlaceKind::CompoundLiteral { .. }
                | PlaceKind::Temporary { .. }
                | PlaceKind::Lane { .. }
                | PlaceKind::Swizzle { .. } => false,
            }
    }

    fn points_into_unaligned_place(&self, unit: UnitId, pointer: &Value) -> bool {
        match &pointer.node.value {
            ValueKind::ArrayDecay { place, .. } | ValueKind::AddressOf(place) => {
                self.place_may_be_unaligned(unit, place)
            }
            ValueKind::Copy { operand, .. }
            | ValueKind::Convert { operand, .. }
            | ValueKind::PointerOffset {
                pointer: operand, ..
            } => self.points_into_unaligned_place(unit, operand),
            #[expect(
                slate::sensitive_wildcard,
                reason = "only follow direct place address expressions"
            )]
            _ => false,
        }
    }
}
