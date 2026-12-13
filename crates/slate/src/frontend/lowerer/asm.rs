use super::*;
use crate::backend::asm::aarch64 as a64;
use crate::backend::asm::arm as arm_out;
use crate::backend::asm::{
    Arch, AsmLine, Condition, Fragment, Modifier, Operand, Passthrough, x86,
};
use slate_parser::target::aarch64_isa::AArch64Feature;
use slate_parser::target::arm;
use slate_parser::target::isa::TargetIsa;
use slate_parser::target_info::TargetFamily;
use std::borrow::Cow;

#[derive(Default)]
struct WrittenObjects {
    objects: HashSet<BindingId>,
    unknown: bool,
}

impl WrittenObjects {
    fn insert(&mut self, place: &ir::Place) {
        match written_object(place) {
            Some(object) => {
                self.objects.insert(object);
            }
            None => self.unknown = true,
        }
    }

    fn by_memory(asm: &ir::InlineAsm) -> Self {
        let mut written = Self {
            unknown: asm
                .clobbers
                .iter()
                .any(|clobber| matches!(clobber, ir::AsmClobber::Memory)),
            ..Self::default()
        };
        for operand in &asm.operands {
            match &operand.kind {
                ir::AsmOperandKind::Out { place, .. } | ir::AsmOperandKind::InOut { place, .. }
                    if matches!(operand.selected, Some(ir::AsmOperandClass::Memory)) =>
                {
                    written.insert(place);
                }
                ir::AsmOperandKind::Memory { place, access } if *access != ir::AsmAccess::Read => {
                    written.insert(place);
                }
                _ => {}
            }
        }
        written
    }
}

#[derive(Default)]
pub(super) struct Captures {
    written: WrittenObjects,
    temps: HashMap<slate_parser::ast::NodeId, String>,
    stmts: Vec<Stmt>,
}

struct Writebacks {
    stmts: Vec<Stmt>,
    staged: WrittenObjects,
    captures: Captures,
}

impl Writebacks {
    fn new(asm: &ir::InlineAsm) -> Self {
        Self {
            stmts: Vec::new(),
            staged: WrittenObjects::default(),
            captures: Captures {
                written: WrittenObjects::by_memory(asm),
                ..Captures::default()
            },
        }
    }

    fn conflicts_with(&self, object: BindingId) -> bool {
        self.staged.unknown || self.staged.objects.contains(&object)
    }
}

fn root_object(place: &ir::Place) -> Option<BindingId> {
    match &place.kind {
        PlaceKind::Binding(binding) => Some(*binding),
        PlaceKind::Field { base, .. }
        | PlaceKind::ComplexPart { base, .. }
        | PlaceKind::Lane { base, .. }
        | PlaceKind::Swizzle { base, .. } => root_object(base),
        PlaceKind::Deref(_)
        | PlaceKind::Index { .. }
        | PlaceKind::CompoundLiteral { .. }
        | PlaceKind::Temporary { .. } => None,
    }
}

fn written_object(place: &ir::Place) -> Option<BindingId> {
    if place.access.volatile || place.implicit_ordering().is_some() {
        return None;
    }
    match &place.kind {
        PlaceKind::Binding(binding) => Some(*binding),
        PlaceKind::Field { base, .. } => written_object(base),
        _ => None,
    }
}

fn is_register_float(ty: &rust::Type) -> bool {
    matches!(ty, rust::Type::Prim(Prim::F32 | Prim::F64 | Prim::F128))
}

fn unsupported_asm(detail: impl Into<String>) -> Failure {
    Construct::Statement {
        kind: "Asm".into(),
        ir: format!("asm: {}", detail.into()),
    }
    .into()
}

fn asm_options(asm: &ir::InlineAsm) -> Result<Vec<rust::AsmOption>> {
    let options = asm
        .options
        .ok_or_else(|| unsupported_asm("naked assembly"))?;
    let mut lowered = Vec::new();
    if options.pure {
        lowered.push(rust::AsmOption::Pure);
    }
    match options.memory {
        ir::AsmMemory::None => lowered.push(rust::AsmOption::NoMem),
        ir::AsmMemory::ReadOnly => lowered.push(rust::AsmOption::ReadOnly),
        ir::AsmMemory::Any => {}
    }
    if options.nostack {
        lowered.push(rust::AsmOption::NoStack);
    }
    if options.preserves_flags {
        lowered.push(rust::AsmOption::PreservesFlags);
    }
    if options.may_unwind {
        lowered.push(rust::AsmOption::MayUnwind);
    }
    if asm.dialect == Some(ir::AsmDialect::Att) {
        lowered.push(rust::AsmOption::AttSyntax);
    }
    Ok(lowered)
}

fn x86_syntax(asm: &ir::InlineAsm) -> x86::Syntax {
    match asm.dialect {
        Some(ir::AsmDialect::Intel) => x86::Syntax::Intel,
        _ => x86::Syntax::Att,
    }
}

fn register_reference(
    slot: usize,
    operand: &ir::AsmOperand,
    view: Option<ir::AsmRegisterView>,
) -> Result<Operand> {
    let modifier = match operand.selected {
        Some(ir::AsmOperandClass::Register(ir::AsmRegisterClass::KReg)) if view.is_none() => None,
        Some(ir::AsmOperandClass::Register(
            ir::AsmRegisterClass::XmmReg
            | ir::AsmRegisterClass::YmmReg
            | ir::AsmRegisterClass::ZmmReg,
        )) => match view {
            None => None,
            Some(ir::AsmRegisterView::Bits(128)) => Some(x86::Modifier::Xmm),
            Some(ir::AsmRegisterView::Bits(256)) => Some(x86::Modifier::Ymm),
            Some(ir::AsmRegisterView::Bits(512)) => Some(x86::Modifier::Zmm),
            Some(view) => return Err(unsupported_asm(format!("vector register view {view:?}"))),
        },
        _ => Some(register_modifier(operand, view)?),
    };
    Ok(Operand {
        slot,
        modifier: modifier.map(Modifier::X86),
    })
}

fn high_byte_narrowed(asm: &ir::InlineAsm) -> Option<ir::InlineAsm> {
    let general = |index: usize| {
        matches!(
            asm.operands
                .get(index)
                .and_then(|operand| operand.selected.as_ref()),
            Some(ir::AsmOperandClass::Register(ir::AsmRegisterClass::Reg))
        )
    };
    let indices: BTreeSet<usize> = asm
        .pieces
        .iter()
        .filter_map(|piece| match piece {
            ir::AsmPiece::Operand {
                index,
                view: Some(ir::AsmRegisterView::HighByte),
                ..
            } if general(*index) => Some(*index),
            _ => None,
        })
        .collect();
    if indices.is_empty() {
        return None;
    }
    let mut narrowed = asm.clone();
    for index in indices {
        narrowed.operands[index].selected =
            Some(ir::AsmOperandClass::Register(ir::AsmRegisterClass::RegAbcd));
    }
    Some(narrowed)
}

fn register_modifier(
    operand: &ir::AsmOperand,
    view: Option<ir::AsmRegisterView>,
) -> Result<x86::Modifier> {
    let width = match view {
        Some(ir::AsmRegisterView::HighByte) => {
            return if matches!(
                operand.selected,
                Some(ir::AsmOperandClass::Register(ir::AsmRegisterClass::RegAbcd))
            ) {
                Ok(x86::Modifier::HighByte)
            } else {
                Err(unsupported_asm("high-byte view needs an abcd register"))
            };
        }
        Some(ir::AsmRegisterView::Bits(width)) => width,
        None => operand.width.ok_or(Invariant::AsmOperandWidth)?,
    };
    x86::Modifier::for_width(width)
        .ok_or_else(|| unsupported_asm(format!("register view width {width}")))
}

fn aarch64_register_modifier(
    operand: &ir::AsmOperand,
    modifier: Option<char>,
    view: Option<ir::AsmRegisterView>,
) -> Result<a64::Modifier> {
    let general = match &operand.selected {
        Some(ir::AsmOperandClass::Register(ir::AsmRegisterClass::Reg)) => true,
        Some(ir::AsmOperandClass::Explicit(register)) => register
            .canonical
            .is_some_and(|name| name.starts_with('x') || name == "sp"),
        _ => false,
    };
    Ok(match (general, modifier, view) {
        (true, _, Some(ir::AsmRegisterView::Bits(32))) => a64::Modifier::W,
        (true, _, Some(ir::AsmRegisterView::Bits(64))) | (true, None, None) => a64::Modifier::X,
        (false, _, Some(ir::AsmRegisterView::Bits(8))) => a64::Modifier::B,
        (false, _, Some(ir::AsmRegisterView::Bits(16))) => a64::Modifier::H,
        (false, _, Some(ir::AsmRegisterView::Bits(32))) => a64::Modifier::S,
        (false, _, Some(ir::AsmRegisterView::Bits(64))) => a64::Modifier::D,
        (false, _, Some(ir::AsmRegisterView::Bits(128))) => a64::Modifier::Q,
        (false, None | Some('v'), None) => a64::Modifier::V,
        _ => {
            return Err(unsupported_asm(format!(
                "aarch64 register modifier {modifier:?} view {view:?}"
            )));
        }
    })
}

fn arm_register_modifier(
    operand: &ir::AsmOperand,
    modifier: Option<char>,
    view: Option<ir::AsmRegisterView>,
) -> Result<Option<arm_out::Modifier>> {
    let bank = match &operand.selected {
        Some(ir::AsmOperandClass::Register(class)) => class.as_str().chars().next(),
        Some(ir::AsmOperandClass::Explicit(register)) => {
            register.canonical.and_then(|name| name.chars().next())
        }
        _ => None,
    };
    match (bank, modifier, view) {
        (_, None, None) | (Some('d'), Some('P'), _) | (Some('q'), Some('q'), _) => Ok(None),
        (Some('q'), Some('e'), _) => Ok(Some(arm_out::Modifier::LowHalf)),
        (Some('q'), Some('f'), _) => Ok(Some(arm_out::Modifier::HighHalf)),
        _ => Err(unsupported_asm(format!(
            "arm register modifier {modifier:?} view {view:?}"
        ))),
    }
}

fn arm_clobbers(canonical: &'static str) -> Vec<&'static str> {
    let number = |prefix| {
        canonical
            .strip_prefix(prefix)
            .and_then(|number| number.parse::<usize>().ok())
    };
    let d = |number: usize| arm::D_NAMES.get(number).copied();
    match canonical.chars().next() {
        Some('s') => number('s').and_then(|n| d(n / 2)).into_iter().collect(),
        Some('q') => number('q')
            .map(|n| [d(2 * n), d(2 * n + 1)].into_iter().flatten().collect())
            .unwrap_or_default(),
        _ => vec![canonical],
    }
}

fn arm_immediate(operand: &ir::AsmOperand) -> Result<i32> {
    let ir::AsmOperandKind::In(value) = &operand.kind else {
        return Err(unsupported_asm("arm immediate without a value"));
    };
    let number = match &value.node.value {
        ValueKind::Constant(Number::Integer(number)) => number.to_string(),
        ValueKind::Constant(Number::SignedInteger(number)) => number.to_string(),
        _ => return Err(unsupported_asm("arm immediate is not an integer")),
    };
    number
        .parse::<i128>()
        .map(|number| number as i32)
        .map_err(|_| unsupported_asm(format!("arm immediate {number}")))
}

fn memory_reference(
    asm: &ir::InlineAsm,
    family: TargetFamily,
    operand: &ir::AsmOperand,
    index: usize,
    displacement: Option<u32>,
) -> Result<Passthrough> {
    if !matches!(
        operand.kind,
        ir::AsmOperandKind::In(_)
            | ir::AsmOperandKind::InPlace(_)
            | ir::AsmOperandKind::Out { .. }
            | ir::AsmOperandKind::InOut { .. }
    ) {
        return Err(unsupported_asm("address of a non-value operand"));
    }
    let mut reference = Passthrough::new();
    match family {
        TargetFamily::AArch64 => {
            reference
                .text("[")
                .operand(Operand::aarch64(index, a64::Modifier::X))
                .text("]");
            return Ok(reference);
        }
        TargetFamily::Arm32 => {
            reference.text("[").operand(Operand::new(index)).text("]");
            return Ok(reference);
        }
        TargetFamily::X86 | TargetFamily::X86_64 => {}
    }
    let base = Operand::x86(index, address_modifier(family));
    match (asm.dialect, displacement) {
        (Some(ir::AsmDialect::Intel), None) => reference.text("[").operand(base).text("]"),
        (Some(ir::AsmDialect::Intel), Some(offset)) => reference
            .text("[")
            .operand(base)
            .text(&format!("+{offset}]")),
        (_, None) => reference.text("(").operand(base).text(")"),
        (_, Some(offset)) => reference
            .text(&format!("{offset}("))
            .operand(base)
            .text(")"),
    };
    Ok(reference)
}

fn address_modifier(family: TargetFamily) -> x86::Modifier {
    if family == TargetFamily::X86 {
        x86::Modifier::Dword
    } else {
        x86::Modifier::Qword
    }
}

fn intel_size(operand: &ir::AsmOperand) -> Result<&'static str> {
    match operand.width.ok_or(Invariant::AsmOperandWidth)? {
        8 => Ok("byte"),
        16 => Ok("word"),
        32 => Ok("dword"),
        64 => Ok("qword"),
        80 => Ok("tbyte"),
        128 => Ok("xmmword"),
        256 => Ok("ymmword"),
        512 => Ok("zmmword"),
        width => Err(unsupported_asm(format!("memory operand width {width}"))),
    }
}

