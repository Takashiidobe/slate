use super::Parser;
use super::cursor::Result;
use crate::{
    AbiChunk, AbiPass, AbiSignature, Access, CallConv, FixedPointType, FloatType, NumericType,
    PointerSpace, Type, TypeId, VariableExtent,
};

pub(super) fn float_type(word: &str) -> Option<FloatType> {
    Some(match word {
        "bf16" => FloatType::BF16,
        "f16" => FloatType::F16,
        "f32" => FloatType::F32,
        "f64" => FloatType::F64,
        "f80" => FloatType::F80,
        "f128" => FloatType::F128,
        "d32" => FloatType::D32,
        "d64" => FloatType::D64,
        "d128" => FloatType::D128,
        _ => return None,
    })
}

pub(super) fn numeric_type(word: &str) -> Option<NumericType> {
    if let Some(format) = float_type(word) {
        return Some(NumericType::Float(format));
    }
    let signed = match word.as_bytes().first()? {
        b'i' => true,
        b'u' => false,
        _ => return None,
    };
    let digits = &word[1..];
    let (digits, bit_precise) = match digits.strip_suffix('b') {
        Some(digits) => (digits, true),
        None => (digits, false),
    };
    let width = digits.parse().ok()?;
    Some(NumericType::Integer {
        width,
        signed,
        bit_precise,
    })
}

