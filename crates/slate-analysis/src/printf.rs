use foldhash::HashMap;
use slate_ir::{self as ir, Callee, ConversionKind, Place, PlaceKind, Value, ValueKind};
use slate_parser::ast::NodeId;

use crate::identity::Known;
use crate::nonnegative_integer_constant;
use crate::program::{Program, UnitId};

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct PrintfFormat {
    pub pieces: Vec<PrintfPiece>,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum PrintfPiece {
    Literal(String),
    Integer(PrintfInteger),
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
    module: &ir::Module,
    callees: &HashMap<ir::BindingId, Known>,
    literals: &HashMap<ir::BindingId, Vec<u8>>,
    c_stdout_pending: bool,
) -> HashMap<NodeId, PrintfFormat> {
    struct Calls<'a, 'm> {
        program: &'a Program<'m>,
        unit: UnitId,
        module: &'a ir::Module,
        callees: &'a HashMap<ir::BindingId, Known>,
        literals: &'a HashMap<ir::BindingId, Vec<u8>>,
        c_stdout_pending: bool,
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
            if self.callees.get(callee) != Some(&Known::Printf) {
                return;
            }
            let Some((format, args)) = arguments.split_first() else {
                return;
            };
            let Some(plan) = literal_binding(format, &self.module.macro_values)
                .and_then(|id| self.literals.get(&id))
                .and_then(|literal| integer_format(literal, args, self.program, self.unit))
            else {
                return;
            };
            if !args
                .iter()
                .any(|arg| self.program.reads_unaligned_place(self.unit, arg))
                && !(self.c_stdout_pending && args.iter().any(|arg| may_print(arg, self.callees)))
            {
                self.formats.insert(call.node.id, plan);
            }
        }
    }

    if !callees.values().any(|known| *known == Known::Printf) {
        return HashMap::default();
    }
    let mut calls = Calls {
        program,
        unit,
        module,
        callees,
        literals,
        c_stdout_pending,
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

fn literal_binding(value: &Value, macro_values: &ir::MacroValues) -> Option<ir::BindingId> {
    if macro_values.get(&value.node.id).is_some_and(|wraps| {
        wraps
            .iter()
            .any(|wrap| matches!(wrap, ir::MacroWrap::Argument { .. }))
    }) {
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

fn integer_format(
    bytes: &[u8],
    arguments: &[Value],
    program: &Program<'_>,
    unit: UnitId,
) -> Option<PrintfFormat> {
    if bytes.contains(&0) {
        return None;
    }
    let mut rest = std::str::from_utf8(bytes).ok()?;
    let mut arguments = arguments.iter();
    let mut pieces = Vec::new();
    let mut literal = String::new();
    while let Some((text, conversion)) = rest.split_once('%') {
        literal.push_str(text);
        if let Some(after) = conversion.strip_prefix('%') {
            literal.push('%');
            rest = after;
            continue;
        }
        let specification = specification(conversion)?;
        let integer = integer_conversion(&specification, arguments.next()?, program, unit)?;
        if !literal.is_empty() {
            pieces.push(PrintfPiece::Literal(std::mem::take(&mut literal)));
        }
        pieces.push(PrintfPiece::Integer(integer));
        rest = specification.rest;
    }
    literal.push_str(rest);
    if !literal.is_empty() {
        pieces.push(PrintfPiece::Literal(literal));
    }
    arguments
        .next()
        .is_none()
        .then_some(PrintfFormat { pieces })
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