#[derive(Clone, Copy)]
enum Slot {
    Positional(usize),
    MemorySymbol(usize, i64),
    GlobalMemorySymbol(BindingId, i64),
    Flags(usize, Option<usize>),
    Register(&'static str),
    PairLow(&'static str),
    RegisterPair(&'static str, &'static str),
    Spill(SpillRegister),
    Zero,
    GlobalSymbol(BindingId),
}

impl SpillRegister {
    fn x86(self) -> x86::Reg {
        match self {
            Self::Stack(position) => x86::Reg::St(position as u8),
            Self::Mmx(number) => x86::Reg::Mm(number as u8),
        }
    }
}

#[derive(Clone, Copy)]
enum SpillRegister {
    Stack(usize),
    Mmx(usize),
}

struct Spill {
    register: SpillRegister,
    bytes: u64,
    slot: usize,
}

const MMX_REGISTERS: [&str; 8] = ["mm0", "mm1", "mm2", "mm3", "mm4", "mm5", "mm6", "mm7"];
const STACK_REGISTERS: [&str; 8] = [
    "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)",
];

fn stack_positions(asm: &ir::InlineAsm) -> Vec<Option<usize>> {
    let explicit = |operand: &ir::AsmOperand| match &operand.selected {
        Some(ir::AsmOperandClass::Explicit(register)) => STACK_REGISTERS[..2]
            .iter()
            .position(|name| register.canonical == Some(*name)),
        _ => None,
    };
    let mut next = asm
        .operands
        .iter()
        .filter(|operand| {
            matches!(
                operand.kind,
                ir::AsmOperandKind::In(_) | ir::AsmOperandKind::InOut { .. }
            )
        })
        .filter_map(explicit)
        .max()
        .map_or(0, |position| position + 1);
    asm.operands
        .iter()
        .map(|operand| match &operand.selected {
            Some(ir::AsmOperandClass::Register(ir::AsmRegisterClass::X87Reg)) => {
                next += 1;
                Some(next - 1)
            }
            _ => explicit(operand),
        })
        .collect()
}

fn spill_instruction(
    asm: &ir::InlineAsm,
    family: TargetFamily,
    spill: &Spill,
    load: bool,
) -> AsmLine {
    let memory = x86::Mem {
        size: match spill.bytes {
            4 => x86::MemSize::Dword,
            8 => x86::MemSize::Qword,
            _ => x86::MemSize::Tbyte,
        },
        base: Operand::x86(spill.slot, address_modifier(family)),
    };
    let register = x86::Arg::Reg(spill.register.x86());
    let (dst, src) = if load {
        (register, x86::Arg::Mem(memory))
    } else {
        (x86::Arg::Mem(memory), register)
    };
    x86_syntax(asm).line(match (spill.register, load) {
        (SpillRegister::Stack(_), true) => x86::Inst::Fld(memory),
        (SpillRegister::Stack(_), false) => x86::Inst::Fstp(memory),
        (SpillRegister::Mmx(_), _) if spill.bytes == 4 => x86::Inst::Movd { dst, src },
        (SpillRegister::Mmx(_), _) => x86::Inst::Movq { dst, src },
    })
}

fn gpr_name(canonical: &str, view: Option<ir::AsmRegisterView>, width: u64) -> Option<String> {
    let bits = match view {
        Some(ir::AsmRegisterView::HighByte) => {
            return matches!(canonical, "ax" | "bx" | "cx" | "dx")
                .then(|| format!("{}h", &canonical[..1]));
        }
        Some(ir::AsmRegisterView::Bits(bits)) => bits,
        None => width,
    };
    if let Some(number) = canonical.strip_prefix('r') {
        return match bits {
            8 => Some(format!("r{number}b")),
            16 => Some(format!("r{number}w")),
            32 => Some(format!("r{number}d")),
            64 => Some(canonical.to_string()),
            _ => None,
        };
    }
    let abcd = matches!(canonical, "ax" | "bx" | "cx" | "dx");
    match bits {
        8 if abcd => Some(format!("{}l", &canonical[..1])),
        8 => Some(format!("{canonical}l")),
        16 => Some(canonical.to_string()),
        32 => Some(format!("e{canonical}")),
        64 => Some(format!("r{canonical}")),
        _ => None,
    }
}

fn explicit_reference(
    asm: &ir::InlineAsm,
    width: u64,
    canonical: &str,
    modifier: Option<char>,
    view: Option<ir::AsmRegisterView>,
) -> Result<String> {
    if !matches!(modifier, None | Some('V')) && view.is_none() {
        return Err(unsupported_asm(format!(
            "explicit register modifier {modifier:?}"
        )));
    }
    let name = gpr_name(canonical, view, width)
        .ok_or_else(|| unsupported_asm(format!("register {canonical} at width {width}")))?;
    Ok(match (asm.dialect, modifier) {
        (Some(ir::AsmDialect::Att), modifier) if modifier != Some('V') => format!("%{name}"),
        _ => name,
    })
}

struct AsmNames<'t> {
    names: &'t HashMap<String, BindingId>,
    global_symbols: &'t HashMap<BindingId, String>,
    base: usize,
    used: Vec<BindingId>,
    statement_start: bool,
    previous: Option<char>,
    label: bool,
    x86: bool,
    arm: bool,
    intel: bool,
    system_operands: u8,
}

impl<'t> AsmNames<'t> {
    fn new(
        names: &'t HashMap<String, BindingId>,
        global_symbols: &'t HashMap<BindingId, String>,
        base: usize,
    ) -> Self {
        Self {
            names,
            global_symbols,
            base,
            used: Vec::new(),
            statement_start: true,
            previous: None,
            label: false,
            x86: false,
            arm: false,
            intel: false,
            system_operands: 0,
        }
    }

    fn slot(&mut self, id: BindingId) -> usize {
        let position = self
            .used
            .iter()
            .position(|used| *used == id)
            .unwrap_or_else(|| {
                self.used.push(id);
                self.used.len() - 1
            });
        self.base + position
    }

    fn text(&mut self, text: &str, out: &mut Passthrough) {
        let mut quoted = false;
        let mut rest = text;
        while let Some(c) = rest.chars().next() {
            if !quoted && symbol_char(c) && c != '$' {
                let end = rest.find(|c| !symbol_char(c)).unwrap_or(rest.len());
                let word = &rest[..end];
                let mnemonic = std::mem::replace(&mut self.statement_start, false);
                self.statement_start = mnemonic && self.x86 && x86_prefix(word);
                let relocation = self.previous == Some(':') && rest[end..].starts_with(':');
                let system_operand = !mnemonic && self.system_operands > 0;
                if system_operand {
                    self.system_operands -= 1;
                }
                if mnemonic && self.arm {
                    self.system_operands = arm_system_operands(word);
                }
                match word {
                    ".intel_syntax" => self.intel = true,
                    ".att_syntax" => self.intel = false,
                    _ => {}
                }
                let candidate = !mnemonic
                    && !relocation
                    && !system_operand
                    && !c.is_ascii_digit()
                    && self.previous != Some('%')
                    && !(self.x86 && self.intel && intel_register(word));
                match self.names.get(word).filter(|_| candidate) {
                    Some(id) => {
                        let slot = self.slot(*id);
                        out.operand(Operand::new(slot));
                    }
                    None => {
                        out.text(word);
                    }
                }
                self.previous = word.chars().last();
                self.label = mnemonic;
                rest = &rest[end..];
                continue;
            }
            match c {
                '"' if self.previous != Some('\\') => quoted = !quoted,
                '\n' | ';' if !quoted => {
                    self.statement_start = true;
                    self.system_operands = 0;
                }
                ':' if !quoted && self.label => self.statement_start = true,
                _ => {}
            }
            self.label = false;
            out.char(c);
            self.previous = Some(c);
            rest = &rest[c.len_utf8()..];
        }
    }
}

const UNIQUE_ID: char = '\u{1}';
const OTHER_PIECE: char = '\u{2}';
const SYMBOL_DIRECTIVES: [&str; 13] = [
    ".globl",
    ".global",
    ".type",
    ".size",
    ".weak",
    ".hidden",
    ".local",
    ".protected",
    ".internal",
    ".set",
    ".equ",
    ".equiv",
    ".symver",
];

fn x86_prefix(word: &str) -> bool {
    let word = word.to_ascii_lowercase();
    matches!(
        word.as_str(),
        "rep"
            | "repe"
            | "repz"
            | "repne"
            | "repnz"
            | "lock"
            | "xacquire"
            | "xrelease"
            | "notrack"
            | "bnd"
            | "data16"
            | "data32"
            | "addr16"
            | "addr32"
    ) || word.starts_with("rex")
}

fn arm_system_operands(mnemonic: &str) -> u8 {
    match mnemonic.to_ascii_lowercase().as_str() {
        "tlbi" | "dc" | "ic" | "at" | "dmb" | "dsb" | "isb" | "prfm" | "prfum" | "bti" | "tsb"
        | "psb" | "msr" => 1,
        "mrs" => 2,
        _ => 0,
    }
}

fn intel_register(word: &str) -> bool {
    let word = word.to_ascii_lowercase();
    matches!(
        word.as_str(),
        "cs" | "ds" | "es" | "fs" | "gs" | "ss" | "rip" | "eip" | "ip"
    ) || matches!(
        slate_parser::target::x86::decode_register(&word),
        slate_parser::ast::Register::X86(info) if !(16..=21).contains(&info.number)
    )
}

fn symbol_char(c: char) -> bool {
    c.is_ascii_alphanumeric() || matches!(c, '_' | '.' | '$')
}

fn unique_labels(pieces: &[ir::AsmPiece]) -> Result<Cow<'_, [ir::AsmPiece]>> {
    if !pieces
        .iter()
        .any(|piece| matches!(piece, ir::AsmPiece::UniqueId))
    {
        return Ok(Cow::Borrowed(pieces));
    }
    let mut flat = String::new();
    let mut others = Vec::new();
    for piece in pieces {
        match piece {
            ir::AsmPiece::Text(text) if text.contains([UNIQUE_ID, OTHER_PIECE]) => {
                return Err(unsupported_asm(
                    "%= with control characters in the template",
                ));
            }
            ir::AsmPiece::Text(text) => flat.push_str(text),
            ir::AsmPiece::UniqueId => flat.push(UNIQUE_ID),
            piece => {
                flat.push(OTHER_PIECE);
                others.push(piece.clone());
            }
        }
    }
    let mut occurrences = Vec::new();
    for (position, _) in flat.match_indices(UNIQUE_ID) {
        let start = flat[..position]
            .rfind(|c| !symbol_char(c))
            .map_or(0, |index| index + 1);
        let end = flat[position + 1..]
            .find(|c| !symbol_char(c))
            .map_or(flat.len(), |index| position + 1 + index);
        if flat[..start].ends_with(UNIQUE_ID) || flat[end..].starts_with(UNIQUE_ID) {
            return Err(unsupported_asm("%= more than once in one label"));
        }
        let statement = flat[..start]
            .rsplit(['\n', ';'])
            .next()
            .unwrap_or_default()
            .trim_start();
        let directive = statement
            .split(|c| !symbol_char(c))
            .next()
            .unwrap_or_default();
        if SYMBOL_DIRECTIVES.contains(&directive) {
            return Err(unsupported_asm(format!(
                "%= label used as a symbol by {directive}"
            )));
        }
        occurrences.push((start, end, flat[end..].starts_with(':')));
    }
    let mut definitions = BTreeMap::<&str, Vec<usize>>::new();
    for (start, end, definition) in &occurrences {
        let entry = definitions.entry(&flat[*start..*end]).or_default();
        if *definition {
            entry.push(*start);
        }
    }
    let taken: BTreeSet<u64> = flat
        .split(|c: char| !c.is_ascii_digit() && c != ':')
        .filter_map(|word| word.strip_suffix(':')?.parse().ok())
        .collect();
    let mut numbers = (2u64..)
        .filter(|number| !taken.contains(number) && number.to_string().contains(|c| c > '1'));
    let mut labels = HashMap::new();
    for (name, positions) in &definitions {
        let [position] = positions.as_slice() else {
            return Err(unsupported_asm(format!(
                "%= used outside a label defined once ({} definitions)",
                positions.len()
            )));
        };
        labels.insert(*name, (numbers.next().unwrap_or_default(), *position));
    }
    let mut rewritten = String::new();
    let mut last = 0;
    for (start, end, definition) in &occurrences {
        let (number, defined_at) = labels[&flat[*start..*end]];
        rewritten.push_str(&flat[last..*start]);
        rewritten.push_str(&match (*definition, *start < defined_at) {
            (true, _) => number.to_string(),
            (false, true) => format!("{number}f"),
            (false, false) => format!("{number}b"),
        });
        last = *end;
    }
    rewritten.push_str(&flat[last..]);
    let mut result = Vec::new();
    for (index, text) in rewritten.split(OTHER_PIECE).enumerate() {
        if index > 0 {
            result.push(others[index - 1].clone());
        }
        if !text.is_empty() {
            result.push(ir::AsmPiece::Text(text.to_string()));
        }
    }
    Ok(Cow::Owned(result))
}

fn numeric_local_labels(
    pieces: &[ir::AsmPiece],
    entry: Option<BindingId>,
) -> Result<Cow<'_, [ir::AsmPiece]>> {
    if !pieces.iter().any(|piece| {
        matches!(
            piece,
            ir::AsmPiece::LocalLabel(_) | ir::AsmPiece::EntryLabel { .. }
        )
    }) {
        return Ok(Cow::Borrowed(pieces));
    }
    let definition = |index: usize| match &pieces[index] {
        ir::AsmPiece::EntryLabel { name, .. } => Some(name),
        ir::AsmPiece::LocalLabel(name)
            if matches!(
                pieces.get(index + 1),
                Some(ir::AsmPiece::Text(text)) if text.starts_with(':')
            ) =>
        {
            Some(name)
        }
        _ => None,
    };
    let mut numbers = (2u64..).filter(|number| number.to_string().contains(|c| c > '1'));
    let mut definitions = HashMap::new();
    let mut entry_number = None;
    for (index, piece) in pieces.iter().enumerate() {
        let Some(name) = definition(index) else {
            continue;
        };
        let number = numbers.next().unwrap_or_default();
        if definitions.insert(name.as_str(), (number, index)).is_some() {
            return Err(unsupported_asm(format!("label {name} defined twice")));
        }
        if let ir::AsmPiece::EntryLabel { binding, .. } = piece
            && entry == Some(*binding)
        {
            entry_number = Some(number);
        }
    }
    let mut result = Vec::new();
    if let Some(number) = entry_number {
        result.push(ir::AsmPiece::Text(format!("jmp {number}f\n")));
    }
    for (index, piece) in pieces.iter().enumerate() {
        let name = match piece {
            ir::AsmPiece::LocalLabel(name) | ir::AsmPiece::EntryLabel { name, .. } => name,
            piece => {
                result.push(piece.clone());
                continue;
            }
        };
        let (number, defined_at) = *definitions
            .get(name.as_str())
            .ok_or_else(|| unsupported_asm(format!("label {name} defined outside the block")))?;
        result.push(ir::AsmPiece::Text(
            match (index == defined_at, index < defined_at) {
                (true, _) => number.to_string(),
                (_, true) => format!("{number}f"),
                _ => format!("{number}b"),
            },
        ));
    }
    Ok(Cow::Owned(result))
}

fn defines_named_label(template: &str) -> bool {
    template.split(['\n', ';']).any(|statement| {
        let statement = statement.trim_start();
        let name_len = statement
            .find(|c: char| !(c.is_ascii_alphanumeric() || matches!(c, '_' | '.' | '$')))
            .unwrap_or(statement.len());
        name_len > 0
            && !statement.starts_with(|c: char| c.is_ascii_digit())
            && statement[name_len..].starts_with(':')
    })
}

