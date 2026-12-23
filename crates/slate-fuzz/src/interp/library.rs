use super::builtins::wrong_arguments;
use super::decimal;
use super::error::ExitStatus;
use super::memory::Pointer;
use super::{
    AllocId, BigInt, Byte, FastInt, FloatVal, IntType, Interpreter, Provenance, Round, Site, Stop,
    Type, UbKind, Val, ValOutcome, Value, float, pointer_width, unsupported,
};
use slate_ir::FloatType;

const FLOAT_SUFFIXES: [&str; 12] = [
    "", "f", "l", "f16", "f32", "f64", "f128", "f32x", "f64x", "bf16", "f16b", "q",
];

const MATH: [&str; 27] = [
    "fabs",
    "copysign",
    "floor",
    "ceil",
    "trunc",
    "round",
    "roundeven",
    "rint",
    "nearbyint",
    "sqrt",
    "fma",
    "fmin",
    "fmax",
    "fdim",
    "fmod",
    "remainder",
    "ldexp",
    "scalbn",
    "scalbln",
    "lround",
    "llround",
    "lrint",
    "llrint",
    "creal",
    "cimag",
    "conj",
    "signbit",
];

const LIBRARY: [&str; 62] = [
    "abort",
    "exit",
    "_exit",
    "_Exit",
    "quick_exit",
    "malloc",
    "calloc",
    "realloc",
    "reallocarray",
    "aligned_alloc",
    "free",
    "memcpy",
    "mempcpy",
    "memmove",
    "memset",
    "memcmp",
    "memchr",
    "memrchr",
    "bcmp",
    "bzero",
    "bcopy",
    "strlen",
    "strnlen",
    "strcmp",
    "strncmp",
    "strchr",
    "strrchr",
    "strcpy",
    "strncpy",
    "stpcpy",
    "stpncpy",
    "strcat",
    "strncat",
    "strstr",
    "strpbrk",
    "strspn",
    "strcspn",
    "strdup",
    "strndup",
    "abs",
    "labs",
    "llabs",
    "imaxabs",
    "ffs",
    "ffsl",
    "ffsll",
    "fegetround",
    "fesetround",
    "alloca",
    "isalnum",
    "isalpha",
    "isblank",
    "iscntrl",
    "isdigit",
    "isgraph",
    "islower",
    "isprint",
    "ispunct",
    "isspace",
    "isupper",
    "tolower",
    "toupper",
];

fn math_function(name: &str) -> Option<&'static str> {
    MATH.into_iter().find(|function| {
        name.strip_prefix(function)
            .is_some_and(|suffix| FLOAT_SUFFIXES.contains(&suffix))
    })
}

fn decimal_function(name: &str) -> Option<(&'static str, FloatType)> {
    ["inf", "nans", "nan", "fabs"]
        .into_iter()
        .find_map(|function| {
            let format = match name.strip_prefix(function)? {
                "d32" => FloatType::D32,
                "d64" => FloatType::D64,
                "d128" | "d64x" => FloatType::D128,
                _ => return None,
            };
            Some((function, format))
        })
}

fn checked_function(name: &str) -> Option<&str> {
    let name = name.strip_prefix("__")?.strip_suffix("_chk")?;
    matches!(
        name,
        "memcpy"
            | "mempcpy"
            | "memmove"
            | "memset"
            | "strcpy"
            | "stpcpy"
            | "strncpy"
            | "stpncpy"
            | "strcat"
            | "strncat"
    )
    .then_some(name)
}

pub(super) fn is_library_function(name: &str) -> bool {
    LIBRARY.contains(&name)
        || math_function(name).is_some()
        || super::openmp::is_openmp_function(name)
        || checked_function(name).is_some()
}

fn advance(pointer: Pointer, distance: u64) -> Pointer {
    Pointer {
        offset: pointer.offset + i128::from(distance),
        ..pointer
    }
}

