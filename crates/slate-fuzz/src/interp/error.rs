use miette::{Diagnostic, LabeledSpan};
use slate_ir::ast::Loc;
use std::fmt;
use thiserror::Error;

#[derive(Debug, Clone, Copy, PartialEq, Eq, Error)]
pub enum UbKind {
    #[error("The result is outside the signed integer range")]
    SignedOverflow,
    #[error("The divisor is zero")]
    DivisionByZero,
    #[error("The quotient is outside the signed integer range")]
    DivisionOverflow,
    #[error("The shift count is negative or at least the width of the operand")]
    ShiftAmount,
    #[error("The left operand of the left shift is negative")]
    NegativeShift,
    #[error("The left shift produces a result outside the allowed range")]
    ShiftOverflow,
    #[error("The floating-point value cannot be represented as the destination integer")]
    FloatToIntOverflow,
    #[error("The read uses uninitialized bytes or bits")]
    UninitializedRead,
    #[error("A modification is unsequenced relative to another access to the same object")]
    UnsequencedAccess,
    #[error("The caller needs a value, but the function returned none")]
    MissingReturn,
    #[error("Control reached an operation declared unreachable")]
    Unreachable,
    #[error("The operation dereferences a null pointer")]
    NullDeref,
    #[error("The access is outside the bounds of the object")]
    OutOfBounds,
    #[error("The access refers to an object whose lifetime has ended")]
    UseAfterScope,
    #[error("The pointer does not designate a valid object or function for this operation")]
    InvalidPointer,
    #[error("Pointer arithmetic produced a pointer outside the object and its one-past position")]
    PointerOverflow,
    #[error("The pointers do not refer into the same object")]
    PointerDifference,
    #[error("The operation writes to a read-only object")]
    ReadOnlyWrite,
    #[error("The operation requires an active variadic argument list")]
    InvalidVaList,
    #[error("The requested type is incompatible with the next promoted argument type")]
    VariadicArgumentType,
    #[error("There are no variadic arguments left to read")]
    VariadicArgumentsExhausted,
    #[error("The length of the variable-length array is not positive")]
    ArrayExtent,
    #[error("The compiler was told that this condition always holds")]
    FalseAssumption,
    #[error("The function is not defined for this argument")]
    BuiltinArgument,
    #[error("The source and the destination of the copy overlap")]
    OverlappingCopy,
    #[error("The pointer was not returned by an allocation function")]
    InvalidFree,
    #[error("The jump buffer does not name a setjmp call in an active function")]
    InvalidJump,
    #[error("Two threads access the same memory without synchronization")]
    DataRace,
    #[error("The thread count, chunk size, bounds or step of the parallel construct is invalid")]
    ParallelLoop,
    #[error("The threads of the team do not reach the same worksharing constructs")]
    TeamMismatch,
    #[error("The result is outside the range of the fixed-point type")]
    FixedPointOverflow,
}

impl UbKind {
    fn code(self) -> &'static str {
        match self {
            Self::SignedOverflow => "signed-overflow",
            Self::DivisionByZero => "division-by-zero",
            Self::DivisionOverflow => "division-overflow",
            Self::ShiftAmount => "shift-amount",
            Self::NegativeShift => "negative-shift",
            Self::ShiftOverflow => "shift-overflow",
            Self::FloatToIntOverflow => "float-to-int-overflow",
            Self::UninitializedRead => "uninitialized-read",
            Self::UnsequencedAccess => "unsequenced-access",
            Self::MissingReturn => "missing-return",
            Self::Unreachable => "unreachable",
            Self::NullDeref => "null-deref",
            Self::OutOfBounds => "out-of-bounds",
            Self::UseAfterScope => "use-after-scope",
            Self::InvalidPointer => "invalid-pointer",
            Self::PointerOverflow => "pointer-overflow",
            Self::PointerDifference => "pointer-difference",
            Self::ReadOnlyWrite => "readonly-write",
            Self::InvalidVaList => "invalid-va-list",
            Self::VariadicArgumentType => "variadic-argument-type",
            Self::VariadicArgumentsExhausted => "variadic-arguments-exhausted",
            Self::ArrayExtent => "array-extent",
            Self::FalseAssumption => "false-assumption",
            Self::BuiltinArgument => "builtin-argument",
            Self::OverlappingCopy => "overlapping-copy",
            Self::InvalidFree => "invalid-free",
            Self::InvalidJump => "invalid-jump",
            Self::DataRace => "data-race",
            Self::ParallelLoop => "parallel-loop",
            Self::TeamMismatch => "team-mismatch",
            Self::FixedPointOverflow => "fixed-point-overflow",
        }
    }
}

#[derive(Debug, Clone, Error)]
pub enum Stop {
    #[error("ub {} in {}", kind.code(), at.op)]
    Ub {
        #[source]
        kind: UbKind,
        at: Site,
    },
    #[error("trap in {}", at.op)]
    Trap { at: Site },
    #[error("unsupported: {0}")]
    Unsupported(String),
    #[error("unspecified: {0}")]
    Unspecified(String),
    #[error("{0}")]
    Exit(ExitStatus),
    #[error("longjmp")]
    Longjmp { point: usize, result: i32 },
    #[error("unwinding for exception {code:#010x}")]
    Unwind { target: usize, code: u32 },
    #[error("out of fuel")]
    OutOfFuel,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ExitStatus {
    Abort,
    Code(i32),
    Exception(u32),
}

impl fmt::Display for ExitStatus {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            Self::Abort => f.write_str("abort"),
            Self::Code(code) => write!(f, "exit {code}"),
            Self::Exception(code) => write!(f, "unhandled exception {code:#010x}"),
        }
    }
}

#[derive(Debug, Clone)]
pub struct Site {
    pub op: String,
    pub loc: Option<Loc>,
}

impl Stop {
    pub(crate) fn location(&self) -> Option<Loc> {
        match self {
            Self::Ub { at, .. } | Self::Trap { at } => at.loc,
            Self::Unsupported(_)
            | Self::Unspecified(_)
            | Self::Exit(_)
            | Self::Unwind { .. }
            | Self::Longjmp { .. }
            | Self::OutOfFuel => None,
        }
    }
}

impl Diagnostic for Stop {
    fn code(&self) -> Option<Box<dyn fmt::Display + '_>> {
        Some(Box::new(match self {
            Self::Ub { .. } => "slate_fuzz::undefined_behavior",
            Self::Trap { .. } => "slate_fuzz::trap",
            Self::Unsupported(_) => "slate_fuzz::unsupported",
            Self::Unspecified(_) => "slate_fuzz::unspecified",
            Self::Exit(_) => "slate_fuzz::exit",
            Self::Unwind { .. } | Self::Longjmp { .. } => "slate_fuzz::unwind",
            Self::OutOfFuel => "slate_fuzz::out_of_fuel",
        }))
    }

    fn help(&self) -> Option<Box<dyn fmt::Display + '_>> {
        match self {
            Self::OutOfFuel => Some(Box::new(
                "Execution exceeded the interpreter's step or call-depth limit.",
            )),
            _ => None,
        }
    }

    fn labels(&self) -> Option<Box<dyn Iterator<Item = LabeledSpan> + '_>> {
        let loc = self.location()?;
        let label = LabeledSpan::new_primary_with_span(None, (loc.offset, loc.length));
        Some(Box::new(std::iter::once(label)))
    }
}