fn symbol_reference(
    asm: &ir::InlineAsm,
    family: TargetFamily,
    operand: &ir::AsmOperand,
    modifier: Option<char>,
    symbol_reference: Fragment,
) -> Result<Passthrough> {
    let allowed = if family == TargetFamily::Arm32 {
        matches!(modifier, None | Some('c'))
    } else {
        matches!(modifier, None | Some('c' | 'P' | 'p'))
            || (family == TargetFamily::X86_64 && modifier == Some('a'))
    };
    if !allowed {
        return Err(unsupported_asm(format!("symbol modifier {modifier:?}")));
    }
    let ir::AsmOperandKind::Symbol(symbol) = &operand.kind else {
        return Err(unsupported_asm("non-symbol operand"));
    };
    let mut reference = Passthrough::new();
    match (modifier, asm.dialect) {
        (Some('a'), Some(ir::AsmDialect::Intel)) => {
            reference.text("[rip + ");
        }
        (None, Some(ir::AsmDialect::Att)) => {
            reference.text("$");
        }
        _ => {}
    }
    reference.fragment(symbol_reference);
    if symbol.offset > 0 {
        reference.text(&format!("+{}", symbol.offset));
    } else if symbol.offset < 0 {
        reference.text(&symbol.offset.to_string());
    }
    match (modifier, asm.dialect) {
        (Some('a'), Some(ir::AsmDialect::Intel)) => reference.text("]"),
        (Some('a'), _) => reference.text("(%rip)"),
        _ => &mut reference,
    };
    Ok(reference)
}

fn asm_template(
    asm: &ir::InlineAsm,
    family: TargetFamily,
    slots: &[Slot],
    labels: &[usize],
    entry: Option<BindingId>,
    names: &mut AsmNames,
) -> Result<AsmTemplate> {
    let x86 = family.is_x86();
    let arm = family == TargetFamily::Arm32;
    names.statement_start = true;
    names.previous = None;
    names.x86 = x86;
    names.arm = matches!(family, TargetFamily::AArch64 | TargetFamily::Arm32);
    names.system_operands = 0;
    names.intel = asm.dialect == Some(ir::AsmDialect::Intel);
    let mut template = Passthrough::new();
    if !asm.has_sections() {
        names.text(&asm.template, &mut template);
        return Ok(AsmTemplate::new().with(template));
    }
    let mut used = vec![false; asm.operands.len()];
    let mut used_labels = vec![false; labels.len()];
    let pieces = numeric_local_labels(&asm.pieces, entry)?;
    for piece in unique_labels(&pieces)?.iter() {
        if !matches!(piece, ir::AsmPiece::Text(_)) {
            names.statement_start = false;
            names.previous = matches!(piece, ir::AsmPiece::Percent).then_some('%');
        }
        match piece {
            ir::AsmPiece::Text(text) => names.text(text, &mut template),
            ir::AsmPiece::Percent => {
                template.char('%');
            }
            ir::AsmPiece::Operand {
                index,
                modifier,
                view,
            } => {
                let operand = asm
                    .operands
                    .get(*index)
                    .ok_or(Invariant::AsmOperandIndex(*index))?;
                let slot = match slots[*index] {
                    Slot::Positional(slot) | Slot::Flags(slot, None) => slot,
                    Slot::Flags(_, Some(reference)) => {
                        if modifier.is_some() || view.is_some() {
                            return Err(unsupported_asm(format!(
                                "flags operand modifier {modifier:?}"
                            )));
                        }
                        template.operand(Operand::x86(reference, x86::Modifier::Dword));
                        continue;
                    }
                    Slot::Register(canonical) if arm => {
                        if arm_register_modifier(operand, *modifier, *view)?.is_some() {
                            return Err(unsupported_asm(format!(
                                "arm explicit register modifier {modifier:?}"
                            )));
                        }
                        template.text(canonical);
                        continue;
                    }
                    Slot::Register(canonical) if !x86 => {
                        let prefix = aarch64_register_modifier(operand, *modifier, *view)?;
                        match (canonical, prefix) {
                            ("sp", a64::Modifier::W) => template.text("wsp"),
                            ("sp", _) => template.text("sp"),
                            _ => template.char(prefix.letter()).text(&canonical[1..]),
                        };
                        continue;
                    }
                    Slot::Register(canonical) if *modifier == Some('a') && view.is_none() => {
                        let bits = if family == TargetFamily::X86 { 32 } else { 64 };
                        let name = gpr_name(canonical, None, bits).ok_or_else(|| {
                            unsupported_asm(format!("address register {canonical}"))
                        })?;
                        template.text(&match asm.dialect {
                            Some(ir::AsmDialect::Intel) => format!("[{name}]"),
                            _ => format!("(%{name})"),
                        });
                        continue;
                    }
                    Slot::Register(canonical) => {
                        let width = operand.width.ok_or(Invariant::AsmOperandWidth)?;
                        template.text(&explicit_reference(
                            asm, width, canonical, *modifier, *view,
                        )?);
                        continue;
                    }
                    Slot::PairLow(canonical) => {
                        template.text(&explicit_reference(asm, 64, canonical, *modifier, *view)?);
                        continue;
                    }
                    Slot::RegisterPair(..) if x86 => {
                        return Err(unsupported_asm("register pair operand in x86 template"));
                    }
                    Slot::RegisterPair(low, high) => {
                        template.text(match (modifier, view) {
                            (None | Some('Q'), None) => low,
                            (Some('R' | 'H'), None) => high,
                            _ => {
                                return Err(unsupported_asm(format!(
                                    "register pair modifier {modifier:?}"
                                )));
                            }
                        });
                        continue;
                    }
                    Slot::Spill(register) => {
                        if modifier.is_some() || view.is_some() {
                            return Err(unsupported_asm(format!(
                                "spilled register modifier {modifier:?}"
                            )));
                        }
                        template.text(&register.x86().spelling(x86_syntax(asm)));
                        continue;
                    }
                    Slot::MemorySymbol(slot, offset) => {
                        let offset = match modifier {
                            None | Some('b' | 'h' | 'w' | 'k' | 'q') => offset,
                            Some('H') => offset + 8,
                            _ => {
                                return Err(unsupported_asm(format!(
                                    "memory modifier {modifier:?}"
                                )));
                            }
                        };
                        used[*index] = true;
                        let displacement = match offset {
                            0 => String::new(),
                            offset => format!("{offset:+}"),
                        };
                        match asm.dialect {
                            Some(ir::AsmDialect::Intel) => template
                                .text(&format!("{} ptr [rip + ", intel_size(operand)?))
                                .operand(Operand::new(slot))
                                .text(&format!("{displacement}]")),
                            _ => template
                                .operand(Operand::new(slot))
                                .text(&format!("{displacement}(%rip)")),
                        };
                        continue;
                    }
                    Slot::GlobalMemorySymbol(id, offset) => {
                        let offset = match modifier {
                            None | Some('b' | 'h' | 'w' | 'k' | 'q') => offset,
                            Some('H') => offset + 8,
                            _ => {
                                return Err(unsupported_asm(format!(
                                    "memory modifier {modifier:?}"
                                )));
                            }
                        };
                        let displacement = match offset {
                            0 => String::new(),
                            offset => format!("{offset:+}"),
                        };
                        let name = &names.global_symbols[&id];
                        match asm.dialect {
                            Some(ir::AsmDialect::Intel) => template.text(&format!(
                                "{} ptr [rip + {name}{displacement}]",
                                intel_size(operand)?
                            )),
                            _ => template.text(&format!("{name}{displacement}(%rip)")),
                        };
                        continue;
                    }
                    Slot::GlobalSymbol(id) => {
                        template.append(symbol_reference(
                            asm,
                            family,
                            operand,
                            *modifier,
                            Fragment::Text(names.global_symbols[&id].clone()),
                        )?);
                        continue;
                    }
                    Slot::Zero => {
                        template.text(match modifier {
                            Some('x') => "xzr",
                            Some('w') => "wzr",
                            None | Some('c' | 'P' | 'p' | 'n') => "0",
                            _ => {
                                return Err(unsupported_asm(format!(
                                    "immediate modifier {modifier:?}"
                                )));
                            }
                        });
                        continue;
                    }
                };
                match &operand.selected {
                    Some(ir::AsmOperandClass::Register(_)) if *modifier == Some('a') => {
                        used[*index] = true;
                        template.append(memory_reference(asm, family, operand, slot, None)?);
                    }
                    Some(ir::AsmOperandClass::Memory) if arm && *modifier == Some('m') => {
                        used[*index] = true;
                        template.operand(Operand::new(slot));
                    }
                    Some(ir::AsmOperandClass::Memory) => {
                        let displacement = match modifier {
                            None => None,
                            Some('H') if x86 => Some(8),
                            Some('b' | 'h' | 'w' | 'k' | 'q') if x86 => None,
                            _ => {
                                return Err(unsupported_asm(format!(
                                    "memory modifier {modifier:?}"
                                )));
                            }
                        };
                        used[*index] = true;
                        if asm.dialect == Some(ir::AsmDialect::Intel) {
                            template.text(intel_size(operand)?).text(" ptr ");
                        }
                        template.append(memory_reference(
                            asm,
                            family,
                            operand,
                            slot,
                            displacement,
                        )?);
                    }
                    Some(ir::AsmOperandClass::Register(_)) if arm => {
                        used[*index] = true;
                        template.operand(match arm_register_modifier(operand, *modifier, *view)? {
                            Some(half) => Operand::arm(slot, half),
                            None => Operand::new(slot),
                        });
                    }
                    Some(ir::AsmOperandClass::Register(_)) if !x86 => {
                        used[*index] = true;
                        let modifier = aarch64_register_modifier(operand, *modifier, *view)?;
                        template.operand(Operand::aarch64(slot, modifier));
                    }
                    Some(ir::AsmOperandClass::Register(_)) => {
                        if modifier.is_some() && view.is_none() {
                            return Err(unsupported_asm(format!("operand modifier {modifier:?}")));
                        }
                        used[*index] = true;
                        template.operand(register_reference(slot, operand, *view)?);
                    }
                    Some(ir::AsmOperandClass::Immediate) => match modifier {
                        Some(modifier @ ('B' | 'L')) if arm => {
                            let value = arm_immediate(operand)?;
                            let printed = if *modifier == 'B' {
                                i64::from(!value)
                            } else {
                                i64::from(value) & 0xffff
                            };
                            template.text(&printed.to_string());
                        }
                        Some('P' | 'p') if arm => {
                            return Err(unsupported_asm(format!(
                                "arm immediate modifier {modifier:?}"
                            )));
                        }
                        Some('a') => {
                            used[*index] = true;
                            match asm.dialect {
                                Some(ir::AsmDialect::Intel) => {
                                    template.text("[").operand(Operand::new(slot)).text("]")
                                }
                                _ if !x86 => template.text("#").operand(Operand::new(slot)),
                                _ => template.operand(Operand::new(slot)),
                            };
                        }
                        Some('w' | 'x') if family == TargetFamily::AArch64 => {
                            used[*index] = true;
                            template.operand(Operand::new(slot));
                        }
                        None | Some('c' | 'P' | 'p') => {
                            used[*index] = true;
                            if modifier.is_none() && asm.dialect == Some(ir::AsmDialect::Att) {
                                template.text("$");
                            }
                            if modifier.is_none() && arm {
                                template.text("#");
                            }
                            template.operand(Operand::new(slot));
                        }
                        Some('n') => {
                            let ir::AsmOperandKind::In(value) = &operand.kind else {
                                return Err(unsupported_asm("negated non-value operand"));
                            };
                            let number = match &value.node.value {
                                ValueKind::Constant(Number::Integer(number)) => number.to_string(),
                                ValueKind::Constant(Number::SignedInteger(number)) => {
                                    number.to_string()
                                }
                                _ => return Err(unsupported_asm("negated non-integer constant")),
                            };
                            match number.strip_prefix('-') {
                                Some(positive) => template.text(positive),
                                None => template.text("-").text(&number),
                            };
                        }
                        _ => {
                            return Err(unsupported_asm(format!(
                                "immediate modifier {modifier:?}"
                            )));
                        }
                    },
                    Some(ir::AsmOperandClass::Symbol) => {
                        template.append(symbol_reference(
                            asm,
                            family,
                            operand,
                            *modifier,
                            Fragment::Operand(Operand::new(slot)),
                        )?);
                        used[*index] = true;
                    }
                    Some(ir::AsmOperandClass::Flags(_))
                        if !x86 && !arm && *modifier == Some('w') =>
                    {
                        template.text("nzcv");
                    }
                    _ => {
                        return Err(unsupported_asm(format!(
                            "template operand {index}, modifier {modifier:?}: {:?}",
                            operand.selected
                        )));
                    }
                }
            }
            ir::AsmPiece::Label(index) => {
                let slot = labels
                    .get(*index)
                    .ok_or_else(|| unsupported_asm(format!("label operand {index}")))?;
                used_labels[*index] = true;
                template.operand(Operand::new(*slot));
            }
            ir::AsmPiece::Address {
                operand,
                displacement,
                base,
                index,
                size,
            } => {
                let slot = match slots.get(*operand) {
                    Some(Slot::Positional(slot)) => *slot,
                    _ => return Err(unsupported_asm(format!("address operand {operand}"))),
                };
                used[*operand] = true;
                if let Some(size) = size {
                    template.text(&format!("{size} ptr "));
                }
                template.text("[").operand(Operand::new(slot));
                if let Some(base) = base {
                    template.text(&format!("+{base}"));
                }
                if let Some((index, scale)) = index {
                    template.text(&format!("+{index}*{scale}"));
                }
                if *displacement != 0 {
                    template.text(&format!("{displacement:+}"));
                }
                template.text("]");
            }
            piece => return Err(unsupported_asm(format!("template piece {piece}"))),
        }
    }
    let arch = Arch::of(family);
    let mut lines = AsmTemplate::new().with(template);
    for (slot, _) in labels.iter().zip(used_labels).filter(|(_, used)| !used) {
        lines.push(AsmLine::Mention {
            arch,
            operand: Operand::new(*slot),
        });
    }
    for (index, used) in used.into_iter().enumerate() {
        if let (
            false,
            Slot::Positional(slot) | Slot::Flags(slot, _) | Slot::MemorySymbol(slot, _),
        ) = (used, slots[index])
        {
            let operand = &asm.operands[index];
            if let Some(ir::AsmOperandClass::Flags(condition)) = operand.selected {
                let condition = Condition(condition);
                match family {
                    TargetFamily::X86 | TargetFamily::X86_64 => {
                        lines.push(x86_syntax(asm).line(x86::Inst::Set {
                            condition,
                            dst: Operand::new(slot),
                        }));
                    }
                    TargetFamily::AArch64 => {
                        lines.push(a64::Inst::Cset {
                            dst: Operand::aarch64(slot, a64::Modifier::W),
                            condition,
                        });
                    }
                    TargetFamily::Arm32 => {
                        lines
                            .push(arm_out::Inst::mov(Operand::new(slot), arm_out::Arg::Imm(0)))
                            .push(arm_out::Inst::mov_if(
                                condition,
                                Operand::new(slot),
                                arm_out::Arg::Imm(1),
                            ));
                    }
                }
                continue;
            }
            let operand = match operand.selected {
                Some(ir::AsmOperandClass::Register(_)) if arm => Operand::new(slot),
                Some(ir::AsmOperandClass::Register(_)) if !x86 => {
                    Operand::aarch64(slot, aarch64_register_modifier(operand, None, None)?)
                }
                Some(ir::AsmOperandClass::Register(_)) => register_reference(slot, operand, None)?,
                Some(
                    ir::AsmOperandClass::Immediate
                    | ir::AsmOperandClass::Symbol
                    | ir::AsmOperandClass::Memory,
                ) => Operand::new(slot),
                _ => return Err(unsupported_asm(format!("unused operand {index}"))),
            };
            lines.push(AsmLine::Mention { arch, operand });
        }
    }
    Ok(lines)
}

