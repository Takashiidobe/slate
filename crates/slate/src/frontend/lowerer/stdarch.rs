use super::*;
use slate_parser::compiler_args::CompilerFlavor;
use slate_parser::pp::MacroDeclarations;

#[derive(Debug)]
pub(super) struct StdarchFn {
    pub name: &'static str,
    pub params: &'static [StdarchType],
    pub ret: StdarchType,
    pub immediates: &'static [usize],
    pub feature: Option<rust::Feature>,
}

#[derive(Debug, Clone, Copy)]
pub(super) enum StdarchType {
    Void,
    Scalar(Prim),
    Pointer {
        mutable: bool,
        pointee: Prim,
    },
    Vector {
        name: &'static str,
        element: Prim,
        lanes: u32,
        count: u32,
    },
}

const ARCH: &str = "core::arch::aarch64";

fn prim_shape(prim: Prim) -> Option<(u32, bool)> {
    Some(match prim {
        Prim::I8 | Prim::U8 => (8, false),
        Prim::I16 | Prim::U16 => (16, false),
        Prim::I32 | Prim::U32 => (32, false),
        Prim::I64 | Prim::U64 => (64, false),
        Prim::U128 | Prim::I128 => (128, false),
        Prim::F16 => (16, true),
        Prim::F32 => (32, true),
        Prim::F64 => (64, true),
        _ => return None,
    })
}

fn numeric_shape(numeric: &ir::NumericType) -> (u32, bool) {
    match numeric {
        ir::NumericType::Integer { width, .. } => (*width, false),
        ir::NumericType::Float(ir::FloatType::F16) => (16, true),
        ir::NumericType::Float(ir::FloatType::F32) => (32, true),
        ir::NumericType::Float(ir::FloatType::F64) => (64, true),
        ir::NumericType::Float(_) => (0, true),
    }
}

fn compatible(c: &ir::Type, rust: StdarchType) -> bool {
    match (c, rust) {
        (ir::Type::Void, StdarchType::Void) => true,
        (ir::Type::Numeric(numeric), StdarchType::Scalar(prim)) => {
            prim_shape(prim) == Some(numeric_shape(numeric))
        }
        (ir::Type::Pointer { .. }, StdarchType::Pointer { .. }) => true,
        (
            ir::Type::Vector {
                element,
                lanes,
                scalable: None,
            },
            StdarchType::Vector {
                element: prim,
                lanes: expected,
                count: 1,
                ..
            },
        ) => *lanes == expected && prim_shape(prim) == Some(numeric_shape(element)),
        (ir::Type::Defined(_), StdarchType::Vector { count, .. }) => count > 1,
        _ => false,
    }
}

pub(super) fn header_intrinsic(
    module: &ir::Module,
    function: &Span<ir::Function>,
) -> Option<&'static StdarchFn> {
    if function.provenance.system_header.is_none() || module.target.family != TargetFamily::AArch64
    {
        return None;
    }
    let table = stdarch_table::AARCH64_STDARCH;
    let intrinsic = &table[table
        .binary_search_by(|entry| entry.name.cmp(function.name.as_str()))
        .ok()?];
    let ir::Parameters::Prototype {
        fixed,
        variadic: false,
    } = &function.parameters
    else {
        return None;
    };
    let parameters: Vec<&ir::Type> = fixed.iter().map(|param| &param.ty).collect();
    let return_type = function.return_type.as_ref();
    if parameters.len() != intrinsic.params.len() + intrinsic.immediates.len()
        || !compatible(return_type.unwrap_or(&ir::Type::Void), intrinsic.ret)
    {
        return None;
    }
    let mut params = intrinsic.params.iter();
    parameters
        .iter()
        .enumerate()
        .all(|(index, parameter)| {
            if intrinsic.immediates.contains(&index) {
                matches!(
                    parameter,
                    ir::Type::Numeric(ir::NumericType::Integer { .. })
                )
            } else {
                params
                    .next()
                    .is_some_and(|&expected| compatible(parameter, expected))
            }
        })
        .then_some(intrinsic)
}

fn c_scalar(prim: Prim) -> &'static str {
    match prim {
        Prim::I8 => "int8_t",
        Prim::U8 => "uint8_t",
        Prim::I16 => "int16_t",
        Prim::U16 => "uint16_t",
        Prim::I32 => "int32_t",
        Prim::U32 => "uint32_t",
        Prim::I64 => "int64_t",
        Prim::U64 => "uint64_t",
        Prim::I128 => "__int128_t",
        Prim::U128 => "__uint128_t",
        Prim::F16 => "float16_t",
        Prim::F32 => "float",
        Prim::F64 => "double",
        _ => "void",
    }
}