fn length(int: &FastInt) -> Result<u64, Stop> {
    u64::try_from(int.to_bigint()).map_err(|_| Stop::Unsupported("length argument".into()))
}

fn classify(name: &str, c: u8) -> bool {
    match name {
        "isalnum" => c.is_ascii_alphanumeric(),
        "isalpha" => c.is_ascii_alphabetic(),
        "isblank" => c == b' ' || c == b'\t',
        "iscntrl" => c.is_ascii_control(),
        "isdigit" => c.is_ascii_digit(),
        "isgraph" => c.is_ascii_graphic(),
        "islower" => c.is_ascii_lowercase(),
        "isprint" => c == b' ' || c.is_ascii_graphic(),
        "ispunct" => c.is_ascii_punctuation(),
        "isspace" => c == b'\x0b' || c.is_ascii_whitespace(),
        _ => c.is_ascii_uppercase(),
    }
}

impl<'m> Interpreter<'m> {
    pub(super) fn library_call(
        &mut self,
        value: &Value,
        name: &str,
        arguments: &[Value],
        operands: &[Val],
        at: &Site,
    ) -> Result<Option<Option<Val>>, Stop> {
        if let Some(function) = checked_function(name) {
            let Some((Val::Int(limit), operands)) = operands.split_last() else {
                return wrong_arguments(name);
            };
            if self.bytes_written(function, operands, at)? > length(limit)? {
                return Err(Stop::Exit(ExitStatus::Abort));
            }
            return self
                .library_function(value, function, operands, at)
                .map(Some);
        }
        if let Some((function, format)) = decimal_function(name) {
            return self
                .decimal_function(function, format, operands, at)
                .map(Some);
        }
        if let Some(function) = math_function(name) {
            return self
                .math(value, function, arguments, operands, at)
                .map(Some);
        }
        if !LIBRARY.contains(&name) {
            return Ok(None);
        }
        self.library_function(value, name, operands, at).map(Some)
    }

    fn library_function(
        &mut self,
        value: &Value,
        name: &str,
        operands: &[Val],
        at: &Site,
    ) -> ValOutcome {
        self.burn()?;
        match (name, operands) {
            ("abort", _) => Err(Stop::Exit(ExitStatus::Abort)),
            ("exit" | "_exit" | "_Exit" | "quick_exit", [Val::Int(status)]) => {
                let status = i32::try_from(status.to_bigint()).unwrap_or(0);
                Err(Stop::Exit(ExitStatus::Code(status)))
            }
            ("alloca", [Val::Int(size)]) => self.alloca(value, size, None),
            ("abs" | "labs" | "llabs" | "imaxabs", [Val::Int(int)]) => {
                let magnitude = BigInt::from(int.to_bigint().magnitude().clone());
                if !int.ty.fits(&magnitude) {
                    return Err(Stop::Ub {
                        kind: UbKind::SignedOverflow,
                        at: at.clone(),
                    });
                }
                self.integer(value, &magnitude)
            }
            ("ffs" | "ffsl" | "ffsll", [Val::Int(int)]) => {
                let position = int
                    .to_bigint()
                    .trailing_zeros()
                    .map_or(0, |zeros| zeros + 1);
                self.integer(value, &BigInt::from(position))
            }
            ("tolower" | "toupper", [Val::Int(int)]) => {
                let converted = match u8::try_from(int.to_bigint()) {
                    Ok(c) if name == "tolower" => BigInt::from(c.to_ascii_lowercase()),
                    Ok(c) => BigInt::from(c.to_ascii_uppercase()),
                    Err(_) => self.end_of_file(int, at)?,
                };
                self.integer(value, &converted)
            }
            (name, [Val::Int(int)]) if name.starts_with("is") => {
                let holds = match u8::try_from(int.to_bigint()) {
                    Ok(c) => classify(name, c),
                    Err(_) => self.end_of_file(int, at).map(|_| false)?,
                };
                self.integer(value, &BigInt::from(u8::from(holds)))
            }
            ("fegetround", []) => {
                let code = self.environment_code(self.rounding_mode)?;
                self.integer(value, &BigInt::from(code))
            }
            ("fesetround", [Val::Int(code)]) => {
                let code = code.to_bigint();
                let modes = [
                    Round::NearestTiesToEven,
                    Round::TowardNegative,
                    Round::TowardPositive,
                    Round::TowardZero,
                ];
                let mut failed = 1;
                for mode in modes {
                    if BigInt::from(self.environment_code(mode)?) == code {
                        self.rounding_mode = mode;
                        failed = 0;
                    }
                }
                self.integer(value, &BigInt::from(failed))
            }
            ("malloc", [Val::Int(size)]) => self.heap(value, length(size)?, 0, Byte::UNINIT),
            ("calloc" | "reallocarray", _) | ("aligned_alloc" | "realloc" | "free", _) => {
                self.allocation(value, name, operands, at)
            }
            _ if name.starts_with("mem") || name.starts_with('b') => {
                self.memory_function(value, name, operands, at)
            }
            _ if name.starts_with("st") => self.string_function(value, name, operands, at),
            _ => wrong_arguments(name),
        }
    }