fn reserved_move(
    asm: &ir::InlineAsm,
    family: TargetFamily,
    register: &str,
    slot: usize,
    to_register: bool,
) -> Result<AsmLine> {
    let unsupported = || unsupported_asm(format!("reserved register {register}"));
    Ok(match family {
        TargetFamily::Arm32 => {
            let register = arm_out::Reg::from_canonical(register).ok_or_else(unsupported)?;
            let scratch = Operand::new(slot);
            match to_register {
                true => arm_out::Inst::mov(register, scratch),
                false => arm_out::Inst::mov(scratch, register),
            }
            .into()
        }
        TargetFamily::AArch64 => {
            let register = a64::Reg::from_canonical(register).ok_or_else(unsupported)?;
            let scratch = Operand::aarch64(slot, a64::Modifier::X);
            match to_register {
                true => a64::Inst::mov(register, scratch),
                false => a64::Inst::mov(scratch, register),
            }
            .into()
        }
        TargetFamily::X86 | TargetFamily::X86_64 => {
            let (width, modifier) = match family {
                TargetFamily::X86 => (x86::Width::Dword, x86::Modifier::Dword),
                _ => (x86::Width::Qword, x86::Modifier::Qword),
            };
            let gpr = x86::Gpr::from_canonical(register).ok_or_else(unsupported)?;
            let register = x86::Reg::Gpr(gpr, width);
            let scratch = Operand::x86(slot, modifier);
            x86_syntax(asm).line(match to_register {
                true => x86::Inst::mov(register, scratch),
                false => x86::Inst::mov(scratch, register),
            })
        }
    })
}

impl FunctionLowerer<'_, '_> {
    fn asm_symbol(&mut self, symbol: &ir::AsmSymbol) -> Result<Expr> {
        let id = symbol.binding;
        if let Some(function) = self.tables.names.get(&id) {
            if self.tables.intrinsics.contains_key(&id)
                || self.tables.sve_intrinsics.contains_key(&id)
                || self.tables.stdarch.contains_key(&id)
                || (function.builtin.is_some() && function.is_extern)
            {
                return Err(unsupported_asm("builtin symbol operand"));
            }
            self.dependencies.taken_functions.insert(id);
            self.dependencies
                .address_taken
                .insert(function.rust.clone());
            return Ok(Expr::var(function.rust.as_str().into()));
        }
        if let Some(bytes) = self.tables.strings.get(&id) {
            let name = format!("__slate_asm_string_{}_{}", self.owner, self.local_index(id));
            self.dependencies
                .asm_strings
                .entry(name.clone())
                .or_insert_with(|| Item::Static {
                    comments: Vec::new(),
                    attrs: Vec::new(),
                    vis: rust::Visibility::Private,
                    mutable: false,
                    name: name.clone(),
                    ty: rust::Type::Array {
                        elem: Box::new(rust::Type::Prim(Prim::U8)),
                        len: bytes.len() as u64,
                    },
                    init: Expr::Unary {
                        op: rust::UnaryOp::Deref(rust::Pointee::Ref),
                        expr: Box::new(Expr::ByteStr(bytes.clone())),
                    },
                });
            return Ok(Expr::var(name.as_str().into()));
        }
        if self.tables.statics.contains(&id) {
            return Ok(Expr::var(self.binding_name(id).as_str().into()));
        }
        Err(unsupported_asm(format!("symbol binding {id:?}")))
    }

    fn asm_memory_symbol(&self, symbol: &ir::AsmSymbol) -> bool {
        let id = symbol.binding;
        let tables = &self.tables;
        if tables.target.family != TargetFamily::X86_64
            || !tables.statics.contains(&id)
            || tables.indirect_globals.contains(&id)
            || tables.weak_address_globals.contains(&id)
            || tables.flexible_globals.contains_key(&id)
            || tables.register_globals.contains_key(&id)
            || tables.support_globals.contains_key(&id)
        {
            return false;
        }
        let Some(global) = tables
            .module
            .globals
            .iter()
            .map(|global| &global.value)
            .find(|global| global.variable.id == id)
        else {
            return true;
        };
        let executable = tables
            .module
            .machine
            .pic
            .is_some_and(|pic| pic.level == 0 || pic.executable);
        !global.symbol.weak
            && (matches!(global.linkage, ir::Linkage::Internal)
                || executable
                || matches!(
                    global.symbol.visibility,
                    Some(ir::Visibility::Hidden | ir::Visibility::Protected)
                ))
    }

    fn asm_fixed_place(&self, place: &ir::Place, pinned: bool) -> bool {
        match place.kind {
            PlaceKind::Binding(id) => {
                (!pinned && self.register_locals.contains(&id))
                    || self.tables.register_globals.contains_key(&id)
            }
            _ => false,
        }
    }

    fn asm_fixed_input(&self, value: &ir::Value, pinned: bool) -> bool {
        match &value.node.value {
            ValueKind::Read { place, .. } => self.asm_fixed_place(place, pinned),
            ValueKind::Convert { operand, .. } | ValueKind::Copy { operand, .. } => {
                self.asm_fixed_input(operand, pinned)
            }
            _ => false,
        }
    }

    fn asm_bridgeable(&self, ty: &ir::Type) -> bool {
        match self.tables.resolve_type(ty) {
            ir::Type::Defined(id) => matches!(
                self.tables.types.get(id).map(|definition| &definition.kind),
                Some(ir::TypeDefinitionKind::Record {
                    fields: Some(fields),
                    layout: Some(_),
                    ..
                }) if fields
                    .iter()
                    .all(|field| field.bit_width.is_some() || self.asm_bridgeable(&field.ty))
            ),
            ir::Type::Array { element, .. } => self.asm_bridgeable(element),
            ir::Type::Bool
            | ir::Type::Numeric(_)
            | ir::Type::Pointer { .. }
            | ir::Type::Vector { .. } => true,
            ir::Type::Void
            | ir::Type::Complex(_)
            | ir::Type::Imaginary(_)
            | ir::Type::FixedPoint(_)
            | ir::Type::VaList
            | ir::Type::Sizeless(_)
            | ir::Type::BlockPointer { .. }
            | ir::Type::VariableArray { .. }
            | ir::Type::Function { .. } => false,
        }
    }