fn c_type(ty: StdarchType) -> &'static str {
    match ty {
        StdarchType::Void => "void",
        StdarchType::Scalar(prim) => c_scalar(prim),
        StdarchType::Pointer { mutable: true, .. } => "void *",
        StdarchType::Pointer { mutable: false, .. } => "const void *",
        StdarchType::Vector { name, .. } => name,
    }
}

fn c_prototype(intrinsic: &StdarchFn) -> String {
    let mut params = intrinsic.params.iter();
    let arity = intrinsic.params.len() + intrinsic.immediates.len();
    let parameters: Vec<&str> = (0..arity)
        .map(|index| match intrinsic.immediates.contains(&index) {
            true => "int",
            false => params.next().map_or("int", |&param| c_type(param)),
        })
        .collect();
    format!(
        "{} {}({});",
        c_type(intrinsic.ret),
        intrinsic.name,
        parameters.join(", ")
    )
}

pub(crate) fn macro_declarations(
    target: &TargetInfo,
    flavor: CompilerFlavor,
) -> Option<MacroDeclarations> {
    static DECLARATIONS: std::sync::LazyLock<MacroDeclarations> = std::sync::LazyLock::new(|| {
        std::sync::Arc::new(
            stdarch_table::AARCH64_STDARCH
                .iter()
                .map(|intrinsic| (intrinsic.name.to_owned(), c_prototype(intrinsic)))
                .collect(),
        )
    });
    (target.family == TargetFamily::AArch64 && flavor != CompilerFlavor::Msvc)
        .then(|| DECLARATIONS.clone())
}

fn rust_type(ty: StdarchType) -> rust::Type {
    match ty {
        StdarchType::Void => rust::Type::Unit,
        StdarchType::Scalar(prim) => rust::Type::Prim(prim),
        StdarchType::Pointer { mutable, pointee } => rust::Type::Ptr {
            mutable,
            inner: Box::new(rust::Type::Prim(pointee)),
        },
        StdarchType::Vector { name, .. } => rust::Type::Custom(format!("{ARCH}::{name}")),
    }
}

impl FunctionLowerer<'_, '_> {
    pub(super) fn lower_stdarch_call(
        &mut self,
        label: &str,
        intrinsic: &StdarchFn,
        arguments: &[ir::Value],
        result: &ir::Type,
    ) -> Result<Expr> {
        let mut generics = Vec::new();
        let mut args = Vec::new();
        let mut params = intrinsic.params.iter();
        for (index, argument) in arguments.iter().enumerate() {
            let lowered = self.lower_value(argument)?;
            if intrinsic.immediates.contains(&index) {
                if !intrinsics::constant_argument(argument) {
                    return Err(
                        stdarch_unsupported(label, intrinsic, "non-constant immediate").into(),
                    );
                }
                let value = crate::backend::codegen::expr_to_string(&lowered);
                generics.push(rust::Type::Custom(format!("{{ ({value}) as i32 }}")));
                continue;
            }
            let expected = *params
                .next()
                .ok_or_else(|| stdarch_unsupported(label, intrinsic, "argument count"))?;
            let to = rust_type(expected);
            let from = self.lower_type(&argument.ty)?;
            args.push(match expected {
                _ if from == to => lowered,
                StdarchType::Pointer { .. } => Expr::cast(lowered, to),
                _ => Expr::Transmute {
                    from,
                    to,
                    expr: Box::new(lowered),
                },
            });
        }
        if let Some(feature) = intrinsic.feature {
            self.dependencies.feature_gates.insert(feature);
        }
        let path = rust::Path::new(
            ARCH.split("::")
                .chain([intrinsic.name])
                .map(rust::Ident::from),
        );
        let func = if generics.is_empty() {
            Expr::Path(path)
        } else {
            Expr::GenericPath {
                path,
                type_args: generics,
            }
        };
        let call = unsafe_op(Expr::Call {
            func: Box::new(func),
            args,
            binding: CallBinding::Generated,
            unsafe_: rust::Unsafe(false),
        });
        let returned = rust_type(intrinsic.ret);
        let wanted = self.lower_type(result)?;
        Ok(match intrinsic.ret {
            StdarchType::Void => call,
            _ if returned == wanted => call,
            _ => Expr::Transmute {
                from: returned,
                to: wanted,
                expr: Box::new(call),
            },
        })
    }
}

fn stdarch_unsupported(label: &str, intrinsic: &StdarchFn, detail: &str) -> Construct {
    Construct::Function {
        name: label.to_owned(),
        detail: format!("stdarch intrinsic {}: {detail}", intrinsic.name),
    }
}
