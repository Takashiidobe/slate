#![feature(register_tool)]
#![register_tool(slate)]
#![deny(
    clippy::unwrap_used,
    clippy::expect_used,
    clippy::panic,
    clippy::unreachable,
    clippy::todo,
    clippy::unimplemented,
    clippy::disallowed_macros
)]

mod abi;
mod asm;
pub mod ast;
mod atomic;
mod c_types;
pub mod charset;
mod code_pages;
mod comments;
pub mod const_expr;
pub mod ctype;
mod declarations;
pub mod flavor;
mod gnu_charsets;
mod macro_strip;
pub mod options;
pub mod parse;
pub mod target;
pub mod target_info;
pub mod target_registry;
pub mod validate;
pub use macro_strip::{strip_all_macro_structure, strip_all_macro_structure_in_value};
mod visit;
pub use visit::{
    CaptureKind, ReadVisitor, Visitor, for_each_function_ref, for_each_inner_function, walk_body,
    walk_body_with_macros, walk_function_body, walk_function_body_ref,
    walk_function_body_with_macros, walk_function_body_with_macros_ref, walk_function_value,
    walk_function_value_with_macros, walk_function_value_with_macros_ref, walk_module_ref,
    walk_place, walk_place_ref, walk_statements_ref, walk_value, walk_value_ref,
    walk_value_with_macros,
};
mod module;
mod module_print;
mod names;
mod numeric;

pub use abi::{
    AbiChunk, AbiConvention, AbiPass, AbiSignature, CallConv, SkippedRegisters, VaClass,
    VaConvention, VaPassing,
};
pub use asm::{
    AsmAccess, AsmClobber, AsmConstraint, AsmConstraintAlternative, AsmConstraintLocation,
    AsmConstraintModifier, AsmDialect, AsmDirection, AsmMemory, AsmOperand, AsmOperandClass,
    AsmOperandKind, AsmOptions, AsmPiece, AsmRegister, AsmRegisterClass, AsmRegisterView,
    AsmRejectReason, AsmRejection, AsmSymbol, AsmTiedInput, InlineAsm,
};
pub use atomic::{Atomicity, CompareExchangeForm, FenceScope, MemoryOrder, SyncScope, Weakness};
pub use c_types::CTypeTable;
pub use comments::{Comments, Detached, OwnedComments, Sibling};
pub use declarations::{
    Access, AggregateMember, AggregateTarget, ArrayExtent, ArrayParameter, AutoInit,
    BitFieldAccess, BitFieldUnit, Enumerator, Field, Global, Parameter, Parameters, PatternFill,
    Place, PlaceKind, RecordKind, RecordLayout, ReverseOrder, StorageDuration, TypeDefinition,
    TypeDefinitionKind, TypeId, Variable,
};
pub use module::{
    AllocaLayout, Comment, Deallocator, DllStorage, Evaluation, Fallthrough, Function,
    FunctionSemantics, HoistedRun, Inlining, Linkage, LiteralKind, LiteralSpelling,
    LiteralSpellings, MachineCodegen, MacroValues, MacroWrap, MemoryEffects, Metadata, Module,
    NestedCapture, NestedFunction, OmpFor, OmpLoop, OmpParallel, OmpPrivate, OmpSchedule,
    OmpScheduleKind, OmpScheduleModifier, OmpShared, SehHandler, SehIntrinsic, Statement,
    SymbolAttributes, TargetFeature, TlsModel, Visibility, WrittenCast,
};

pub use names::{Binding, BindingId, BindingKind, Reference};

use crate::ast::{MacroInvocations, Span};
pub use numeric::{
    ArithOp, ArithSema, CompareOp, ComplexRange, Contraction, ConversionKind, ConversionReason,
    ConversionSema, Exceptions, Fits, FixedOverflow, FixedPointType, FixedRounding, FloatClassTest,
    FloatType, FloatingSemantics, LogicalOp, Number, NumericDomain, NumericType, Overflow,
    PointerSpace, Rounding, ShiftFill, Type, UbPolicy, UnaryArithOp, VariableExtent,
};
use rustc_apfloat::{
    Float,
    ieee::{BFloat, Half, Quad, X87DoubleExtended},
};
use std::fmt;