    fn asm_bool_offsets(&self, ty: &ir::Type, base: u64, offsets: &mut Vec<u64>) {
        match self.tables.resolve_type(ty) {
            ir::Type::Bool => offsets.push(base),
            ir::Type::Array {
                element,
                length: Some(length),
            } => {
                let size = self.tables.storage_of(element).map_or(0, |(size, _)| size);
                for index in 0..*length {
                    self.asm_bool_offsets(element, base + index * size, offsets);
                }
            }
            ir::Type::Defined(id) => {
                if let Some(ir::TypeDefinitionKind::Record {
                    kind: ir::RecordKind::Struct,
                    fields: Some(fields),
                    layout: Some(layout),
                }) = self.tables.types.get(id).map(|definition| &definition.kind)
                {
                    for (field, offset) in fields.iter().zip(&layout.offsets) {
                        if field.bit_width.is_none() {
                            self.asm_bool_offsets(&field.ty, base + offset, offsets);
                        }
                    }
                }
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "_Bool and the aggregates that can hold one are listed; every other bridgeable type holds no _Bool byte"
            )]
            _ => {}
        }
    }

    fn asm_bits_type(&self, ty: &ir::Type) -> Result<rust::Type> {
        if !self.asm_bridgeable(ty) {
            return Err(unsupported_asm(format!(
                "operand type {ty} needs a register bridge"
            )));
        }
        let size = self.tables.storage_of(ty).map(|(size, _)| size);
        let prim = match size {
            Some(1) => Prim::U8,
            Some(2) => Prim::U16,
            Some(4) => Prim::U32,
            Some(8) => Prim::U64,
            Some(16) if self.tables.target.family == TargetFamily::AArch64 => {
                return Ok(rust::Type::Custom("core::arch::aarch64::uint8x16_t".into()));
            }
            Some(16) if self.tables.target.family == TargetFamily::Arm32 => {
                return Ok(rust::Type::Custom("core::arch::arm::uint8x16_t".into()));
            }
            Some(bytes @ (16 | 32 | 64)) if self.tables.target.family.is_x86() => {
                return Ok(rust::Type::Custom(format!(
                    "core::arch::x86_64::__m{}i",
                    bytes * 8
                )));
            }
            _ => {
                return Err(unsupported_asm(format!(
                    "operand type {ty} needs a register bridge"
                )));
            }
        };
        Ok(rust::Type::Prim(prim))
    }

    fn asm_vector_scratch_type(
        &mut self,
        operand: &ir::AsmOperand,
        class: ir::AsmRegisterClass,
    ) -> Result<rust::Type> {
        let types = match &operand.kind {
            ir::AsmOperandKind::In(value) => vec![&value.ty],
            ir::AsmOperandKind::Out { place, .. } => vec![&place.ty],
            ir::AsmOperandKind::InOut { place, input, .. } => std::iter::once(&place.ty)
                .chain(input.as_ref().map(|input| &input.value.ty))
                .collect(),
            _ => return Err(unsupported_asm("non-value vector register operand")),
        };
        if class != ir::AsmRegisterClass::KReg
            && let Some((first, rest)) = types.split_first()
        {
            let float = self.lower_type(first)?;
            let mut same = is_register_float(&float);
            for ty in rest {
                same = same && self.lower_type(ty)? == float;
            }
            if same {
                return Ok(float);
            }
        }
        let mut widest = None;
        for ty in types {
            let bits = self.asm_bits_type(ty)?;
            let size = self.tables.storage_of(ty).map_or(0, |(size, _)| size);
            if widest.as_ref().is_none_or(|(widest, _)| size > *widest) {
                widest = Some((size, bits));
            }
        }
        let (size, bits) =
            widest.ok_or_else(|| unsupported_asm("vector operand without a type"))?;
        Ok(match (class, size) {
            (ir::AsmRegisterClass::KReg, _) => bits,
            (_, 1 | 2 | 4) => rust::Type::Prim(Prim::U32),
            _ => bits,
        })
    }

    fn asm_require_feature(&self, class: ir::AsmRegisterClass, width: u64) -> Result<()> {
        let enabled = |prefix: &str| {
            self.target_features
                .iter()
                .any(|feature| feature.starts_with(prefix))
        };
        let required = match class {
            ir::AsmRegisterClass::XmmReg => return Ok(()),
            ir::AsmRegisterClass::YmmReg => {
                enabled("avx") || enabled("fma") || enabled("f16c") || enabled("vaes")
            }
            ir::AsmRegisterClass::ZmmReg => enabled("avx512"),
            ir::AsmRegisterClass::KReg if width > 16 => enabled("avx512bw"),
            ir::AsmRegisterClass::KReg => enabled("avx512"),
            _ => return Err(unsupported_asm(format!("vector class {}", class.as_str()))),
        };
        if required {
            Ok(())
        } else {
            Err(unsupported_asm(format!(
                "{} operand needs a target feature on the function",
                class.as_str()
            )))
        }
    }

    fn asm_scratch_type(&mut self, operand: &ir::AsmOperand) -> Result<rust::Type> {
        if let Some(ir::AsmOperandClass::Register(
            class @ (ir::AsmRegisterClass::XmmReg
            | ir::AsmRegisterClass::YmmReg
            | ir::AsmRegisterClass::ZmmReg
            | ir::AsmRegisterClass::KReg
            | ir::AsmRegisterClass::VReg
            | ir::AsmRegisterClass::VRegLow16
            | ir::AsmRegisterClass::VRegLow8
            | ir::AsmRegisterClass::SReg
            | ir::AsmRegisterClass::SRegLow16
            | ir::AsmRegisterClass::DReg
            | ir::AsmRegisterClass::DRegLow16
            | ir::AsmRegisterClass::DRegLow8
            | ir::AsmRegisterClass::QReg
            | ir::AsmRegisterClass::QRegLow8
            | ir::AsmRegisterClass::QRegLow4),
        )) = operand.selected
        {
            return self.asm_vector_scratch_type(operand, class);
        }
        if let Some(ir::AsmOperandClass::Explicit(register)) = &operand.selected
            && match self.tables.target.family {
                TargetFamily::AArch64 => {
                    register.canonical.is_some_and(|name| name.starts_with('v'))
                }
                TargetFamily::Arm32 => register
                    .canonical
                    .is_some_and(|name| name.starts_with(['s', 'd'])),
                TargetFamily::X86 | TargetFamily::X86_64 => false,
            }
        {
            return self.asm_vector_scratch_type(operand, ir::AsmRegisterClass::VReg);
        }
        let (output, input) = match &operand.kind {
            ir::AsmOperandKind::In(value) => (&value.ty, None),
            ir::AsmOperandKind::Out { place, .. } => (&place.ty, None),
            ir::AsmOperandKind::InOut { place, input, .. } => {
                (&place.ty, input.as_ref().map(|input| &input.value.ty))
            }
            _ => return Err(unsupported_asm("non-value register operand")),
        };
        let width = |ty| -> Result<u32> {
            match self.asm_bits_type(ty)? {
                rust::Type::Prim(Prim::U8) => Ok(8),
                rust::Type::Prim(Prim::U16) => Ok(16),
                rust::Type::Prim(Prim::U32) => Ok(32),
                rust::Type::Prim(Prim::U64) => Ok(64),
                _ => Err(unsupported_asm(
                    "register operand wider than a general-purpose register",
                )),
            }
        };
        let bits = width(output)?.max(input.map(width).transpose()?.unwrap_or(0));
        Ok(rust::Type::Prim(match bits {
            8 => Prim::U32,
            16 => Prim::U16,
            32 => Prim::U32,
            _ => Prim::U64,
        }))
    }

    fn asm_rbx_scratch(&mut self, asm: &ir::InlineAsm) -> Result<Option<rust::Type>> {
        if self.tables.target.family != TargetFamily::X86_64 {
            return Ok(None);
        }
        let mut widest = None;
        for operand in &asm.operands {
            if matches!(&operand.selected, Some(ir::AsmOperandClass::Explicit(register)) if register.canonical == Some("bx"))
            {
                widest = widest.max(match self.asm_scratch_type(operand)? {
                    rust::Type::Prim(prim) => Some(prim),
                    ty => return Err(unsupported_asm(format!("rbx operand type {}", ty.render()))),
                });
            }
        }
        Ok(widest.map(rust::Type::Prim))
    }

    pub(super) fn unread_capture(&self, binding: BindingId) -> bool {
        self.tables
            .facts
            .binding(binding)
            .is_some_and(|facts| facts.unread_capture)
    }

    fn asm_direct_output(
        &mut self,
        place: &ir::Place,
        reg: &rust::AsmReg,
        scratch: &rust::Type,
        writebacks: &Writebacks,
    ) -> Result<Option<Expr>> {
        let PlaceKind::Binding(binding) = place.kind else {
            return Ok(None);
        };
        if place.access.volatile
            || writebacks.conflicts_with(binding)
            || self.tables.statics.contains(&binding)
            || self.tables.support_globals.contains_key(&binding)
            || matches!(reg, rust::AsmReg::Class(class) if !matches!(class.as_str(), "reg" | "reg_abcd")
                && !is_register_float(scratch)
                && !(class == "reg_byte" && *scratch == rust::Type::Prim(Prim::U8)))
        {
            return Ok(None);
        }
        let ty = self.lower_type(&place.ty)?;
        let bits = match ty {
            rust::Type::Prim(Prim::I8 | Prim::U8) => rust::Type::Prim(Prim::U8),
            rust::Type::Prim(Prim::I16 | Prim::U16) => rust::Type::Prim(Prim::U16),
            rust::Type::Prim(Prim::I32 | Prim::U32) => rust::Type::Prim(Prim::U32),
            rust::Type::Prim(Prim::I64 | Prim::U64) => rust::Type::Prim(Prim::U64),
            rust::Type::Ptr { .. } | rust::Type::Prim(Prim::Isize | Prim::Usize) => {
                self.asm_bits_type(&place.ty)?
            }
            ty if is_register_float(&ty) => ty,
            _ => return Ok(None),
        };
        if bits != *scratch
            || (bits == rust::Type::Prim(Prim::U64)
                && matches!(
                    self.tables.target.family,
                    TargetFamily::X86 | TargetFamily::Arm32
                ))
        {
            return Ok(None);
        }
        let output = self.lower_place(place)?;
        Ok(matches!(
            output,
            Expr::Var {
                unsafe_: rust::Unsafe(false),
                ..
            }
        )
        .then_some(output))
    }

    fn asm_read_may_change(&self, place: &ir::Place, written: &WrittenObjects) -> bool {
        match root_object(place) {
            Some(object) => {
                written.objects.contains(&object)
                    || written.unknown
                        && self
                            .tables
                            .facts
                            .binding(object)
                            .and_then(|facts| facts.mutability.as_ref())
                            .is_none_or(|fact| fact.exposed)
            }
            None => written.unknown || !written.objects.is_empty(),
        }
    }

    pub(super) fn capture_asm_read(&mut self, value: &ir::Value) -> Result<Option<Expr>> {
        let ValueKind::Read { place, .. } = &value.node.value else {
            return Ok(None);
        };
        let Some(captures) = &self.asm_captures else {
            return Ok(None);
        };
        if let Some(temp) = captures.temps.get(&value.node.id) {
            return Ok(Some(Expr::var(temp.as_str().into())));
        }
        if !self.asm_read_may_change(place, &captures.written) {
            return Ok(None);
        }
        let captures = self.asm_captures.take();
        let init = self.lower_value(value);
        self.asm_captures = captures;
        let init = init?;
        let temp = self.next_temp();
        if let Some(captures) = &mut self.asm_captures {
            captures.temps.insert(value.node.id, temp.clone());
            captures.stmts.push(Stmt::local(
                rust::LocalOrigin::Synthetic,
                temp.clone(),
                false,
                None,
                Some(init),
            ));
        }
        Ok(Some(Expr::var(temp.into())))
    }

    fn asm_writeback(
        &mut self,
        place: &ir::Place,
        value: Expr,
        prefix: &mut Vec<Stmt>,
        writebacks: &mut Writebacks,
    ) -> Result<()> {
        let outer = self
            .asm_captures
            .replace(std::mem::take(&mut writebacks.captures));
        let assignment = self.lower_assignment(place, value);
        if let Some(captures) = std::mem::replace(&mut self.asm_captures, outer) {
            writebacks.captures = captures;
        }
        writebacks.stmts.push(assignment?);
        prefix.append(&mut writebacks.captures.stmts);
        writebacks.staged.insert(place);
        writebacks.captures.written.insert(place);
        Ok(())
    }

    fn asm_output(
        &mut self,
        place: &ir::Place,
        direct: Option<Expr>,
        scratch: rust::Type,
        direct_outputs: &mut BTreeSet<rust::Ident>,
        prefix: &mut Vec<Stmt>,
        writebacks: &mut Writebacks,
    ) -> Result<Expr> {
        if let Some(output @ Expr::Var { name, .. }) = direct
            && direct_outputs.insert(name)
        {
            writebacks.captures.written.insert(place);
            return Ok(output);
        }
        let temp = self.next_temp();
        let output = Expr::var(temp.as_str().into());
        let decoded = self.asm_decode(output.clone(), &scratch, &place.ty)?;
        prefix.push(Stmt::local(
            rust::LocalOrigin::Synthetic,
            temp,
            false,
            Some(scratch),
            None,
        ));
        self.asm_writeback(place, decoded, prefix, writebacks)?;
        Ok(output)
    }

    fn asm_encode(&mut self, value: Expr, ty: &ir::Type, scratch: &rust::Type) -> Result<Expr> {
        let bits = self.asm_bits_type(ty)?;
        let source = self.lower_type(ty)?;
        if source == *scratch && is_register_float(scratch) {
            return Ok(value);
        }
        let value = if matches!(source, rust::Type::Prim(Prim::F16 | Prim::F32 | Prim::F64)) {
            Expr::MethodCall {
                recv: Box::new(value),
                method: "to_bits".into(),
                args: Vec::new(),
                unsafe_: rust::Unsafe(false),
            }
        } else if matches!(source, rust::Type::Prim(_) | rust::Type::Ptr { .. })
            && source != rust::Type::Prim(Prim::F128)
        {
            Expr::cast(value, bits.clone())
        } else {
            Expr::Transmute {
                from: source,
                to: bits.clone(),
                expr: Box::new(value),
            }
        };
        if bits == *scratch {
            return Ok(value);
        }
        Ok(Expr::cast(value, scratch.clone()))
    }

    fn asm_uncast(&mut self, encoded: Expr, ty: &ir::Type, scratch: &rust::Type) -> Result<Expr> {
        let register_type = match self.lower_type(ty)? {
            rust::Type::Ptr { .. } => true,
            rust::Type::Prim(prim) => matches!(
                prim.resolved(),
                Prim::I8
                    | Prim::I16
                    | Prim::I32
                    | Prim::I64
                    | Prim::Isize
                    | Prim::U8
                    | Prim::U16
                    | Prim::U32
                    | Prim::U64
                    | Prim::Usize
            ),
            _ => false,
        };
        if register_type && self.asm_bits_type(ty)? == *scratch {
            return Ok(match encoded {
                Expr::Cast { expr, .. } => *expr,
                encoded => encoded,
            });
        }
        Ok(encoded)
    }

    fn asm_decode(&mut self, value: Expr, scratch: &rust::Type, ty: &ir::Type) -> Result<Expr> {
        let bits = self.asm_bits_type(ty)?;
        let target = self.lower_type(ty)?;
        if target == *scratch && is_register_float(scratch) {
            return Ok(value);
        }
        if let rust::Type::Prim(prim) = target
            && !matches!(
                prim.resolved(),
                Prim::Bool | Prim::F16 | Prim::F32 | Prim::F64 | Prim::F128
            )
        {
            if target == *scratch {
                return Ok(value);
            }
            return Ok(Expr::cast(value, target));
        }
        let value = if matches!(bits, rust::Type::Prim(_)) && bits != *scratch {
            Expr::cast(value, bits.clone())
        } else {
            value
        };
        if let rust::Type::Prim(prim @ (Prim::F16 | Prim::F32 | Prim::F64)) = target {
            return Ok(Expr::Call {
                func: Box::new(Expr::var(format!("{}::from_bits", prim.spelling()).into())),
                args: vec![value],
                binding: CallBinding::Generated,
                unsafe_: rust::Unsafe(false),
            });
        }
        let mut bools = Vec::new();
        if !matches!(target, rust::Type::Prim(Prim::Bool)) {
            self.asm_bool_offsets(ty, 0, &mut bools);
        }
        let value = match (&bits, bools.is_empty()) {
            (_, true) => value,
            (rust::Type::Prim(prim), false) => {
                let keep = bools
                    .iter()
                    .fold(u128::MAX, |keep, offset| keep & !(0xff << (offset * 8)));
                let size = self.tables.storage_of(ty).map_or(0, |(size, _)| size);
                let keep = keep & (u128::MAX >> (128 - size * 8));
                bools.iter().fold(
                    Expr::Binary {
                        op: BinOp::BitAnd,
                        lhs: Box::new(value.clone()),
                        rhs: Box::new(Expr::Value(rust::RustValue::TypedUInt(keep, *prim))),
                    },
                    |normalized, offset| {
                        let byte = Expr::cast(
                            Expr::Binary {
                                op: BinOp::Shr,
                                lhs: Box::new(value.clone()),
                                rhs: Box::new(Expr::Value((*offset as i64 * 8).into())),
                            },
                            rust::Type::Prim(Prim::U8),
                        );
                        let flag = Expr::cast(
                            Expr::Binary {
                                op: BinOp::Ne,
                                lhs: Box::new(byte),
                                rhs: Box::new(Expr::Value(0i64.into())),
                            },
                            bits.clone(),
                        );
                        Expr::Binary {
                            op: BinOp::BitOr,
                            lhs: Box::new(normalized),
                            rhs: Box::new(Expr::Binary {
                                op: BinOp::Shl,
                                lhs: Box::new(flag),
                                rhs: Box::new(Expr::Value((*offset as i64 * 8).into())),
                            }),
                        }
                    },
                )
            }
            (_, false) => {
                return Err(unsupported_asm("_Bool field in a vector register operand"));
            }
        };
        Ok(if matches!(target, rust::Type::Prim(Prim::Bool)) {
            Expr::Binary {
                op: BinOp::Ne,
                lhs: Box::new(value),
                rhs: Box::new(Expr::Value(0i64.into())),
            }
        } else {
            Expr::Transmute {
                from: self.asm_bits_type(ty)?,
                to: target,
                expr: Box::new(value),
            }
        })
    }

    fn asm_address(&mut self, place: &ir::Place, mutable: bool) -> Result<Expr> {
        if let Some(address) = self.vla_address(place)? {
            return Ok(address);
        }
        Ok(match &place.kind {
            PlaceKind::Deref(pointer) => self.lower_value(pointer)?,
            _ => Expr::AddrOf {
                mutable,
                expr: Box::new(self.lower_place(place)?),
            },
        })
    }

    fn asm_read(&mut self, statement: &Span<ir::Statement>, place: &ir::Place) -> Result<Expr> {
        self.lower_value(&ir::Value {
            ty: place.ty.clone(),
            node: statement.derive(ValueKind::Read {
                place: place.clone(),
                ordering: None,
            }),
        })
    }

    pub(super) fn lower_naked_body(&mut self, body: &[Span<ir::Statement>]) -> Result<Stmt> {
        let mut asms = Vec::new();
        for statement in body {
            match &statement.value {
                ir::Statement::Asm(asm) => asms.push(&**asm),
                ir::Statement::Null | ir::Statement::Comment(_) => {}
                _ => return Err(unsupported_asm("naked function with non-asm statements")),
            }
        }
        Ok(Stmt::InlineAsm(
            self.lower_asm_block(&asms, rust::AsmKind::Naked)?,
        ))
    }

    pub(super) fn lower_asm_block(
        &mut self,
        asms: &[&ir::InlineAsm],
        kind: rust::AsmKind,
    ) -> Result<rust::InlineAsm> {
        let family = self.tables.target.family;
        let mut template = AsmTemplate::new();
        let mut operands = Vec::new();
        let mut dialects = Vec::new();
        let mut asm_slots = Vec::new();
        for asm in asms {
            if !asm.operands.is_empty() && asm.alternative.is_none() {
                return Err(unsupported_asm(format!(
                    "no usable constraint alternative: {:?}",
                    asm.rejected
                )));
            }
            let mut slots = Vec::new();
            for operand in &asm.operands {
                if let (Some(ir::AsmOperandClass::Symbol), ir::AsmOperandKind::Symbol(symbol)) =
                    (&operand.selected, &operand.kind)
                    && self.tables.asm_global_symbols.contains_key(&symbol.binding)
                {
                    slots.push(Slot::GlobalSymbol(symbol.binding));
                    continue;
                }
                slots.push(Slot::Positional(operands.len()));
                operands.push(match (&operand.selected, &operand.kind) {
                    (Some(ir::AsmOperandClass::Immediate), ir::AsmOperandKind::In(value)) => {
                        rust::AsmOperand::Const(self.lower_value(value)?)
                    }
                    (Some(ir::AsmOperandClass::Symbol), ir::AsmOperandKind::Symbol(symbol)) => {
                        rust::AsmOperand::Sym(self.asm_symbol(symbol)?)
                    }
                    (selected, _) => {
                        return Err(unsupported_asm(format!("naked operand: {selected:?}")));
                    }
                });
            }
            asm_slots.push(slots);
            if !dialects.contains(&asm.dialect) {
                dialects.push(asm.dialect);
            }
        }
        let mut names = AsmNames::new(
            &self.tables.asm_names,
            &self.tables.asm_global_symbols,
            operands.len(),
        );
        for (asm, slots) in asms.iter().zip(&asm_slots) {
            let lowered = asm_template(asm, family, slots, &[], None, &mut names)?;
            self.dependencies.named_asm_labels |=
                kind != rust::AsmKind::Global && defines_named_label(&lowered.to_string());
            template.append(lowered);
        }
        for id in names.used {
            operands.push(rust::AsmOperand::Sym(self.asm_symbol(&ir::AsmSymbol {
                binding: id,
                offset: 0,
            })?));
        }
        let options = match dialects.as_slice() {
            [] | [None] if !family.is_x86() => Vec::new(),
            [] | [Some(ir::AsmDialect::Att)] => vec![rust::AsmOption::AttSyntax],
            [Some(ir::AsmDialect::Intel)] => Vec::new(),
            dialects => {
                return Err(unsupported_asm(format!("asm block dialects {dialects:?}")));
            }
        };
        Ok(rust::InlineAsm {
            template,
            operands,
            options,
            kind,
        })
    }

    fn asm_wide_integer(&mut self, ty: &ir::Type) -> Result<rust::Type> {
        let lowered = self.lower_type(ty)?;
        if !matches!(lowered, rust::Type::Prim(Prim::I128 | Prim::U128)) {
            return Err(unsupported_asm(format!("register pair operand type {ty}")));
        }
        Ok(lowered)
    }

    fn asm_narrow_pair(&self) -> bool {
        matches!(
            self.tables.target.family,
            TargetFamily::Arm32 | TargetFamily::X86
        )
    }

    fn asm_pair_input(&mut self, value: Expr, ty: &ir::Type, wide: &rust::Type) -> Result<Expr> {
        if self.asm_narrow_pair() {
            return self.asm_encode(value, ty, wide);
        }
        self.asm_wide_integer(ty)?;
        Ok(Expr::cast(value, wide.clone()))
    }

    fn asm_pair(
        &mut self,
        statement: &Span<ir::Statement>,
        operand: &ir::AsmOperand,
        [low, high]: [&'static str; 2],
        prefix: &mut Vec<Stmt>,
        writebacks: &mut Writebacks,
    ) -> Result<Vec<rust::AsmOperand>> {
        let narrow = self.asm_narrow_pair();
        let (wide, half, bits) = if narrow {
            (
                rust::Type::Prim(Prim::U64),
                rust::Type::Prim(Prim::U32),
                32i64,
            )
        } else {
            (
                rust::Type::Prim(Prim::U128),
                rust::Type::Prim(Prim::U64),
                64i64,
            )
        };
        let cast = |expr: Expr, ty: &rust::Type| Expr::cast(expr, ty.clone());
        let shift = |op, expr: Expr| Expr::Binary {
            op,
            lhs: Box::new(expr),
            rhs: Box::new(Expr::Value(bits.into())),
        };
        let input = match &operand.kind {
            ir::AsmOperandKind::In(value)
            | ir::AsmOperandKind::InOut {
                input: Some(ir::AsmTiedInput { value, .. }),
                ..
            } => {
                let lowered = self.lower_value(value)?;
                Some(self.asm_pair_input(lowered, &value.ty, &wide)?)
            }
            ir::AsmOperandKind::InOut {
                place, input: None, ..
            } => {
                let lowered = self.asm_read(statement, place)?;
                Some(self.asm_pair_input(lowered, &place.ty, &wide)?)
            }
            ir::AsmOperandKind::Out { .. } => None,
            _ => return Err(unsupported_asm("register pair operand kind")),
        };
        let halves = match input {
            Some(input) => {
                let temp = self.next_temp();
                prefix.push(Stmt::local(
                    rust::LocalOrigin::Synthetic,
                    temp.clone(),
                    false,
                    Some(wide.clone()),
                    Some(input),
                ));
                let whole = Expr::var(temp.as_str().into());
                Some([
                    cast(whole.clone(), &half),
                    cast(shift(BinOp::Shr, whole), &half),
                ])
            }
            None => None,
        };
        let outputs = match &operand.kind {
            ir::AsmOperandKind::Out { place, .. } | ir::AsmOperandKind::InOut { place, .. } => {
                let [low_temp, high_temp] = [self.next_temp(), self.next_temp()];
                for temp in [&low_temp, &high_temp] {
                    prefix.push(Stmt::local(
                        rust::LocalOrigin::Synthetic,
                        temp.clone(),
                        false,
                        Some(half.clone()),
                        None,
                    ));
                }
                let [low_value, high_value] =
                    [&low_temp, &high_temp].map(|temp| Expr::var(temp.as_str().into()));
                let combined = Expr::Binary {
                    op: BinOp::BitOr,
                    lhs: Box::new(shift(BinOp::Shl, cast(high_value.clone(), &wide))),
                    rhs: Box::new(cast(low_value.clone(), &wide)),
                };
                let decoded = if narrow {
                    self.asm_decode(combined, &wide, &place.ty)?
                } else {
                    cast(combined, &self.asm_wide_integer(&place.ty)?)
                };
                self.asm_writeback(place, decoded, prefix, writebacks)?;
                Some([low_value, high_value])
            }
            _ => None,
        };
        let late = matches!(
            operand.direction(),
            ir::AsmDirection::LateOut | ir::AsmDirection::InLateOut
        );
        let registers = [low, high].map(|name| rust::AsmReg::Explicit(name.into()));
        Ok(match (halves, outputs) {
            (Some(inputs), Some(outputs)) => registers
                .into_iter()
                .zip(inputs.into_iter().zip(outputs))
                .map(|(reg, (input, output))| rust::AsmOperand::InOut {
                    reg,
                    late,
                    input,
                    output,
                })
                .collect(),
            (Some(inputs), None) => registers
                .into_iter()
                .zip(inputs)
                .map(|(reg, value)| rust::AsmOperand::In { reg, value })
                .collect(),
            (None, Some(outputs)) => registers
                .into_iter()
                .zip(outputs)
                .map(|(reg, value)| rust::AsmOperand::Out { reg, late, value })
                .collect(),
            (None, None) => return Err(unsupported_asm("register pair operand kind")),
        })
    }

    fn asm_spill_bytes(&self, register: SpillRegister, ty: &ir::Type) -> Result<u64> {
        let bytes = match (register, self.tables.resolve_type(ty)) {
            (SpillRegister::Stack(_), ir::Type::Numeric(ir::NumericType::Float(float))) => {
                match float {
                    ir::FloatType::F32 => Some(4),
                    ir::FloatType::F64 => Some(8),
                    ir::FloatType::F80 => Some(16),
                    _ => None,
                }
            }
            (SpillRegister::Mmx(_), _) => self
                .tables
                .storage_of(ty)
                .map(|(size, _)| size)
                .filter(|size| matches!(size, 4 | 8)),
            _ => None,
        };
        bytes.ok_or_else(|| unsupported_asm(format!("spilled operand type {ty}")))
    }

    fn asm_spill(
        &mut self,
        statement: &Span<ir::Statement>,
        operand: &ir::AsmOperand,
        register: SpillRegister,
        operands: &mut Vec<rust::AsmOperand>,
        prefix: &mut Vec<Stmt>,
        writebacks: &mut Writebacks,
    ) -> Result<[Option<Spill>; 2]> {
        let input = match &operand.kind {
            ir::AsmOperandKind::In(value)
            | ir::AsmOperandKind::InOut {
                input: Some(ir::AsmTiedInput { value, .. }),
                ..
            } => Some((self.lower_value(value)?, &value.ty)),
            ir::AsmOperandKind::InOut {
                place, input: None, ..
            } => Some((self.asm_read(statement, place)?, &place.ty)),
            ir::AsmOperandKind::Out { .. } => None,
            _ => return Err(unsupported_asm("spilled operand kind")),
        };
        let output = match &operand.kind {
            ir::AsmOperandKind::Out { place, .. } | ir::AsmOperandKind::InOut { place, .. } => {
                Some(place)
            }
            _ => None,
        };
        let mut spill = |this: &mut Self, ty: &ir::Type, init: Expr, mutable: bool| {
            let bytes = this.asm_spill_bytes(register, ty)?;
            let temp = this.next_temp();
            prefix.push(Stmt::local(
                rust::LocalOrigin::Synthetic,
                temp.clone(),
                mutable,
                Some(this.lower_type(ty)?),
                Some(init),
            ));
            operands.push(rust::AsmOperand::In {
                reg: rust::AsmReg::Class("reg".into()),
                value: Expr::AddrOf {
                    mutable,
                    expr: Box::new(Expr::var(temp.as_str().into())),
                },
            });
            Ok::<_, Failure>((
                Spill {
                    register,
                    bytes,
                    slot: operands.len() - 1,
                },
                temp,
            ))
        };
        let load = match input {
            Some((value, ty)) => Some(spill(self, ty, value, false)?.0),
            None => None,
        };
        let store = match output {
            Some(place) => {
                let (store, temp) = spill(self, &place.ty, zeroed(), true)?;
                self.asm_writeback(place, Expr::var(temp.as_str().into()), prefix, writebacks)?;
                Some(store)
            }
            None => None,
        };
        Ok([load, store])
    }

    pub(super) fn lower_asm(
        &mut self,
        statement: &Span<ir::Statement>,
        asm: &ir::InlineAsm,
        labels: usize,
        entry: Option<BindingId>,
    ) -> Result<Stmt> {
        let family = self.tables.target.family;
        let x86 = family.is_x86();
        let arm = family == TargetFamily::Arm32;
        let narrowed = x86.then(|| high_byte_narrowed(asm)).flatten();
        let asm = narrowed.as_ref().unwrap_or(asm);
        if asm.labels.len() != labels {
            return Err(unsupported_asm("asm goto outside dispatch"));
        }
        if !asm.operands.is_empty() && asm.alternative.is_none() {
            return Err(unsupported_asm(format!(
                "no usable constraint alternative: {:?}",
                asm.rejected
            )));
        }
        let x86_32 = self.tables.target.family == TargetFamily::X86;
        let mut options = asm_options(asm)?;
        if asm
            .operands
            .iter()
            .any(|operand| matches!(operand.selected, Some(ir::AsmOperandClass::Flags(_))))
        {
            options.retain(|option| *option != rust::AsmOption::PreservesFlags);
        }
        let mut operands = Vec::new();
        let mut explicit = Vec::new();
        let mut pinned_inputs: Vec<(&str, Expr)> = Vec::new();
        let mut direct_outputs = BTreeSet::new();
        let mut slots = Vec::new();
        let mut flags_inputs = Vec::new();
        let mut saved_rbx = None;
        let rbx_scratch = self.asm_rbx_scratch(asm)?;
        let mut reserved_operands: Vec<(&str, usize, bool, bool)> = Vec::new();
        let mut taken = asm
            .operands
            .iter()
            .flat_map(|operand| match &operand.selected {
                Some(ir::AsmOperandClass::Explicit(register)) => vec![register.canonical],
                Some(ir::AsmOperandClass::Pair { low, high }) => {
                    vec![low.canonical, high.canonical]
                }
                _ => Vec::new(),
            })
            .flatten()
            .chain(asm.clobbers.iter().filter_map(|clobber| match clobber {
                ir::AsmClobber::Register(register) => register.canonical,
                _ => None,
            }))
            .collect::<BTreeSet<_>>();
        let bare: BTreeSet<usize> = asm
            .pieces
            .iter()
            .filter_map(|piece| match piece {
                ir::AsmPiece::Operand {
                    index,
                    modifier: Some('V'),
                    ..
                } if x86 => Some(*index),
                _ => None,
            })
            .collect();
        let mut spills = Vec::new();
        for (operand, position) in asm.operands.iter().zip(stack_positions(asm)) {
            spills.push(match (position, &operand.selected) {
                (Some(position), _) => Some(SpillRegister::Stack(position)),
                (None, Some(ir::AsmOperandClass::Register(ir::AsmRegisterClass::MmxReg))) => {
                    let number = (0..MMX_REGISTERS.len())
                        .find(|number| taken.insert(MMX_REGISTERS[*number]))
                        .ok_or_else(|| unsupported_asm("no free mmx register"))?;
                    Some(SpillRegister::Mmx(number))
                }
                _ => None,
            });
        }
        let mut loads = Vec::new();
        let mut stores = Vec::new();
        let mut prefix = Vec::new();
        let mut writebacks = Writebacks::new(asm);
        for (index, operand) in asm.operands.iter().enumerate() {
            let explicit_class = matches!(operand.selected, Some(ir::AsmOperandClass::Explicit(_)));
            let fixed = match &operand.kind {
                ir::AsmOperandKind::In(value) => self.asm_fixed_input(value, explicit_class),
                ir::AsmOperandKind::Out { place, .. } => {
                    self.asm_fixed_place(place, explicit_class)
                }
                ir::AsmOperandKind::InOut { place, input, .. } => {
                    self.asm_fixed_place(place, explicit_class)
                        || input
                            .as_ref()
                            .is_some_and(|input| self.asm_fixed_input(&input.value, explicit_class))
                }
                _ => false,
            };
            let mut pinned = None;
            let mut reserved = None;
            let mut merged_rbx = false;
            if (x86 || family == TargetFamily::AArch64)
                && matches!(&operand.selected, Some(ir::AsmOperandClass::Explicit(register)) if register.canonical == Some("sp"))
            {
                let referenced = asm.pieces.iter().any(
                    |piece| matches!(piece, ir::AsmPiece::Operand { index: piece, .. } if *piece == index),
                );
                if referenced && !matches!(operand.kind, ir::AsmOperandKind::In(_)) {
                    return Err(unsupported_asm(
                        "stack pointer output referenced in the template",
                    ));
                }
                slots.push(Slot::Register("sp"));
                continue;
            }
            if fixed {
                return Err(unsupported_asm(
                    "register variable needs explicit register lowering",
                ));
            }
            if let Some(register) = spills[index] {
                let [load, store] = self.asm_spill(
                    statement,
                    operand,
                    register,
                    &mut operands,
                    &mut prefix,
                    &mut writebacks,
                )?;
                loads.extend(load);
                stores.extend(store);
                slots.push(Slot::Spill(register));
                continue;
            }
            let reg = match &operand.selected {
                Some(ir::AsmOperandClass::Immediate) => {
                    let ir::AsmOperandKind::In(value) = &operand.kind else {
                        return Err(unsupported_asm(format!("constant output {index}")));
                    };
                    let widened;
                    let value = match &value.node.value {
                        ValueKind::Constant(Number::Bool(flag)) => {
                            let mut byte = value.clone();
                            byte.ty = ir::Type::Numeric(ir::NumericType::Integer {
                                width: 8,
                                signed: false,
                                bit_precise: false,
                            });
                            byte.node.value =
                                ValueKind::Constant(Number::Integer(u8::from(*flag).into()));
                            widened = byte;
                            &widened
                        }
                        _ => value,
                    };
                    if !matches!(
                        value.node.value,
                        ValueKind::Constant(Number::Integer(_) | Number::SignedInteger(_))
                    ) {
                        return Err(unsupported_asm(format!(
                            "non-integer constant operand {index}"
                        )));
                    }
                    let zero = match &value.node.value {
                        ValueKind::Constant(Number::Integer(number)) => number.bits() == 0,
                        ValueKind::Constant(Number::SignedInteger(number)) => number.bits() == 0,
                        _ => false,
                    };
                    if family == TargetFamily::AArch64 && zero {
                        slots.push(Slot::Zero);
                        continue;
                    }
                    slots.push(Slot::Positional(operands.len()));
                    operands.push(rust::AsmOperand::Const(self.lower_value(value)?));
                    continue;
                }
                Some(ir::AsmOperandClass::Symbol) => {
                    let ir::AsmOperandKind::Symbol(symbol) = &operand.kind else {
                        return Err(unsupported_asm(format!("non-symbol operand {index}")));
                    };
                    if self.tables.asm_global_symbols.contains_key(&symbol.binding) {
                        slots.push(Slot::GlobalSymbol(symbol.binding));
                        continue;
                    }
                    slots.push(Slot::Positional(operands.len()));
                    operands.push(rust::AsmOperand::Sym(self.asm_symbol(symbol)?));
                    continue;
                }
                Some(ir::AsmOperandClass::Flags(_)) => {
                    let (ir::AsmOperandKind::Out { place, .. }
                    | ir::AsmOperandKind::InOut { place, .. }) = &operand.kind
                    else {
                        return Err(unsupported_asm("flag output without a place"));
                    };
                    let scratch = rust::Type::Prim(if x86 { Prim::U8 } else { Prim::U32 });
                    let reg = rust::AsmReg::Class(if x86 { "reg_byte" } else { "reg" }.into());
                    let direct = self.asm_direct_output(place, &reg, &scratch, &writebacks)?;
                    let output = self.asm_output(
                        place,
                        direct,
                        scratch,
                        &mut direct_outputs,
                        &mut prefix,
                        &mut writebacks,
                    )?;
                    let set = operands.len();
                    operands.push(rust::AsmOperand::Out {
                        reg,
                        late: operand.direction() == ir::AsmDirection::LateOut,
                        value: output,
                    });
                    let mut reference = None;
                    if x86
                        && asm.pieces.iter().any(|piece| {
                            matches!(piece, ir::AsmPiece::Operand { index: used, .. } if *used == index)
                        })
                    {
                        reference = Some(operands.len());
                        operands.push(if matches!(operand.kind, ir::AsmOperandKind::InOut { .. }) {
                            let value = self.asm_read(statement, place)?;
                            rust::AsmOperand::In {
                                reg: rust::AsmReg::Class("reg".into()),
                                value: self.asm_encode(
                                    value,
                                    &place.ty,
                                    &rust::Type::Prim(Prim::U32),
                                )?,
                            }
                        } else {
                            rust::AsmOperand::Out {
                                reg: rust::AsmReg::Class("reg".into()),
                                late: false,
                                value: Expr::var("_".into()),
                            }
                        });
                    }
                    slots.push(Slot::Flags(set, reference));
                    if !x86 && matches!(operand.kind, ir::AsmOperandKind::InOut { .. }) {
                        if arm {
                            return Err(unsupported_asm("arm read-write flags operand"));
                        }
                        let value = self.asm_read(statement, place)?;
                        let value =
                            self.asm_encode(value, &place.ty, &rust::Type::Prim(Prim::U64))?;
                        flags_inputs.push(operands.len());
                        operands.push(rust::AsmOperand::In {
                            reg: rust::AsmReg::Class("reg".into()),
                            value,
                        });
                    }
                    continue;
                }
                Some(ir::AsmOperandClass::Pair { low, high }) => {
                    let (Some(low), Some(high)) = (low.canonical, high.canonical) else {
                        return Err(unsupported_asm("unnamed register pair"));
                    };
                    slots.push(Slot::PairLow(low));
                    explicit.extend(self.asm_pair(
                        statement,
                        operand,
                        [low, high],
                        &mut prefix,
                        &mut writebacks,
                    )?);
                    continue;
                }
                Some(ir::AsmOperandClass::Memory)
                    if let Some(symbol) = operand
                        .address
                        .filter(|symbol| self.asm_memory_symbol(symbol)) =>
                {
                    if self.tables.asm_global_symbols.contains_key(&symbol.binding) {
                        slots.push(Slot::GlobalMemorySymbol(symbol.binding, symbol.offset));
                        continue;
                    }
                    slots.push(Slot::MemorySymbol(operands.len(), symbol.offset));
                    operands.push(rust::AsmOperand::Sym(self.asm_symbol(&ir::AsmSymbol {
                        offset: 0,
                        ..symbol
                    })?));
                    continue;
                }
                Some(ir::AsmOperandClass::Memory) => {
                    let address = match &operand.kind {
                        ir::AsmOperandKind::InPlace(place) => self.asm_address(place, false)?,
                        ir::AsmOperandKind::Memory { place, access } => {
                            self.asm_address(place, *access != ir::AsmAccess::Read)?
                        }
                        ir::AsmOperandKind::Out { place, .. }
                        | ir::AsmOperandKind::InOut {
                            place, input: None, ..
                        } => self.asm_address(place, true)?,
                        ir::AsmOperandKind::In(value) => {
                            let temp = self.next_temp();
                            prefix.push(Stmt::local(
                                rust::LocalOrigin::Synthetic,
                                temp.clone(),
                                false,
                                Some(self.lower_type(&value.ty)?),
                                Some(self.lower_value(value)?),
                            ));
                            Expr::AddrOf {
                                mutable: false,
                                expr: Box::new(Expr::var(temp.as_str().into())),
                            }
                        }
                        _ => {
                            return Err(unsupported_asm(format!("memory operand kind at {index}")));
                        }
                    };
                    slots.push(Slot::Positional(operands.len()));
                    operands.push(rust::AsmOperand::In {
                        reg: rust::AsmReg::Class("reg".into()),
                        value: address,
                    });
                    continue;
                }
                Some(ir::AsmOperandClass::Register(
                    class @ (ir::AsmRegisterClass::Reg | ir::AsmRegisterClass::RegAbcd),
                )) if bare.contains(&index) => {
                    let candidates: &[&'static str] = match class {
                        ir::AsmRegisterClass::RegAbcd => &["ax", "cx", "dx"],
                        _ if x86_32 => &["ax", "cx", "dx", "di"],
                        _ => &[
                            "ax", "cx", "dx", "si", "di", "r8", "r9", "r10", "r11", "r12", "r13",
                            "r14", "r15",
                        ],
                    };
                    let canonical = candidates
                        .iter()
                        .copied()
                        .find(|candidate| taken.insert(candidate))
                        .ok_or_else(|| unsupported_asm("no free register for %V"))?;
                    pinned = Some(canonical);
                    rust::AsmReg::Explicit(canonical.into())
                }
                Some(ir::AsmOperandClass::Register(
                    class @ (ir::AsmRegisterClass::Reg | ir::AsmRegisterClass::RegAbcd),
                )) => rust::AsmReg::Class(class.as_str().into()),
                Some(ir::AsmOperandClass::Register(
                    class @ (ir::AsmRegisterClass::XmmReg
                    | ir::AsmRegisterClass::YmmReg
                    | ir::AsmRegisterClass::ZmmReg
                    | ir::AsmRegisterClass::KReg),
                )) => {
                    self.asm_require_feature(*class, operand.width.unwrap_or_default())?;
                    rust::AsmReg::Class(class.as_str().into())
                }
                Some(ir::AsmOperandClass::Register(
                    class @ (ir::AsmRegisterClass::VReg | ir::AsmRegisterClass::VRegLow16),
                )) if !x86 => rust::AsmReg::Class(class.as_str().into()),
                Some(ir::AsmOperandClass::Register(ir::AsmRegisterClass::VRegLow8)) if !x86 => {
                    let canonical = ["v0", "v1", "v2", "v3", "v4", "v5", "v6", "v7"]
                        .into_iter()
                        .find(|candidate| taken.insert(candidate))
                        .ok_or_else(|| unsupported_asm("no free vreg_low8 register"))?;
                    pinned = Some(canonical);
                    rust::AsmReg::Explicit(canonical.into())
                }
                Some(ir::AsmOperandClass::Register(ir::AsmRegisterClass::RegPair))
                    if arm || x86_32 =>
                {
                    let pairs: &[[&'static str; 2]] = if arm {
                        &[["r0", "r1"], ["r2", "r3"], ["r4", "r5"], ["r8", "r9"]]
                    } else {
                        &[["eax", "edx"], ["ecx", "esi"]]
                    };
                    let [low, high] = pairs
                        .iter()
                        .copied()
                        .find(|pair| pair.iter().all(|register| !taken.contains(register)))
                        .ok_or_else(|| unsupported_asm("no free core register pair"))?;
                    taken.extend([low, high]);
                    slots.push(Slot::RegisterPair(low, high));
                    explicit.extend(self.asm_pair(
                        statement,
                        operand,
                        [low, high],
                        &mut prefix,
                        &mut writebacks,
                    )?);
                    continue;
                }
                Some(ir::AsmOperandClass::Register(class)) if arm => rust::AsmReg::Class(
                    match class {
                        ir::AsmRegisterClass::Reg => "reg",
                        ir::AsmRegisterClass::SReg => "sreg",
                        ir::AsmRegisterClass::SRegLow16 => "sreg_low16",
                        ir::AsmRegisterClass::DReg | ir::AsmRegisterClass::DRegLow16 => {
                            "dreg_low16"
                        }
                        ir::AsmRegisterClass::DRegLow8 => "dreg_low8",
                        class @ (ir::AsmRegisterClass::QReg
                        | ir::AsmRegisterClass::QRegLow8
                        | ir::AsmRegisterClass::QRegLow4) => {
                            if !self.target_features.contains(&"neon") {
                                return Err(unsupported_asm(format!(
                                    "{} operand needs neon on the function",
                                    class.as_str()
                                )));
                            }
                            self.dependencies.arm_neon_asm = true;
                            class.as_str()
                        }
                        class => {
                            return Err(unsupported_asm(format!(
                                "arm register class {}",
                                class.as_str()
                            )));
                        }
                    }
                    .into(),
                ),
                Some(ir::AsmOperandClass::Explicit(register)) if arm => {
                    let canonical = register
                        .canonical
                        .filter(|canonical| canonical.starts_with(['r', 's', 'd']))
                        .ok_or_else(|| {
                            unsupported_asm(format!("explicit register {}", register.spelling))
                        })?;
                    match canonical {
                        "r13" | "r15" => {
                            return Err(unsupported_asm(format!(
                                "reserved register operand {canonical}"
                            )));
                        }
                        "r6" | "r11"
                            if reserved_operands
                                .iter()
                                .any(|(register, ..)| *register == canonical) =>
                        {
                            return Err(unsupported_asm(format!(
                                "second reserved register operand {canonical}"
                            )));
                        }
                        "r6" | "r11" => {
                            reserved = Some(canonical);
                            rust::AsmReg::Class("reg".into())
                        }
                        _ => {
                            pinned = Some(canonical);
                            rust::AsmReg::Explicit(canonical.into())
                        }
                    }
                }
                Some(ir::AsmOperandClass::Explicit(register)) if !x86 => {
                    let canonical = register
                        .canonical
                        .filter(|canonical| canonical.starts_with(['x', 'v']))
                        .ok_or_else(|| {
                            unsupported_asm(format!("explicit register {}", register.spelling))
                        })?;
                    if matches!(canonical, "x19" | "x29") {
                        if reserved_operands
                            .iter()
                            .any(|(register, ..)| *register == canonical)
                        {
                            return Err(unsupported_asm(format!(
                                "second reserved register operand {canonical}"
                            )));
                        }
                        reserved = Some(canonical);
                        rust::AsmReg::Class("reg".into())
                    } else {
                        pinned = Some(canonical);
                        rust::AsmReg::Explicit(canonical.into())
                    }
                }
                Some(ir::AsmOperandClass::Register(ir::AsmRegisterClass::RegLegacy)) => {
                    let canonical = ["ax", "cx", "dx", "si", "di"]
                        .into_iter()
                        .filter(|candidate| !x86_32 || *candidate != "si")
                        .find(|candidate| taken.insert(candidate))
                        .ok_or_else(|| unsupported_asm("no free legacy register"))?;
                    pinned = Some(canonical);
                    rust::AsmReg::Explicit(canonical.into())
                }
                Some(ir::AsmOperandClass::Explicit(register)) => {
                    let canonical = register
                        .canonical
                        .filter(|canonical| gpr_name(canonical, None, 64).is_some())
                        .ok_or_else(|| {
                            unsupported_asm(format!("explicit register {}", register.spelling))
                        })?;
                    match canonical {
                        "sp" => {
                            return Err(unsupported_asm("reserved register operand sp"));
                        }
                        "bp" | "si" if canonical == "bp" || x86_32 => {
                            if reserved_operands
                                .iter()
                                .any(|(register, ..)| *register == canonical)
                            {
                                return Err(unsupported_asm(format!(
                                    "second reserved register operand {canonical}"
                                )));
                            }
                            reserved = Some(canonical);
                            rust::AsmReg::Class("reg".into())
                        }
                        "bx" if x86_32 => {
                            pinned = Some(canonical);
                            rust::AsmReg::Explicit(canonical.into())
                        }
                        "bx" if saved_rbx.is_some() => {
                            merged_rbx = true;
                            rust::AsmReg::Class("reg".into())
                        }
                        "bx" => {
                            saved_rbx = Some(operands.len());
                            rust::AsmReg::Class("reg".into())
                        }
                        _ => {
                            pinned = Some(canonical);
                            rust::AsmReg::Explicit(canonical.into())
                        }
                    }
                }
                selected => return Err(unsupported_asm(format!("operand {index}: {selected:?}"))),
            };
            let scratch = match &rbx_scratch {
                Some(scratch) if explicit_class && pinned.is_none() && reserved.is_none() => {
                    scratch.clone()
                }
                _ => self.asm_scratch_type(operand)?,
            };
            let mut encoded_input = None;
            let lowered = match &operand.kind {
                ir::AsmOperandKind::In(value) => {
                    let input = self.lower_value(value)?;
                    let encoded = self.asm_encode(input, &value.ty, &scratch)?;
                    encoded_input = Some(encoded.clone());
                    rust::AsmOperand::In {
                        reg,
                        value: self.asm_uncast(encoded, &value.ty, &scratch)?,
                    }
                }
                ir::AsmOperandKind::Out { place, .. } if matches!(place.kind, PlaceKind::Binding(id) if self.unread_capture(id)) => {
                    rust::AsmOperand::Out {
                        reg,
                        late: operand.direction() == ir::AsmDirection::LateOut,
                        value: Expr::var("_".into()),
                    }
                }
                ir::AsmOperandKind::Out { place, .. } | ir::AsmOperandKind::InOut { place, .. } => {
                    let direct = self.asm_direct_output(place, &reg, &scratch, &writebacks)?;
                    let output = self.asm_output(
                        place,
                        direct,
                        scratch.clone(),
                        &mut direct_outputs,
                        &mut prefix,
                        &mut writebacks,
                    )?;
                    let late = matches!(
                        operand.direction(),
                        ir::AsmDirection::LateOut | ir::AsmDirection::InLateOut
                    );
                    match &operand.kind {
                        ir::AsmOperandKind::InOut { input, .. } => {
                            let (value, ty) = match input {
                                Some(input) => (self.lower_value(&input.value)?, &input.value.ty),
                                None => (self.asm_read(statement, place)?, &place.ty),
                            };
                            let encoded = self.asm_encode(value, ty, &scratch)?;
                            encoded_input = Some(encoded.clone());
                            let input = if matches!(&output, Expr::Var { name, .. } if direct_outputs.contains(name))
                            {
                                self.asm_uncast(encoded, ty, &scratch)?
                            } else {
                                encoded
                            };
                            rust::AsmOperand::InOut {
                                reg,
                                late,
                                input,
                                output,
                            }
                        }
                        _ => rust::AsmOperand::Out {
                            reg,
                            late,
                            value: output,
                        },
                    }
                }
                _ => return Err(unsupported_asm(format!("operand kind at {index}"))),
            };
            if let Some(canonical) = reserved {
                let (input, output, lowered) = match lowered {
                    rust::AsmOperand::Out { reg, value, .. } => (
                        false,
                        true,
                        rust::AsmOperand::Out {
                            reg,
                            late: false,
                            value,
                        },
                    ),
                    rust::AsmOperand::InOut {
                        reg, input, output, ..
                    } => (
                        true,
                        true,
                        rust::AsmOperand::InOut {
                            reg,
                            late: false,
                            input,
                            output,
                        },
                    ),
                    lowered => (true, false, lowered),
                };
                reserved_operands.push((canonical, operands.len(), input, output));
                slots.push(Slot::Register(canonical));
                operands.push(lowered);
                continue;
            }
            if merged_rbx {
                let slot = saved_rbx.ok_or(Invariant::AsmOperandIndex(index))?;
                let discarded = |output: &Expr| matches!(output, Expr::Var { name, .. } if name.as_str() == "_");
                let (input, output) = match (&operands[slot], lowered) {
                    (
                        rust::AsmOperand::Out { value, .. },
                        rust::AsmOperand::In { value: input, .. },
                    ) => (input, value.clone()),
                    (
                        rust::AsmOperand::InOut { input, output, .. },
                        rust::AsmOperand::Out { value, .. },
                    ) if discarded(output) => (input.clone(), value),
                    _ => return Err(unsupported_asm("second rbx operand")),
                };
                operands[slot] = rust::AsmOperand::InOut {
                    reg: rust::AsmReg::Class("reg".into()),
                    late: false,
                    input,
                    output,
                };
                slots.push(Slot::Register("bx"));
                continue;
            }
            match (pinned, lowered) {
                (None, lowered) if explicit_class && saved_rbx == Some(operands.len()) => {
                    slots.push(Slot::Register("bx"));
                    operands.push(match lowered {
                        rust::AsmOperand::In { reg, value } => rust::AsmOperand::InOut {
                            reg,
                            late: false,
                            input: value,
                            output: Expr::var("_".into()),
                        },
                        rust::AsmOperand::Out { reg, value, .. } => rust::AsmOperand::Out {
                            reg,
                            late: false,
                            value,
                        },
                        rust::AsmOperand::InOut {
                            reg, input, output, ..
                        } => rust::AsmOperand::InOut {
                            reg,
                            late: false,
                            input,
                            output,
                        },
                        lowered => lowered,
                    });
                }
                (Some(canonical), lowered) => {
                    slots.push(Slot::Register(canonical));
                    if let Some(encoded) = encoded_input {
                        if matches!(lowered, rust::AsmOperand::In { .. })
                            && let Some((_, previous)) =
                                pinned_inputs.iter().find(|(name, _)| *name == canonical)
                        {
                            if *previous != encoded {
                                return Err(unsupported_asm(format!(
                                    "two different inputs in register {canonical}"
                                )));
                            }
                            continue;
                        }
                        pinned_inputs.push((canonical, encoded));
                    }
                    explicit.push(lowered);
                }
                (_, lowered) => {
                    slots.push(Slot::Positional(operands.len()));
                    operands.push(lowered);
                }
            }
        }
        let mut saved_rbx = saved_rbx.map(|slot| (slot, true));
        let mut saved_reserved = Vec::new();
        let mut clobbered = BTreeSet::new();
        for (register, slot, input, output) in reserved_operands {
            clobbered.insert(register);
            saved_reserved.push((register, operands.len(), Some((slot, input, output))));
            operands.push(rust::AsmOperand::Out {
                reg: rust::AsmReg::Class("reg".into()),
                late: false,
                value: Expr::var("_".into()),
            });
        }
        let position = |spill: &Spill| match spill.register {
            SpillRegister::Stack(position) => Some(position),
            SpillRegister::Mmx(_) => None,
        };
        for spills in [&loads, &stores] {
            let mut positions = spills.iter().filter_map(position).collect::<Vec<_>>();
            positions.sort_unstable();
            if positions.len() > STACK_REGISTERS.len()
                || positions.iter().copied().ne(0..positions.len())
            {
                return Err(unsupported_asm(format!("x87 stack layout {positions:?}")));
            }
        }
        loads.sort_by_key(|spill| std::cmp::Reverse(position(spill)));
        stores.sort_by_key(position);
        let pops = asm
            .operands
            .iter()
            .zip(&spills)
            .filter(|(operand, register)| match (&operand.kind, register) {
                (ir::AsmOperandKind::In(_), Some(SpillRegister::Stack(position))) => {
                    !asm.clobbers.iter().any(|clobber| {
                        matches!(clobber, ir::AsmClobber::Register(register)
                            if register.canonical == Some(STACK_REGISTERS[*position]))
                    })
                }
                _ => false,
            })
            .count();
        let mut spilled = Vec::new();
        for register in spills.iter().flatten() {
            match register {
                SpillRegister::Stack(_) if !clobbered.contains("st") => {
                    clobbered.extend(STACK_REGISTERS);
                    spilled
                        .extend((0..STACK_REGISTERS.len()).map(|number| format!("st({number})")));
                }
                SpillRegister::Stack(_) => {}
                SpillRegister::Mmx(number) => spilled.push(MMX_REGISTERS[*number].to_string()),
            }
        }
        explicit.extend(spilled.into_iter().map(|name| rust::AsmOperand::Out {
            reg: rust::AsmReg::Explicit(name),
            late: true,
            value: Expr::var("_".into()),
        }));
        for clobber in &asm.clobbers {
            if let ir::AsmClobber::Register(register) = clobber {
                let canonical = register.canonical.ok_or_else(|| {
                    unsupported_asm(format!("unknown clobber {}", register.spelling))
                })?;
                if arm {
                    if matches!(canonical, "r13" | "r15" | "vfpcc") {
                        return Err(unsupported_asm(format!("clobber {canonical}")));
                    }
                    if matches!(canonical, "r6" | "r11") {
                        if clobbered.insert(canonical) {
                            saved_reserved.push((canonical, operands.len(), None));
                            operands.push(rust::AsmOperand::Out {
                                reg: rust::AsmReg::Class("reg".into()),
                                late: false,
                                value: Expr::var("_".into()),
                            });
                        }
                        continue;
                    }
                    for name in arm_clobbers(canonical) {
                        if clobbered.insert(name) {
                            explicit.push(rust::AsmOperand::Out {
                                reg: rust::AsmReg::Explicit(name.into()),
                                late: false,
                                value: Expr::var("_".into()),
                            });
                        }
                    }
                    continue;
                }
                if matches!(canonical, "x19" | "x29" if !x86)
                    || matches!(canonical, "bp" | "sp" if x86)
                    || matches!(canonical, "si" if x86_32)
                {
                    if clobbered.insert(canonical) {
                        saved_reserved.push((canonical, operands.len(), None));
                        operands.push(rust::AsmOperand::Out {
                            reg: rust::AsmReg::Class("reg".into()),
                            late: false,
                            value: Expr::var("_".into()),
                        });
                    }
                    continue;
                }
                let predicate = canonical
                    .strip_prefix('p')
                    .is_some_and(|number| number.parse::<u8>().is_ok_and(|number| number <= 15));
                if !x86 && matches!(canonical, "za" | "zt0" | "fpmr") {
                    continue;
                }
                if !x86 && canonical == "vg" {
                    let module_sve = matches!(
                        self.tables.target.isa,
                        TargetIsa::AArch64(isa) if [
                            AArch64Feature::Sve,
                            AArch64Feature::Sve2,
                            AArch64Feature::Sve2p1,
                        ]
                        .into_iter()
                        .any(|feature| isa.features.contains(feature))
                    );
                    if module_sve
                        || self
                            .target_features
                            .iter()
                            .any(|feature| feature.starts_with("sve") || feature.starts_with("sme"))
                    {
                        return Err(unsupported_asm("vg clobber in an SVE function"));
                    }
                    continue;
                }
                if !x86 && !canonical.starts_with(['x', 'v']) && !predicate && canonical != "ffr" {
                    return Err(unsupported_asm(format!("clobber {canonical}")));
                }
                if !clobbered.insert(canonical) {
                    continue;
                }
                if canonical == "bx" && !x86_32 {
                    if saved_rbx.is_none() {
                        saved_rbx = Some((operands.len(), false));
                        operands.push(rust::AsmOperand::Out {
                            reg: rust::AsmReg::Class("reg".into()),
                            late: false,
                            value: Expr::var("_".into()),
                        });
                    }
                    continue;
                }
                explicit.push(rust::AsmOperand::Out {
                    reg: rust::AsmReg::Explicit(canonical.into()),
                    late: false,
                    value: Expr::var("_".into()),
                });
            }
        }
        let label_slots: Vec<_> = (0..labels)
            .map(|index| {
                operands.push(rust::AsmOperand::Label {
                    state: Expr::var(control_flow::ASM_TARGET.into()),
                    value: control_flow::asm_target_value(labels, index),
                });
                operands.len() - 1
            })
            .collect();
        let mut names = AsmNames::new(
            &self.tables.asm_names,
            &self.tables.asm_global_symbols,
            operands.len(),
        );
        let mut template = asm_template(asm, family, &slots, &label_slots, entry, &mut names)?;
        self.dependencies.named_asm_labels |= defines_named_label(&template.to_string());
        for id in names.used {
            operands.push(rust::AsmOperand::Sym(self.asm_symbol(&ir::AsmSymbol {
                binding: id,
                offset: 0,
            })?));
        }
        if !loads.is_empty() || !stores.is_empty() {
            let pop = x86_syntax(asm).line(x86::Inst::FstpSt(0));
            template.wrap(
                loads
                    .iter()
                    .map(|spill| spill_instruction(asm, family, spill, true)),
                stores
                    .iter()
                    .map(|spill| spill_instruction(asm, family, spill, false))
                    .chain(std::iter::repeat_n(pop, pops)),
            );
        }
        if !stores.is_empty() {
            options.retain(|option| {
                !matches!(
                    option,
                    rust::AsmOption::Pure | rust::AsmOption::NoMem | rust::AsmOption::ReadOnly
                )
            });
        } else if !loads.is_empty() {
            for option in &mut options {
                if matches!(option, rust::AsmOption::NoMem) {
                    *option = rust::AsmOption::ReadOnly;
                }
            }
        }
        for slot in flags_inputs.into_iter().rev() {
            template.prepend(a64::Inst::MsrNzcv(Operand::aarch64(slot, a64::Modifier::X)));
        }
        if let Some((slot, swap)) = saved_rbx {
            let scratch = Operand::x86(slot, x86::Modifier::Qword);
            let rbx = x86::Reg::Gpr(x86::Gpr::Bx, x86::Width::Qword);
            let (save, restore) = match swap {
                true => (x86::Inst::xchg(scratch, rbx), x86::Inst::xchg(scratch, rbx)),
                false => (x86::Inst::mov(scratch, rbx), x86::Inst::mov(rbx, scratch)),
            };
            let syntax = x86_syntax(asm);
            template.wrap([syntax.line(save)], [syntax.line(restore)]);
        }
        for (register, scratch, operand) in saved_reserved {
            let mut save = vec![reserved_move(asm, family, register, scratch, false)?];
            let mut restore = vec![reserved_move(asm, family, register, scratch, true)?];
            if let Some((slot, input, output)) = operand {
                if input {
                    save.push(reserved_move(asm, family, register, slot, true)?);
                }
                if output {
                    restore.insert(0, reserved_move(asm, family, register, slot, false)?);
                }
            }
            template.wrap(save, restore);
        }
        operands.extend(explicit);
        self.dependencies.asm_unwind |= options.contains(&rust::AsmOption::MayUnwind);
        self.dependencies.asm_goto_with_outputs |= labels != 0
            && operands.iter().any(|operand| {
                matches!(
                    operand,
                    rust::AsmOperand::Out { .. } | rust::AsmOperand::InOut { .. }
                )
            });
        prefix.push(Stmt::InlineAsm(rust::InlineAsm {
            template,
            operands,
            options,
            kind: rust::AsmKind::Statement,
        }));
        prefix.extend(writebacks.stmts);
        Ok(Stmt::Block(rust::Block {
            stmts: prefix,
            tail: None,
        }))
    }
}