    fn end_of_file(&self, int: &FastInt, at: &Site) -> Result<BigInt, Stop> {
        let int = int.to_bigint();
        if int == BigInt::from(-1) {
            Ok(int)
        } else {
            Err(Stop::Ub {
                kind: UbKind::BuiltinArgument,
                at: at.clone(),
            })
        }
    }

    fn environment_code(&self, mode: Round) -> Result<u32, Stop> {
        let triple = self.module.target.triple.to_string();
        let [down, up, zero] = if triple.starts_with("x86") || triple.starts_with("i686") {
            if triple.contains("windows") {
                [0x100, 0x200, 0x300]
            } else {
                [0x400, 0x800, 0xc00]
            }
        } else {
            [0x80_0000, 0x40_0000, 0xc0_0000]
        };
        Ok(match mode {
            Round::NearestTiesToEven => 0,
            Round::TowardNegative => down,
            Round::TowardPositive => up,
            Round::TowardZero => zero,
            Round::NearestTiesToAway => return unsupported("rounding mode"),
        })
    }

    /// The current mode as a `FLT_ROUNDS` value.
    pub(super) fn rounding_code(&self) -> u8 {
        match self.rounding_mode {
            Round::TowardZero => 0,
            Round::NearestTiesToEven => 1,
            Round::TowardPositive => 2,
            Round::TowardNegative => 3,
            Round::NearestTiesToAway => 4,
        }
    }

    pub(super) fn set_rounding_code(&mut self, code: &BigInt, at: &Site) -> Result<(), Stop> {
        self.rounding_mode = match u8::try_from(code) {
            Ok(0) => Round::TowardZero,
            Ok(1) => Round::NearestTiesToEven,
            Ok(2) => Round::TowardPositive,
            Ok(3) => Round::TowardNegative,
            _ => {
                return Err(Stop::Ub {
                    kind: UbKind::BuiltinArgument,
                    at: at.clone(),
                });
            }
        };
        Ok(())
    }

    fn heap(&mut self, value: &Value, size: u64, align: u64, fill: Byte) -> ValOutcome {
        let width = pointer_width(self.module, &value.ty)?;
        let align = align.max(self.module.target.pointer.size_bytes * 2);
        self.memory_dirty = true;
        let alloc = self.memory.alloc(size, align, fill, false)?;
        if let Some(object) = self.memory.get_mut(alloc) {
            object.dynamic = true;
        }
        Ok(Some(Val::Ptr(Pointer {
            prov: Some(Provenance::Alloc(alloc)),
            offset: 0,
            width,
        })))
    }