#[derive(Debug, Clone)]
pub struct Value {
    pub ty: Type,
    pub node: Span<ValueKind>,
}

#[derive(Debug, Clone)]
pub enum Callee {
    Direct(BindingId),
    Indirect(Box<Value>),
}

#[derive(Debug, Clone)]
pub struct BlockLiteral {
    pub function: Function,
    pub captures: Vec<BlockCapture>,
}

#[derive(Debug, Clone)]
pub struct BlockCapture {
    pub id: BindingId,
    pub ty: Type,
    pub by_reference: bool,
}

impl BlockCapture {
    pub fn kind(&self) -> CaptureKind {
        if self.by_reference {
            CaptureKind::Escape
        } else {
            CaptureKind::Read
        }
    }
}

#[derive(Debug, Clone)]
pub enum OverflowResult {
    Store(Place),
    Discard(Type),
}

impl OverflowResult {
    pub fn ty(&self) -> &Type {
        match self {
            Self::Store(place) => &place.ty,
            Self::Discard(ty) => ty,
        }
    }

    pub fn place(&self) -> Option<&Place> {
        match self {
            Self::Store(place) => Some(place),
            Self::Discard(_) => None,
        }
    }

    pub fn place_mut(&mut self) -> Option<&mut Place> {
        match self {
            Self::Store(place) => Some(place),
            Self::Discard(_) => None,
        }
    }
}

#[derive(Debug, Clone)]
#[slate::sensitive]
pub enum ValueKind {
    Constant(Number),
    LayoutQuery {
        query: LayoutQuery,
        amount: u64,
    },
    Copy {
        operand: Box<Value>,
        reason: ConversionReason,
    },
    Null,
    LabelAddress(BindingId),
    Seh(SehIntrinsic),
    Void,
    CodeUnits(Vec<u32>),
    Aggregate {
        members: Vec<AggregateMember>,
        zero_fill: bool,
    },
    ArrayDecay {
        place: Place,
        length: Option<u64>,
    },
    FunctionDecay {
        place: Place,
    },
    Store {
        place: Place,
        value: Box<Value>,
        ordering: Option<Atomicity>,
    },
    Update {
        place: Place,
        computation: Box<Value>,
        postfix: bool,
        ordering: Option<Atomicity>,
    },
    CompareExchange {
        place: Place,
        expected: Box<Value>,
        desired: Box<Value>,
        success: MemoryOrder,
        failure: MemoryOrder,
        sync_scope: SyncScope,
        weak: Weakness,
        form: CompareExchangeForm,
    },
    Fence {
        ordering: Atomicity,
        scope: FenceScope,
    },
    Assert {
        condition: Option<Box<Value>>,
        message: Option<String>,
        debug_only: bool,
    },
    OldValue,
    PointerOffset {
        pointer: Box<Value>,
        amount: Box<Value>,
        subtract: bool,
        element: Type,
        overflow: Overflow,
    },
    PointerDifference {
        left: Box<Value>,
        right: Box<Value>,
        element: Type,
    },
    Conditional {
        condition: Box<Value>,
        then_value: Box<Value>,
        else_value: Box<Value>,
    },
    Sequence {
        left: Box<Value>,
        right: Box<Value>,
    },
    Call {
        callee: Callee,
        signature: Type,
        abi: AbiSignature,
        arguments: Vec<Value>,
    },
    Read {
        place: Place,
        ordering: Option<Atomicity>,
    },
    AddressOf(Place),
    VaArg {
        list: Place,
        convention: VaConvention,
        passing: VaPassing,
    },
    StatementExpression(Box<Evaluation>),
    Block(Box<BlockLiteral>),
    Capture {
        id: BindingId,
        extent: Box<Value>,
        value: Box<Value>,
    },
    VaStart {
        list: Place,
        convention: VaConvention,
    },
    VaEnd {
        list: Place,
        convention: VaConvention,
    },
    VaCopy {
        destination: Place,
        source: Place,
        convention: VaConvention,
    },
    Convert {
        kind: ConversionKind,
        operand: Box<Value>,
        reason: ConversionReason,
        semantics: ConversionSema,
    },
    Arith {
        op: ArithOp,
        left: Box<Value>,
        right: Box<Value>,
        semantics: ArithSema,
    },
    Overflow {
        op: ArithOp,
        left: Box<Value>,
        right: Box<Value>,
        result: OverflowResult,
    },
    Unary {
        op: UnaryArithOp,
        operand: Box<Value>,
        semantics: ArithSema,
    },
    Compare {
        op: CompareOp,
        left: Box<Value>,
        right: Box<Value>,
        exceptions: Option<Exceptions>,
        reason: Option<ConversionReason>,
    },
    Logical {
        op: LogicalOp,
        left: Box<Value>,
        right: Box<Value>,
    },
    FloatClass {
        test: FloatClassTest,
        operand: Box<Value>,
    },
    Lane {
        vector: Box<Value>,
        index: Box<Value>,
    },
    Shuffle {
        left: Box<Value>,
        right: Option<Box<Value>>,
        mask: ShuffleMask,
    },
    Intrinsic {
        name: String,
        arguments: Vec<Value>,
    },
}

