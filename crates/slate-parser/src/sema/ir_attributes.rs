use crate::const_expr::{CharLiteral, Encoding, FloatLiteral, IntegerLiteral, Radix};
use crate::ir::{LiteralKind, LiteralSpelling};

pub fn integer(literal: &IntegerLiteral) -> Option<LiteralSpelling> {
    let plain = literal.radix == Radix::Decimal && literal.value.to_string() == literal.spelling;
    (!plain).then(|| LiteralSpelling {
        kind: LiteralKind::Integer {
            radix: literal.radix,
            suffix: literal.suffix,
        },
        text: literal.spelling.clone(),
    })
}

pub fn character(literal: &CharLiteral) -> LiteralSpelling {
    let prefix = match literal.encoding {
        Encoding::Plain => "",
        Encoding::Utf8 => "u8",
        Encoding::Utf16 => "u",
        Encoding::Utf32 => "U",
        Encoding::Wide => "L",
    };
    LiteralSpelling {
        kind: LiteralKind::Character(literal.encoding),
        text: format!("{prefix}'{}'", literal.spelling),
    }
}

pub fn float(literal: &FloatLiteral) -> LiteralSpelling {
    LiteralSpelling {
        kind: LiteralKind::Float {
            radix: literal.radix,
            suffix: literal.suffix,
        },
        text: literal.spelling.clone(),
    }
}

pub fn machine_codegen(
    codegen: &crate::compiler_options::CodegenOptions,
    target: &crate::target_info::TargetInfo,
) -> crate::ir::MachineCodegen {
    crate::ir::MachineCodegen {
        reg_struct_return: target.profile.convention == crate::ir::AbiConvention::X86Cdecl
            && target.abi.struct_return == Some(crate::target_info::StructReturn::Registers),
        regparm: target.abi.default_regparm,
        code_model: codegen.code_model,
        pic: codegen.pic,
        red_zone: codegen.red_zone,
        omit_frame_pointer: codegen.omit_frame_pointer,
        cf_protection: codegen.cf_protection,
        indirect_branch_cs_prefix: codegen.indirect_branch_cs_prefix,
        retpoline: codegen.retpoline,
        function_return_thunk_extern: codegen.function_return_thunk_extern,
        stack_protector: codegen.stack_protector,
        stack_protector_guard: codegen.stack_protector_guard,
        sanitize: codegen.sanitizers.instrumentation(),
    }
}

pub fn alloca_layout(dialect: &crate::dialect::Dialect) -> crate::ir::AllocaLayout {
    use crate::compiler_args::CompilerFlavor;
    use crate::target_info::TargetFamily;
    let target = dialect.target();
    let gcc = dialect.flavor() == CompilerFlavor::Gcc;
    let alignment = match target.family {
        TargetFamily::Arm32 => 8,
        TargetFamily::X86 | TargetFamily::X86_64 if gcc => target.isa.vector_register_bytes(),
        _ => 16,
    };
    let padding = match target.family {
        TargetFamily::X86_64 if gcc => 8,
        TargetFamily::X86 if gcc => 12,
        _ => 0,
    };
    crate::ir::AllocaLayout { padding, alignment }
}

pub fn atomic_layout(dialect: &crate::dialect::Dialect) -> crate::ir::options::AtomicLayout {
    use crate::compiler_args::CompilerFlavor;
    use crate::ir::options::AtomicLayout;
    match dialect.flavor() {
        CompilerFlavor::Clang => AtomicLayout::Promote,
        CompilerFlavor::Gcc => AtomicLayout::Unchanged,
        CompilerFlavor::Msvc => AtomicLayout::LockPrefix,
    }
}