    fn dynamic_object(&self, pointer: Pointer, at: &Site) -> Result<AllocId, Stop> {
        let invalid = |kind| Stop::Ub {
            kind,
            at: at.clone(),
        };
        let Some(Provenance::Alloc(alloc)) = pointer.prov else {
            return Err(invalid(UbKind::InvalidFree));
        };
        match self.memory.get(alloc) {
            Some(object) if object.dynamic && object.live && pointer.offset == 0 => Ok(alloc),
            Some(object) if object.dynamic && !object.live => Err(invalid(UbKind::UseAfterScope)),
            _ => Err(invalid(UbKind::InvalidFree)),
        }
    }

    fn allocation(&mut self, value: &Value, name: &str, operands: &[Val], at: &Site) -> ValOutcome {
        let null = |this: &Self| {
            Ok(Some(Val::Ptr(Pointer {
                prov: None,
                offset: 0,
                width: pointer_width(this.module, &value.ty)?,
            })))
        };
        match (name, operands) {
            ("calloc", [Val::Int(count), Val::Int(size)]) => {
                match length(count)?.checked_mul(length(size)?) {
                    Some(size) => self.heap(value, size, 0, Byte::zero()),
                    None => null(self),
                }
            }
            ("aligned_alloc", [Val::Int(align), Val::Int(size)]) => {
                self.heap(value, length(size)?, length(align)?, Byte::UNINIT)
            }
            ("free", [Val::Ptr(pointer)]) if pointer.is_null() => Ok(None),
            ("free", [Val::Ptr(pointer)]) => {
                let alloc = self.dynamic_object(*pointer, at)?;
                self.memory.free(alloc);
                Ok(None)
            }
            ("realloc", [Val::Ptr(pointer), Val::Int(size)]) => {
                self.reallocate(value, *pointer, length(size)?, at)
            }
            ("reallocarray", [Val::Ptr(pointer), Val::Int(count), Val::Int(size)]) => {
                match length(count)?.checked_mul(length(size)?) {
                    Some(size) => self.reallocate(value, *pointer, size, at),
                    None => null(self),
                }
            }
            _ => wrong_arguments(name),
        }
    }

    fn reallocate(&mut self, value: &Value, old: Pointer, size: u64, at: &Site) -> ValOutcome {
        let kept = if old.is_null() {
            None
        } else {
            Some(self.dynamic_object(old, at)?)
        };
        let new = self.heap(value, size, 0, Byte::UNINIT)?;
        let (Some(kept), Some(Val::Ptr(pointer))) = (kept, &new) else {
            return Ok(new);
        };
        let bytes = self.memory.get(kept).map(|object| object.bytes.clone());
        let mut bytes = bytes.unwrap_or_default();
        bytes.truncate(size as usize);
        self.write_bytes(*pointer, &bytes, at)?;
        self.memory.free(kept);
        Ok(new)
    }

    pub(super) fn read_bytes(
        &mut self,
        pointer: Pointer,
        size: u64,
        at: &Site,
    ) -> Result<Vec<Byte>, Stop> {
        if size == 0 {
            return Ok(Vec::new());
        }
        let (alloc, offset) = self.resolve_ptr_memory(pointer, size, at.clone())?;
        Ok(self
            .memory
            .check_read(alloc, offset, size, at.clone())?
            .to_vec())
    }

    pub(super) fn write_bytes(
        &mut self,
        pointer: Pointer,
        bytes: &[Byte],
        at: &Site,
    ) -> Result<(), Stop> {
        if bytes.is_empty() {
            return Ok(());
        }
        let size = bytes.len() as u64;
        let (alloc, offset) = self.resolve_ptr_memory(pointer, size, at.clone())?;
        self.memory
            .check_write(alloc, offset, size, at.clone())?
            .copy_from_slice(bytes);
        Ok(())
    }