#[derive(Debug, Clone)]
pub enum LayoutQuery {
    SizeOf {
        ty: Type,
        c: crate::ctype::QualType,
    },
    AlignOf {
        ty: Type,
        c: crate::ctype::QualType,
    },
    OffsetOf {
        ty: Type,
        c: crate::ctype::QualType,
        members: Vec<String>,
    },
}

#[derive(Debug, Clone)]
pub enum ShuffleMask {
    Lanes(Vec<Option<u32>>),
    Dynamic(Box<Value>),
}

impl fmt::Display for Value {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        self.format(f, false, Annotations::default(), false)
    }
}

#[derive(Clone, Copy, Default)]
pub struct Annotations<'a> {
    pub metadata: Option<&'a Metadata>,
    pub macros: Option<&'a MacroInvocations>,
    pub sequencing: bool,
    pub(crate) block_functions: Option<&'a std::cell::RefCell<Vec<String>>>,
}

impl Annotations<'_> {
    pub(crate) fn within_place(self) -> Self {
        Self {
            sequencing: self.sequencing,
            ..Self::default()
        }
    }
}

pub struct DisplayValue<'a> {
    value: &'a Value,
    show_spans: bool,
    metadata: Annotations<'a>,
    compact: bool,
}

impl fmt::Display for DisplayValue<'_> {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        self.value
            .format(f, self.show_spans, self.metadata, self.compact)
    }
}

impl DisplayValue<'_> {
    pub(crate) fn with_compact(mut self, compact: bool) -> Self {
        self.compact = compact;
        self
    }
}