impl Parser<'_> {
    pub(super) fn numeric(&mut self) -> Result<NumericType> {
        let word = self.cur.word()?;
        numeric_type(word).ok_or_else(|| self.cur.error(format!("`{word}` is not a numeric type")))
    }

    pub(super) fn float(&mut self) -> Result<FloatType> {
        let word = self.cur.word()?;
        float_type(word).ok_or_else(|| self.cur.error(format!("`{word}` is not a float type")))
    }

    pub(super) fn access_prefix(&mut self) -> Access {
        let volatile = self.cur.eat_word("volatile");
        let atomic = self.cur.eat_word("atomic");
        Access {
            volatile,
            atomic,
            align: None,
        }
    }

    pub(super) fn ty(&mut self) -> Result<Type> {
        crate::deep(|| self.ty_inner())
    }

    fn ty_inner(&mut self) -> Result<Type> {
        if self.cur.eat("@type") {
            return Ok(Type::Defined(TypeId(self.cur.number()?)));
        }
        let word = self.cur.word()?;
        Ok(match word {
            "void" => Type::Void,
            "bool" => Type::Bool,
            "va_list" => Type::VaList,
            "complex" => {
                self.cur.expect("<")?;
                let numeric = self.numeric()?;
                self.cur.expect(">")?;
                Type::Complex(numeric)
            }
            "imaginary" => {
                self.cur.expect("<")?;
                let format = self.float()?;
                self.cur.expect(">")?;
                Type::Imaginary(format)
            }
            "vector" => {
                self.cur.expect("<")?;
                let element = self.numeric()?;
                self.cur.expect(",")?;
                let lanes = self.cur.number()?;
                let scalable = if self.cur.eat(",") {
                    Some(self.cur.word()?.to_owned())
                } else {
                    None
                };
                self.cur.expect(">")?;
                Type::Vector {
                    element,
                    lanes,
                    scalable,
                }
            }
            "sizeless" => {
                self.cur.expect("<")?;
                let name = self.cur.word()?.to_owned();
                self.cur.expect(">")?;
                Type::Sizeless(name)
            }
            "fixed" | "sat_fixed" => {
                self.cur.expect("<")?;
                let NumericType::Integer { width, signed, .. } = self.numeric()? else {
                    return Err(self.cur.error("fixed-point storage must be an integer"));
                };
                self.cur.expect(",")?;
                let scale = self.cur.number()?;
                self.cur.expect(">")?;
                Type::FixedPoint(FixedPointType {
                    width,
                    scale,
                    signed,
                    saturating: word == "sat_fixed",
                })
            }
            "ptr" => {
                self.cur.expect("<")?;
                let is_const = self.cur.eat_word("const");
                let access = self.access_prefix();
                let pointee = Box::new(self.ty()?);
                let space = if self.cur.eat(",") {
                    match self.cur.word()? {
                        "ptr32_sptr" => PointerSpace::Ptr32Sptr,
                        "ptr32_uptr" => PointerSpace::Ptr32Uptr,
                        "ptr64" => PointerSpace::Ptr64,
                        other => {
                            return Err(self.cur.error(format!("unknown pointer space `{other}`")));
                        }
                    }
                } else {
                    PointerSpace::Default
                };
                self.cur.expect(">")?;
                Type::Pointer {
                    pointee,
                    is_const,
                    access,
                    space,
                }
            }
            "block" => {
                self.cur.expect("<")?;
                let function = Box::new(self.ty()?);
                self.cur.expect(">")?;
                Type::BlockPointer { function }
            }
            "array" => {
                self.cur.expect("<")?;
                let element = Box::new(self.ty()?);
                self.cur.expect(",")?;
                let length = if self.cur.eat_word("incomplete") {
                    None
                } else {
                    Some(self.cur.number()?)
                };
                self.cur.expect(">")?;
                Type::Array { element, length }
            }
            "vla" => {
                self.cur.expect("<")?;
                let element = Box::new(self.ty()?);
                self.cur.expect(",")?;
                let extent = if self.cur.eat("*") {
                    VariableExtent::Unspecified
                } else {
                    VariableExtent::Captured(self.cur.binding()?)
                };
                self.cur.expect(">")?;
                Type::VariableArray { element, extent }
            }
            "fn" => {
                let convention = if self.cur.peek("(") {
                    CallConv::C
                } else {
                    self.call_conv()?
                };
                self.cur.expect("(")?;
                let (parameters, variadic, prototyped) = if self.cur.eat_word("unprototyped") {
                    (Vec::new(), false, false)
                } else {
                    let mut parameters = Vec::new();
                    let mut variadic = false;
                    while !self.cur.peek(")") {
                        if !parameters.is_empty() || variadic {
                            self.cur.expect(",")?;
                        }
                        if self.cur.eat("...") {
                            variadic = true;
                        } else {
                            parameters.push(self.ty()?);
                        }
                    }
                    (parameters, variadic, true)
                };
                self.cur.expect(")")?;
                self.cur.expect("->")?;
                let return_type = self.return_type()?.map(Box::new);
                Type::Function {
                    return_type,
                    parameters,
                    variadic,
                    prototyped,
                    convention,
                }
            }
            other => Type::Numeric(
                numeric_type(other)
                    .ok_or_else(|| self.cur.error(format!("unknown type `{other}`")))?,
            ),
        })
    }

    pub(super) fn return_type(&mut self) -> Result<Option<Type>> {
        Ok(match self.ty()? {
            Type::Void => None,
            ty => Some(ty),
        })
    }

    pub(super) fn call_conv(&mut self) -> Result<CallConv> {
        let word = self.cur.word()?;
        Ok(match word {
            "stdcall" if self.cur.peek("regparm(") => {
                self.cur.expect_word("regparm")?;
                CallConv::X86Regparm {
                    count: self.regparm_count()?,
                    stdcall: true,
                }
            }
            "regparm" => CallConv::X86Regparm {
                count: self.regparm_count()?,
                stdcall: false,
            },
            "sseregparm" if self.cur.peek("(") => CallConv::C.with_sse_regparm(),
            "sseregparm" => self.call_conv()?.with_sse_regparm(),
            "cdecl" => CallConv::C,
            "stdcall" => CallConv::X86Stdcall,
            "fastcall" => CallConv::X86Fastcall,
            "vectorcall" => CallConv::X86Vectorcall,
            "regcall" => CallConv::X86Regcall,
            "thiscall" => CallConv::X86Thiscall,
            "ms_abi" => CallConv::Win64,
            "sysv_abi" => CallConv::SysV64,
            "aarch64_vector_pcs" => CallConv::Aarch64VectorPcs,
            "aarch64_sve_pcs" => CallConv::Aarch64SvePcs,
            "preserve_most" => CallConv::PreserveMost,
            "preserve_all" => CallConv::PreserveAll,
            "preserve_none" => CallConv::PreserveNone,
            "aapcs" => CallConv::Aapcs,
            "aapcs_vfp" => CallConv::AapcsVfp,
            other => {
                return Err(self
                    .cur
                    .error(format!("unknown calling convention `{other}`")));
            }
        })
    }

    fn regparm_count(&mut self) -> Result<u8> {
        self.cur.expect("(")?;
        let count = self.cur.number()?;
        self.cur.expect(")")?;
        Ok(count)
    }

    pub(super) fn abi_signature(&mut self) -> Result<AbiSignature> {
        let convention = match self.cur.word()? {
            "sysv64" => crate::AbiConvention::SysV64,
            "win64" => crate::AbiConvention::Win64,
            "x86_cdecl" => crate::AbiConvention::X86Cdecl,
            "x86_win32" => crate::AbiConvention::X86Win32,
            "aapcs64" => crate::AbiConvention::Aapcs64,
            "win_arm64" => crate::AbiConvention::WinArm64,
            "aapcs32" => crate::AbiConvention::Aapcs32,
            "aapcs32_hard_float" => crate::AbiConvention::Aapcs32HardFloat,
            other => return Err(self.cur.error(format!("unknown ABI convention `{other}`"))),
        };
        let facts = [
            "(",
            "regparm=",
            "sseregparm",
            "result_register",
            "skipped_registers=",
            "stack_padding=",
            "register_order=",
        ];
        let calling = if facts.iter().any(|fact| self.cur.peek(fact)) {
            CallConv::C
        } else {
            self.call_conv()?
        };
        let mut regparm = match calling {
            CallConv::X86Regparm { count, .. } => count,
            _ => 0,
        };
        if self.cur.eat("regparm=") {
            regparm = self.cur.number()?;
        }
        let sse_regparm = self.cur.eat_word("sseregparm");
        let result_register = self.cur.eat_word("result_register");
        let mut skipped = |key: &str| -> Result<Vec<_>> {
            let mut skipped = Vec::new();
            while self.cur.eat(key) {
                let count = self.cur.number()?;
                self.cur.expect("before=")?;
                skipped.push(crate::SkippedRegisters {
                    argument: self.cur.number()?,
                    count,
                });
            }
            Ok(skipped)
        };
        let skipped_registers = skipped("skipped_registers=")?;
        let stack_padding = skipped("stack_padding=")?;
        let mut register_order = Vec::new();
        if self.cur.eat("register_order=[") {
            while !self.cur.eat("]") {
                if !register_order.is_empty() {
                    self.cur.expect(",")?;
                }
                register_order.push(if self.cur.eat_word("unused") {
                    None
                } else {
                    Some(self.cur.number()?)
                });
            }
        }
        self.cur.expect("(")?;
        let mut arguments = Vec::new();
        while !self.cur.peek(")") {
            if !arguments.is_empty() {
                self.cur.expect(",")?;
            }
            arguments.push(self.abi_pass()?);
        }
        self.cur.expect(")")?;
        self.cur.expect("->")?;
        let result = self.abi_pass()?;
        Ok(AbiSignature {
            convention,
            calling,
            regparm,
            sse_regparm,
            result_register,
            skipped_registers,
            stack_padding,
            register_order,
            arguments,
            result,
        })
    }

    fn abi_pass(&mut self) -> Result<AbiPass> {
        let word = self.cur.word()?;
        Ok(match word {
            "void" => AbiPass::Void,
            "scalar" => AbiPass::Scalar,
            "direct" => AbiPass::Direct,
            "native_c" => AbiPass::NativeC,
            "scalable" => AbiPass::Scalable,
            "coerce" => {
                self.cur.expect("<")?;
                let mut chunks = Vec::new();
                while !self.cur.peek(">") {
                    if !chunks.is_empty() {
                        self.cur.expect(",")?;
                    }
                    chunks.push(self.abi_chunk()?);
                }
                self.cur.expect(">")?;
                AbiPass::Coerce(chunks)
            }
            "arm_vfp_stack" => {
                self.cur.expect("<unused=")?;
                let unused = self.cur.number()?;
                self.cur.expect(">")?;
                if unused > 16 {
                    return Err(self.cur.error("ARM VFP has only 16 argument registers"));
                }
                AbiPass::ArmVfpStack { unused }
            }
            "byval" | "byref" | "sret" => {
                self.cur.expect("<align=")?;
                let align = self.cur.number()?;
                self.cur.expect(">")?;
                match word {
                    "byval" => AbiPass::ByValue { align },
                    "byref" => AbiPass::ByReference { align },
                    _ => AbiPass::SRet { align },
                }
            }
            other => return Err(self.cur.error(format!("unknown ABI pass `{other}`"))),
        })
    }

    fn abi_chunk(&mut self) -> Result<AbiChunk> {
        let word = self.cur.word()?;
        Ok(match word {
            "pair" | "quad" => {
                self.cur.expect("<")?;
                let format = self.float()?;
                self.cur.expect(">")?;
                if word == "pair" {
                    AbiChunk::FloatPair(format)
                } else {
                    AbiChunk::FloatQuad(format)
                }
            }
            "vector" => {
                self.cur.expect("<")?;
                let element = self.numeric()?;
                self.cur.expect(",")?;
                let lanes = self.cur.number()?;
                self.cur.expect(">")?;
                AbiChunk::Vector { element, lanes }
            }
            other => match numeric_type(other) {
                Some(NumericType::Float(format)) => AbiChunk::Float(format),
                Some(NumericType::Integer {
                    width,
                    signed: true,
                    bit_precise: false,
                }) => AbiChunk::Integer(width),
                _ => return Err(self.cur.error(format!("unknown ABI chunk `{other}`"))),
            },
        })
    }
}