    fn concrete(&mut self, mut bytes: Vec<Byte>, at: &Site) -> Result<Vec<u8>, Stop> {
        self.memory.expose(&mut bytes);
        self.memory.choices.fill(&mut bytes);
        bytes
            .into_iter()
            .map(|byte| match byte {
                Byte::Bits { value, init: 0xFF } => Ok(value),
                _ => Err(Stop::Ub {
                    kind: UbKind::UninitializedRead,
                    at: at.clone(),
                }),
            })
            .collect()
    }

    fn byte(&mut self, pointer: Pointer, index: u64, at: &Site) -> Result<u8, Stop> {
        self.burn()?;
        let bytes = self.read_bytes(advance(pointer, index), 1, at)?;
        Ok(self.concrete(bytes, at)?[0])
    }

    /// The characters before the terminator, reading at most `limit` bytes.
    fn string(&mut self, pointer: Pointer, limit: u64, at: &Site) -> Result<Vec<u8>, Stop> {
        let mut string = Vec::new();
        while (string.len() as u64) < limit {
            match self.byte(pointer, string.len() as u64, at)? {
                0 => break,
                byte => string.push(byte),
            }
        }
        Ok(string)
    }

    fn copy(&mut self, to: Pointer, from: Pointer, size: u64, at: &Site) -> Result<(), Stop> {
        let bytes = self.read_bytes(from, size, at)?;
        self.write_bytes(to, &bytes, at)
    }

    fn check_overlap(
        &mut self,
        (to, written): (Pointer, u64),
        (from, read): (Pointer, u64),
        at: &Site,
    ) -> Result<(), Stop> {
        let (to, from) = (self.memory.addr_of(to), self.memory.addr_of(from));
        if to != from && to < from.saturating_add(read) && from < to.saturating_add(written) {
            return Err(Stop::Ub {
                kind: UbKind::OverlappingCopy,
                at: at.clone(),
            });
        }
        Ok(())
    }

    fn ordering(&self, value: &Value, order: std::cmp::Ordering) -> ValOutcome {
        self.integer(value, &BigInt::from(order as i8))
    }

    fn memory_function(
        &mut self,
        value: &Value,
        name: &str,
        operands: &[Val],
        at: &Site,
    ) -> ValOutcome {
        let null = |this: &Self| {
            Ok(Some(Val::Ptr(Pointer {
                prov: None,
                offset: 0,
                width: pointer_width(this.module, &value.ty)?,
            })))
        };
        match (name, operands) {
            ("memcpy" | "mempcpy", [Val::Ptr(to), Val::Ptr(from), Val::Int(size)]) => {
                let size = length(size)?;
                self.check_overlap((*to, size), (*from, size), at)?;
                self.copy(*to, *from, size, at)?;
                let end = if name == "mempcpy" { size } else { 0 };
                Ok(Some(Val::Ptr(advance(*to, end))))
            }
            ("memmove", [Val::Ptr(to), Val::Ptr(from), Val::Int(size)]) => {
                self.copy(*to, *from, length(size)?, at)?;
                Ok(Some(Val::Ptr(*to)))
            }
            ("bcopy", [Val::Ptr(from), Val::Ptr(to), Val::Int(size)]) => {
                self.copy(*to, *from, length(size)?, at)?;
                Ok(None)
            }
            ("memset", [Val::Ptr(to), Val::Int(byte), Val::Int(size)]) => {
                let byte = byte.convert_to(IntType {
                    width: 8,
                    signed: false,
                    boolean: false,
                    bit_precise: false,
                });
                let byte = u8::try_from(byte.to_bigint()).unwrap_or(0);
                self.set(*to, byte, size, at)?;
                Ok(Some(Val::Ptr(*to)))
            }
            ("bzero", [Val::Ptr(to), Val::Int(size)]) => {
                self.set(*to, 0, size, at)?;
                Ok(None)
            }
            ("memcmp" | "bcmp", [Val::Ptr(left), Val::Ptr(right), Val::Int(size)]) => {
                let size = length(size)?;
                self.read_bytes(*left, size, at)?;
                self.read_bytes(*right, size, at)?;
                for index in 0..size {
                    let order = self
                        .byte(*left, index, at)?
                        .cmp(&self.byte(*right, index, at)?);
                    if order.is_ne() {
                        return self.ordering(value, order);
                    }
                }
                self.ordering(value, std::cmp::Ordering::Equal)
            }
            ("memchr" | "memrchr", [Val::Ptr(pointer), Val::Int(byte), Val::Int(size)]) => {
                let byte = byte.to_bigint() & BigInt::from(0xFF);
                let size = length(size)?;
                for step in 0..size {
                    let index = if name == "memchr" {
                        step
                    } else {
                        size - 1 - step
                    };
                    if BigInt::from(self.byte(*pointer, index, at)?) == byte {
                        return Ok(Some(Val::Ptr(advance(*pointer, index))));
                    }
                }
                null(self)
            }
            _ => wrong_arguments(name),
        }
    }