impl Value {
    pub fn display(&self, show_spans: bool) -> DisplayValue<'_> {
        DisplayValue {
            value: self,
            show_spans,
            metadata: Annotations::default(),
            compact: false,
        }
    }

    pub fn display_metadata<'a>(
        &'a self,
        show_spans: bool,
        metadata: Annotations<'a>,
    ) -> DisplayValue<'a> {
        DisplayValue {
            value: self,
            show_spans,
            metadata,
            compact: false,
        }
    }

    fn format(
        &self,
        f: &mut fmt::Formatter<'_>,
        show_spans: bool,
        metadata: Annotations<'_>,
        compact: bool,
    ) -> fmt::Result {
        match &self.node.value {
            ValueKind::Copy { operand, reason } => write!(
                f,
                "copy<{}, reason={}>({})",
                self.ty,
                reason,
                operand
                    .display_metadata(show_spans, metadata)
                    .with_compact(compact)
            ),
            ValueKind::CodeUnits(units) => write!(f, "code_units<{}>({units:?})", self.ty),
            ValueKind::Aggregate { members, zero_fill } => {
                write!(f, "aggregate<{}, zero_fill={zero_fill}>(", self.ty)?;
                for (position, member) in members.iter().enumerate() {
                    if position > 0 {
                        f.write_str(", ")?;
                    }
                    write!(
                        f,
                        "{} = {}",
                        member.target,
                        member
                            .value
                            .display_metadata(show_spans, metadata)
                            .with_compact(compact)
                    )?;
                }
                f.write_str(")")
            }
            ValueKind::ArrayDecay { place, length } => {
                write!(
                    f,
                    "array_decay<{}, length={length:?}>({})",
                    self.ty,
                    place.display_mode(compact, metadata)
                )
            }
            ValueKind::FunctionDecay { place } => {
                write!(
                    f,
                    "function_decay<{}>({})",
                    self.ty,
                    place.display_mode(compact, metadata)
                )
            }
            ValueKind::OldValue => write!(f, "old<{}>", self.ty),
            ValueKind::PointerOffset {
                pointer,
                amount,
                subtract,
                element,
                overflow,
            } => {
                write!(f, "ptr_offset<{}, subtract={subtract}", self.ty)?;
                if !compact {
                    write!(f, ", element={element}")?;
                    format_overflow(f, *overflow)?;
                }
                write!(
                    f,
                    ">({}, {})",
                    pointer
                        .display_metadata(show_spans, metadata)
                        .with_compact(compact),
                    amount
                        .display_metadata(show_spans, metadata)
                        .with_compact(compact)
                )
            }
            ValueKind::PointerDifference {
                left,
                right,
                element,
            } => {
                write!(f, "ptr_diff<{}", self.ty)?;
                if !compact {
                    write!(f, ", element={element}, same_array=required, overflow=ub")?;
                }
                write!(
                    f,
                    ">({}, {})",
                    left.display_metadata(show_spans, metadata)
                        .with_compact(compact),
                    right
                        .display_metadata(show_spans, metadata)
                        .with_compact(compact)
                )
            }
            ValueKind::Store {
                place,
                value,
                ordering,
            } => {
                write!(f, "store<{}{}", self.ty, place.access)?;
                atomic::format_ordering(f, ordering.as_ref(), compact)?;
                write!(
                    f,
                    ">({}, {})",
                    place.display_mode(compact, metadata),
                    value
                        .display_metadata(show_spans, metadata)
                        .with_compact(compact)
                )
            }
            ValueKind::Update {
                place,
                computation,
                postfix,
                ordering,
            } => {
                write!(
                    f,
                    "update<{}, result={}{}",
                    self.ty,
                    if *postfix { "old" } else { "new" },
                    place.access
                )?;
                atomic::format_ordering(f, ordering.as_ref(), compact)?;
                write!(
                    f,
                    ">({}, {})",
                    place.display_mode(compact, metadata),
                    computation
                        .display_metadata(show_spans, metadata)
                        .with_compact(compact)
                )
            }
            ValueKind::CompareExchange {
                place,
                expected,
                desired,
                success,
                failure,
                sync_scope,
                weak,
                form,
            } => write!(
                f,
                "compare_exchange<{}{}, form={form}, weak={}, success={}, failure={}{}>({}, {}, {})",
                place.ty,
                place.access,
                weak.display_mode(compact),
                success.display_mode(compact),
                failure.display_mode(compact),
                atomic::SyncScopeAttribute(sync_scope, compact),
                place.display_mode(compact, metadata),
                expected
                    .display_metadata(show_spans, metadata)
                    .with_compact(compact),
                desired
                    .display_metadata(show_spans, metadata)
                    .with_compact(compact)
            ),
            ValueKind::Fence { ordering, scope } => write!(
                f,
                "fence<scope={scope}, order={}{}>",
                ordering.order.display_mode(compact),
                atomic::SyncScopeAttribute(&ordering.scope, compact)
            ),
            ValueKind::Assert {
                condition,
                message,
                debug_only,
            } => {
                f.write_str(if *debug_only {
                    "debug_assert("
                } else {
                    "assert("
                })?;
                match condition {
                    Some(condition) => write!(
                        f,
                        "{}",
                        condition
                            .display_metadata(show_spans, metadata)
                            .with_compact(compact)
                    )?,
                    None => f.write_str("false")?,
                }
                if let Some(message) = message {
                    write!(f, ", {message:?}")?;
                }
                f.write_str(")")
            }
            ValueKind::Conditional {
                condition,
                then_value,
                else_value,
            } => write!(
                f,
                "conditional<{}>({}, {}, {})",
                self.ty,
                condition
                    .display_metadata(show_spans, metadata)
                    .with_compact(compact),
                then_value
                    .display_metadata(show_spans, metadata)
                    .with_compact(compact),
                else_value
                    .display_metadata(show_spans, metadata)
                    .with_compact(compact)
            ),
            ValueKind::Sequence { left, right } => write!(
                f,
                "sequence<{}>({}, {})",
                self.ty,
                left.display_metadata(show_spans, metadata)
                    .with_compact(compact),
                right
                    .display_metadata(show_spans, metadata)
                    .with_compact(compact)
            ),
            ValueKind::Call {
                callee,
                signature,
                abi,
                arguments,
            } => {
                write!(f, "call<{}", self.ty)?;
                if !compact {
                    write!(f, ", signature={signature}")?;
                }
                if abi.has_nontrivial_pass() {
                    write!(f, ", abi={abi}")?;
                }
                f.write_str(">(")?;
                match callee {
                    Callee::Direct(id) => write!(f, "%{}", id.0)?,
                    Callee::Indirect(value) => write!(
                        f,
                        "{}",
                        value
                            .display_metadata(show_spans, metadata)
                            .with_compact(compact)
                    )?,
                }
                for argument in arguments {
                    write!(
                        f,
                        ", {}",
                        argument
                            .display_metadata(show_spans, metadata)
                            .with_compact(compact)
                    )?;
                }
                f.write_str(")")
            }
            ValueKind::LabelAddress(id) => write!(f, "label_addr<{}>(%{})", self.ty, id.0),
            ValueKind::Seh(intrinsic) => write!(f, "{intrinsic}<{}>()", self.ty),
            ValueKind::Void => f.write_str("void"),
            ValueKind::Null => write!(f, "null<{}>", self.ty),
            ValueKind::Read { place, ordering } => {
                write!(f, "read<{}{}", place.ty, place.access)?;
                atomic::format_ordering(f, ordering.as_ref(), compact)?;
                write!(f, ">({})", place.display_mode(compact, metadata))
            }
            ValueKind::VaArg {
                list,
                convention,
                passing,
            } => write!(
                f,
                "va_arg<{}{}{passing}>({})",
                self.ty,
                va_convention_suffix(*convention),
                list.display_mode(compact, metadata)
            ),
            ValueKind::StatementExpression(evaluation) => write!(
                f,
                "statement_expression<{}, statements={}>({})",
                self.ty,
                evaluation.statements.len(),
                evaluation
                    .value
                    .display_metadata(show_spans, metadata)
                    .with_compact(compact)
            ),
            ValueKind::Block(block) => {
                write!(
                    f,
                    "block_literal<{}, %{}, captures=[",
                    self.ty, block.function.id.0
                )?;
                for (index, capture) in block.captures.iter().enumerate() {
                    if index > 0 {
                        f.write_str(", ")?;
                    }
                    write!(
                        f,
                        "%{}{}",
                        capture.id.0,
                        if capture.by_reference { " byref" } else { "" }
                    )?;
                }
                f.write_str("]>")?;
                if let Some(pending) = metadata.block_functions {
                    let rendered = module_print::block_function(block, metadata, compact);
                    pending.borrow_mut().push(rendered);
                }
                Ok(())
            }
            ValueKind::Capture { id, extent, value } => write!(
                f,
                "capture<%{}>({}, {})",
                id.0,
                extent
                    .display_metadata(show_spans, metadata)
                    .with_compact(compact),
                value
                    .display_metadata(show_spans, metadata)
                    .with_compact(compact)
            ),
            ValueKind::VaStart { list, convention } => write!(
                f,
                "va_start{}({})",
                va_convention_marker(*convention),
                list.display_mode(compact, metadata)
            ),
            ValueKind::VaEnd { list, convention } => write!(
                f,
                "va_end{}({})",
                va_convention_marker(*convention),
                list.display_mode(compact, metadata)
            ),
            ValueKind::VaCopy {
                destination,
                source,
                convention,
            } => write!(
                f,
                "va_copy{}({}, {})",
                va_convention_marker(*convention),
                destination.display_mode(compact, metadata),
                source.display_mode(compact, metadata)
            ),
            ValueKind::AddressOf(place) => {
                write!(
                    f,
                    "addr_of<{}>({})",
                    self.ty,
                    place.display_mode(compact, metadata)
                )
            }
            ValueKind::LayoutQuery {
                query: LayoutQuery::SizeOf { ty, .. },
                amount,
            } => write!(f, "size_of<{}, {ty}>({amount})", self.ty),
            ValueKind::LayoutQuery {
                query: LayoutQuery::AlignOf { ty, .. },
                amount,
            } => write!(f, "align_of<{}, {ty}>({amount})", self.ty),
            ValueKind::LayoutQuery {
                query: LayoutQuery::OffsetOf { ty, members, .. },
                amount,
            } => write!(
                f,
                "offset_of<{}, {ty}, {}>({amount})",
                self.ty,
                members.join(".")
            ),
            ValueKind::Constant(Number::Bool(value)) => write!(f, "const<{}>({value})", self.ty),
            ValueKind::Constant(Number::Integer(value)) => write!(f, "const<{}>({value})", self.ty),
            ValueKind::Constant(Number::SignedInteger(value)) => {
                write!(f, "const<{}>({value})", self.ty)
            }
            ValueKind::Constant(Number::DecimalFloat(digits)) => {
                write!(f, "const<{}>({digits})", self.ty)
            }
            ValueKind::Constant(Number::FloatBits(bits)) => {
                write!(f, "const<{}>({})", self.ty, float_text(&self.ty, *bits))
            }
            ValueKind::Convert {
                kind,
                operand,
                reason,
                semantics,
            } => {
                write!(f, "{kind}<{}", self.ty)?;
                if !compact {
                    write!(f, ", reason={reason}")?;
                }
                match semantics {
                    _ if compact => {}
                    ConversionSema::Exact => {}
                    ConversionSema::Fits(fits) => write!(
                        f,
                        ", fits={}",
                        match fits {
                            Fits::Always => "always",
                            Fits::Unknown => "unknown",
                        }
                    )?,
                    ConversionSema::IntToFloat { exact, floating } => {
                        write!(f, ", exact={exact}")?;
                        format_floating(f, *floating)?;
                    }
                    ConversionSema::Floating(floating) => format_floating(f, *floating)?,
                    ConversionSema::Exceptions(exceptions) => write!(
                        f,
                        ", out_of_range=ub, exceptions={}",
                        exceptions_name(*exceptions)
                    )?,
                    ConversionSema::FixedPoint { overflow, rounding } => {
                        write!(f, ", overflow={overflow}, rounding={rounding}")?;
                    }
                }
                write!(
                    f,
                    ">({})",
                    operand
                        .display_metadata(show_spans, metadata)
                        .with_compact(compact)
                )
            }
            ValueKind::Arith {
                op,
                left,
                right,
                semantics,
            } => {
                write!(f, "{op}")?;
                self.format_semantics(f, *semantics, compact)?;
                write!(
                    f,
                    "({}, {})",
                    left.display_metadata(show_spans, metadata)
                        .with_compact(compact),
                    right
                        .display_metadata(show_spans, metadata)
                        .with_compact(compact)
                )
            }
            ValueKind::Shuffle { left, right, mask } => {
                let mask = match mask {
                    ShuffleMask::Lanes(lanes) => {
                        let lanes: Vec<String> = lanes
                            .iter()
                            .map(|lane| match lane {
                                Some(lane) => lane.to_string(),
                                None => "undef".to_owned(),
                            })
                            .collect();
                        format!("[{}]", lanes.join(", "))
                    }
                    ShuffleMask::Dynamic(mask) => format!(
                        "dynamic({})",
                        mask.display_metadata(show_spans, metadata)
                            .with_compact(compact)
                    ),
                };
                write!(f, "shuffle<{}, mask={mask}>(", self.ty)?;
                write!(
                    f,
                    "{}",
                    left.display_metadata(show_spans, metadata)
                        .with_compact(compact)
                )?;
                if let Some(right) = right {
                    write!(
                        f,
                        ", {}",
                        right
                            .display_metadata(show_spans, metadata)
                            .with_compact(compact)
                    )?;
                }
                f.write_str(")")
            }
            ValueKind::Intrinsic { name, arguments } => {
                write!(f, "intrinsic<{}, {name}>(", self.ty)?;
                for (index, argument) in arguments.iter().enumerate() {
                    if index > 0 {
                        f.write_str(", ")?;
                    }
                    write!(
                        f,
                        "{}",
                        argument
                            .display_metadata(show_spans, metadata)
                            .with_compact(compact)
                    )?;
                }
                f.write_str(")")
            }
            ValueKind::Lane { vector, index } => write!(
                f,
                "lane<{}>({}, {})",
                self.ty,
                vector
                    .display_metadata(show_spans, metadata)
                    .with_compact(compact),
                index
                    .display_metadata(show_spans, metadata)
                    .with_compact(compact)
            ),
            ValueKind::FloatClass { test, operand } => write!(
                f,
                "float_class<{}, test={test}>({})",
                self.ty,
                operand
                    .display_metadata(show_spans, metadata)
                    .with_compact(compact)
            ),
            ValueKind::Overflow {
                op,
                left,
                right,
                result,
            } => {
                let left = left
                    .display_metadata(show_spans, metadata)
                    .with_compact(compact);
                let right = right
                    .display_metadata(show_spans, metadata)
                    .with_compact(compact);
                match result {
                    OverflowResult::Store(place) => {
                        write!(f, "overflow_{op}<{}>({left}, {right}, {place})", self.ty)
                    }
                    OverflowResult::Discard(ty) => write!(
                        f,
                        "overflow_{op}<{}, result={ty}>({left}, {right})",
                        self.ty
                    ),
                }
            }
            ValueKind::Unary {
                op,
                operand,
                semantics,
            } => {
                write!(f, "{op}")?;
                self.format_semantics(f, *semantics, compact)?;
                write!(
                    f,
                    "({})",
                    operand
                        .display_metadata(show_spans, metadata)
                        .with_compact(compact)
                )
            }
            ValueKind::Compare {
                op,
                left,
                right,
                exceptions,
                reason,
            } => {
                write!(f, "{op}<{}", left.ty)?;
                if let Type::Vector { .. } = self.ty {
                    write!(f, ", result={}", self.ty)?;
                }
                if let Some(reason) = reason.filter(|_| !compact) {
                    write!(f, ", reason={reason}")?;
                }
                if let Some(exceptions) = exceptions.filter(|_| !compact) {
                    write!(f, ", exceptions={}", exceptions_name(exceptions))?;
                }
                write!(
                    f,
                    ">({}, {})",
                    left.display_metadata(show_spans, metadata)
                        .with_compact(compact),
                    right
                        .display_metadata(show_spans, metadata)
                        .with_compact(compact)
                )
            }
            ValueKind::Logical { op, left, right } => write!(
                f,
                "{op}<{}>({}, {})",
                self.ty,
                left.display_metadata(show_spans, metadata)
                    .with_compact(compact),
                right
                    .display_metadata(show_spans, metadata)
                    .with_compact(compact)
            ),
        }?;
        module_print::metadata(f, metadata, self.node.id)?;
        module_print::macro_sites(f, metadata, &self.node)?;
        module_print::sequencing(f, metadata, "sequencing", &self.node)?;
        if show_spans {
            module_print::locations(f, self.node.spelling, self.node.expansion)?;
        }
        Ok(())
    }

    fn format_semantics(
        &self,
        f: &mut fmt::Formatter<'_>,
        semantics: ArithSema,
        compact: bool,
    ) -> fmt::Result {
        write!(f, "<{}", self.ty)?;
        if compact {
            return f.write_str(">");
        }
        if let Type::Vector { .. } = self.ty {
            f.write_str(", elementwise=true")?;
        }
        match semantics {
            ArithSema::Integer { overflow } => format_overflow(f, overflow)?,
            ArithSema::Division {
                by_zero,
                min_by_neg_one,
            } => {
                write!(f, ", by_zero={by_zero}")?;
                if let Some(policy) = min_by_neg_one {
                    write!(f, ", min_by_neg_one={policy}")?;
                }
            }
            ArithSema::ShiftLeft {
                overflow,
                amount_out_of_range,
                negative_left,
            } => {
                format_overflow(f, overflow)?;
                write!(f, ", amount_out_of_range={amount_out_of_range}")?;
                if let Some(policy) = negative_left {
                    write!(f, ", negative_left={policy}")?;
                }
            }
            ArithSema::Floating { floating, contract } => {
                format_floating(f, floating)?;
                write!(
                    f,
                    ", contract={}",
                    match contract {
                        Contraction::Off => "off",
                        Contraction::On => "on",
                        Contraction::Fast => "fast",
                    }
                )?;
            }
            ArithSema::FixedPoint {
                overflow,
                rounding,
                by_zero,
                amount_out_of_range,
            } => {
                write!(f, ", overflow={overflow}, rounding={rounding}")?;
                if let Some(policy) = by_zero {
                    write!(f, ", by_zero={policy}")?;
                }
                if let Some(policy) = amount_out_of_range {
                    write!(f, ", amount_out_of_range={policy}")?;
                }
            }
            ArithSema::ComplexFloating { floating, range } => {
                f.write_str(", complex=true")?;
                format_floating(f, floating)?;
                write!(
                    f,
                    ", range={}",
                    match range {
                        ComplexRange::Basic => "basic",
                        ComplexRange::Improved => "improved",
                        ComplexRange::Full => "full",
                    }
                )?;
            }
            ArithSema::ComplexInteger { overflow, by_zero } => {
                f.write_str(", complex=true")?;
                format_overflow(f, overflow)?;
                if let Some(policy) = by_zero {
                    write!(f, ", by_zero={policy}")?;
                }
            }
            ArithSema::Exact => {}
            ArithSema::ShiftRight {
                fill,
                amount_out_of_range,
            } => write!(
                f,
                ", amount_out_of_range={amount_out_of_range}, fill={}",
                match fill {
                    ShiftFill::SignExtend => "sign_extend",
                    ShiftFill::ZeroExtend => "zero_extend",
                }
            )?,
        }
        f.write_str(">")
    }
}

fn format_overflow(f: &mut fmt::Formatter<'_>, overflow: Overflow) -> fmt::Result {
    write!(
        f,
        ", overflow={}",
        match overflow {
            Overflow::Undefined => "ub",
            Overflow::Wrap => "wrap",
            Overflow::Trap => "trap",
        }
    )
}

fn exceptions_name(exceptions: Exceptions) -> &'static str {
    match exceptions {
        Exceptions::Ignore => "ignore",
        Exceptions::Observable => "observable",
    }
}

pub fn float_text(ty: &Type, bits: u128) -> String {
    fn decode<T: Float>(bits: u128) -> Option<String> {
        let value = T::from_bits(bits);
        (!value.is_nan()).then(|| value.to_string())
    }
    let (Type::Numeric(NumericType::Float(format)) | Type::Imaginary(format)) = ty else {
        return format!("bits=0x{bits:x}");
    };
    let decoded = match format {
        FloatType::F32 => Some(f32::from_bits(bits as u32))
            .filter(|v| !v.is_nan())
            .map(|v| format!("{v:?}")),
        FloatType::F64 => Some(f64::from_bits(bits as u64))
            .filter(|v| !v.is_nan())
            .map(|v| format!("{v:?}")),
        FloatType::BF16 => decode::<BFloat>(bits),
        FloatType::F16 => decode::<Half>(bits),
        FloatType::F80 => decode::<X87DoubleExtended>(bits),
        FloatType::F128 => decode::<Quad>(bits),
        _ => None,
    };
    decoded.unwrap_or_else(|| format!("bits=0x{bits:x}"))
}

fn format_floating(f: &mut fmt::Formatter<'_>, floating: FloatingSemantics) -> fmt::Result {
    write!(
        f,
        ", rounding={}, exceptions={}",
        match floating.rounding {
            Rounding::NearestEven => "nearest_even",
            Rounding::Environment => "environment",
        },
        exceptions_name(floating.exceptions)
    )
}

fn va_convention_suffix(convention: VaConvention) -> &'static str {
    match convention {
        VaConvention::Target => "",
        VaConvention::Win64 => ", win64",
    }
}

fn va_convention_marker(convention: VaConvention) -> &'static str {
    match convention {
        VaConvention::Target => "",
        VaConvention::Win64 => "<win64>",
    }
}

const STACK_RED_ZONE: usize = 512 << 10;
const STACK_GROWTH: usize = 16 << 20;

pub fn deep<T>(recurse: impl FnOnce() -> T) -> T {
    stacker::maybe_grow(STACK_RED_ZONE, STACK_GROWTH, recurse)
}