    fn set(&mut self, to: Pointer, byte: u8, size: &FastInt, at: &Site) -> Result<(), Stop> {
        let size = super::check_alloc_size(length(size)?, "memset")?;
        self.write_bytes(to, &vec![Byte::bits(byte); size], at)
    }

    fn bytes_written(&mut self, function: &str, operands: &[Val], at: &Site) -> Result<u64, Stop> {
        let mut size = |pointer: &Val, limit: u64| match pointer {
            Val::Ptr(pointer) => Ok(self.string(*pointer, limit, at)?.len() as u64),
            _ => wrong_arguments(function),
        };
        match (function, operands) {
            ("strcpy" | "stpcpy", [_, from]) => Ok(size(from, u64::MAX)? + 1),
            ("strcat", [to, from]) => Ok(size(to, u64::MAX)? + size(from, u64::MAX)? + 1),
            ("strncat", [to, from, Val::Int(limit)]) => {
                Ok(size(to, u64::MAX)? + size(from, length(limit)?)? + 1)
            }
            (_, [_, _, Val::Int(size)]) => length(size),
            _ => wrong_arguments(function),
        }
    }

    fn string_function(
        &mut self,
        value: &Value,
        name: &str,
        operands: &[Val],
        at: &Site,
    ) -> ValOutcome {
        let null = |this: &Self| {
            Ok(Some(Val::Ptr(Pointer {
                prov: None,
                offset: 0,
                width: pointer_width(this.module, &value.ty)?,
            })))
        };
        let limit = match operands.last() {
            Some(Val::Int(limit)) if name.contains("rn") || name.contains("pn") => length(limit)?,
            _ => u64::MAX,
        };
        match (name, operands) {
            ("strlen", [Val::Ptr(string)]) | ("strnlen", [Val::Ptr(string), _]) => {
                let length = self.string(*string, limit, at)?.len();
                self.integer(value, &BigInt::from(length))
            }
            ("strcmp", [Val::Ptr(left), Val::Ptr(right)])
            | ("strncmp", [Val::Ptr(left), Val::Ptr(right), _]) => {
                let mut index = 0;
                while index < limit {
                    let (l, r) = (self.byte(*left, index, at)?, self.byte(*right, index, at)?);
                    if l != r {
                        return self.ordering(value, l.cmp(&r));
                    }
                    if l == 0 {
                        break;
                    }
                    index += 1;
                }
                self.ordering(value, std::cmp::Ordering::Equal)
            }
            ("strchr" | "strrchr", [Val::Ptr(string), Val::Int(byte)]) => {
                let byte = u8::try_from(byte.to_bigint() & BigInt::from(0xFF)).unwrap_or(0);
                let mut index = 0;
                let mut last = None;
                loop {
                    let current = self.byte(*string, index, at)?;
                    if current == byte {
                        last = Some(index);
                        if name == "strchr" {
                            break;
                        }
                    }
                    if current == 0 {
                        break;
                    }
                    index += 1;
                }
                match last {
                    Some(index) => Ok(Some(Val::Ptr(advance(*string, index)))),
                    None => null(self),
                }
            }
            ("strcpy" | "stpcpy", [Val::Ptr(to), Val::Ptr(from)]) => {
                let length = self.string(*from, limit, at)?.len() as u64;
                self.check_overlap((*to, length + 1), (*from, length + 1), at)?;
                self.copy(*to, *from, length + 1, at)?;
                let end = if name == "stpcpy" { length } else { 0 };
                Ok(Some(Val::Ptr(advance(*to, end))))
            }
            ("strncpy" | "stpncpy", [Val::Ptr(to), Val::Ptr(from), _]) => {
                let length = self.string(*from, limit, at)?.len() as u64;
                self.check_overlap((*to, limit), (*from, limit.min(length + 1)), at)?;
                self.copy(*to, *from, length, at)?;
                let rest = super::check_alloc_size(limit - length, "strncpy")?;
                self.write_bytes(advance(*to, length), &vec![Byte::zero(); rest], at)?;
                let end = if name == "stpncpy" { length } else { 0 };
                Ok(Some(Val::Ptr(advance(*to, end))))
            }
            ("strcat", [Val::Ptr(to), Val::Ptr(from)])
            | ("strncat", [Val::Ptr(to), Val::Ptr(from), _]) => {
                let start = self.string(*to, u64::MAX, at)?.len() as u64;
                let length = self.string(*from, limit, at)?.len() as u64;
                let read = limit.min(length + 1);
                self.check_overlap((*to, start + length + 1), (*from, read), at)?;
                self.copy(advance(*to, start), *from, length, at)?;
                self.write_bytes(advance(*to, start + length), &[Byte::zero()], at)?;
                Ok(Some(Val::Ptr(*to)))
            }
            ("strdup", [Val::Ptr(from)]) | ("strndup", [Val::Ptr(from), _]) => {
                let length = self.string(*from, limit, at)?.len() as u64;
                let copy = self.heap(value, length + 1, 0, Byte::zero())?;
                if let Some(Val::Ptr(to)) = &copy {
                    self.copy(*to, *from, length, at)?;
                }
                Ok(copy)
            }
            ("strstr", [Val::Ptr(haystack), Val::Ptr(needle)]) => {
                let text = self.string(*haystack, limit, at)?;
                let needle = self.string(*needle, limit, at)?;
                let found = (0..=text.len()).find(|&start| text[start..].starts_with(&needle));
                match found {
                    Some(index) => Ok(Some(Val::Ptr(advance(*haystack, index as u64)))),
                    None => null(self),
                }
            }
            ("strspn" | "strcspn" | "strpbrk", [Val::Ptr(string), Val::Ptr(set)]) => {
                let set = self.string(*set, limit, at)?;
                let text = self.string(*string, limit, at)?;
                let member = name != "strspn";
                let stop = text.iter().position(|byte| set.contains(byte) == member);
                match (name, stop) {
                    ("strpbrk", None) => null(self),
                    ("strpbrk", Some(index)) => Ok(Some(Val::Ptr(advance(*string, index as u64)))),
                    (_, stop) => self.integer(value, &BigInt::from(stop.unwrap_or(text.len()))),
                }
            }
            _ => wrong_arguments(name),
        }
    }

    fn decimal_function(
        &mut self,
        name: &str,
        format: FloatType,
        operands: &[Val],
        at: &Site,
    ) -> ValOutcome {
        let result = match (name, operands) {
            ("inf", []) => decimal::infinity(false, format),
            ("fabs", [Val::Float(operand)]) => decimal::copy_sign(*operand, None),
            ("nan" | "nans", [Val::Ptr(payload)]) => {
                if !self.string(*payload, u64::MAX, at)?.is_empty() {
                    return unsupported(format!("payload of {name}"));
                }
                decimal::nan(false, name == "nans", format)
            }
            _ => return wrong_arguments(name),
        };
        Ok(Some(Val::Float(result)))
    }

    fn math(
        &mut self,
        value: &Value,
        name: &str,
        arguments: &[Value],
        operands: &[Val],
        at: &Site,
    ) -> ValOutcome {
        if let ("creal" | "cimag" | "conj", [Val::Bytes(bytes)], [argument]) =
            (name, operands, arguments)
        {
            let shape = self.components(&argument.ty)?;
            let index = usize::from(name != "creal");
            let part = self.component(&shape, bytes, index, at)?;
            if name != "conj" {
                return Ok(Some(part));
            }
            let Val::Float(imaginary) = self.force(part, &shape.element)? else {
                return wrong_arguments(name);
            };
            let mut bytes = bytes.clone();
            let negated = Val::Float(float::neg(imaginary)?);
            self.put_component(&shape, &mut bytes, 1, &negated, at)?;
            return Ok(Some(Val::Bytes(bytes)));
        }
        let mut floats = Vec::new();
        let mut exponent = None;
        for (operand, argument) in operands.iter().zip(arguments) {
            match self.force_argument(operand, Some(argument))? {
                Val::Float(float) => floats.push(float),
                Val::Int(int) => exponent = Some(int),
                _ => return wrong_arguments(name),
            }
        }
        let nearest_away = Round::NearestTiesToAway;
        match (name, &floats[..], &exponent) {
            ("signbit", [x], None) => {
                let negative = float::classify(slate_ir::FloatClassTest::SignBit, *x)?;
                self.integer(value, &BigInt::from(u8::from(negative)))
            }
            ("ldexp" | "scalbn" | "scalbln", [x], Some(exponent)) => {
                let limit = BigInt::from(1 << 20);
                let exponent = exponent.to_bigint().clamp(-limit.clone(), limit);
                let exponent = i32::try_from(exponent).unwrap_or(0);
                float::scale(*x, exponent, self.rounding_mode).map(|x| Some(Val::Float(x)))
            }
            ("lround" | "llround" | "lrint" | "llrint", [x], None) => {
                let round = if name.ends_with("round") {
                    nearest_away
                } else {
                    self.rounding_mode
                };
                let rounded = float::round_to_integral(*x, round)?;
                let ty = self.int_type(&value.ty)?;
                match float::float_to_int(rounded, ty, at.clone()) {
                    Ok(int) => Ok(Some(Val::Int(FastInt::from_int(&int)))),
                    Err(_) => unsupported(format!("{name} out of range")),
                }
            }
            ("fdim", [x, y], None) => {
                let nan = x.is_nan() || y.is_nan();
                let greater = float::compare(slate_ir::CompareOp::Gt, *x, *y)?;
                if greater || nan {
                    let round = self.rounding_mode;
                    let difference = float::arith(slate_ir::ArithOp::Sub, *x, *y, round)?;
                    return Ok(Some(Val::Float(difference)));
                }
                Ok(Some(Val::Float(FloatVal::zero(x.format))))
            }
            ("fmod", [x, y], None) => float::remainder(*x, *y, false).map(|x| Some(Val::Float(x))),
            ("remainder", [x, y], None) => {
                float::remainder(*x, *y, true).map(|x| Some(Val::Float(x)))
            }
            (_, floats, None) if !floats.is_empty() => {
                let name = match name {
                    "fmin" => "llvm.minnum",
                    "fmax" => "llvm.maxnum",
                    _ => &format!("llvm.{name}"),
                };
                let operands: Vec<Val> = floats.iter().copied().map(Val::Float).collect();
                let ty = Type::Numeric(slate_ir::NumericType::Float(floats[0].format));
                self.intrinsic_lane(name, &ty, &operands).map(Some)
            }
            _ => wrong_arguments(name),
        }
    }
}
