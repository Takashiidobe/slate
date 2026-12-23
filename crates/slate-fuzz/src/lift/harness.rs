use super::Lift;
use super::c::{BinaryOp, CType, Declaration, Expr, Item, Quals, Signature, Stmt, UnaryOp};
use super::types::{float_ctype, float_value_bytes, int_ctype, ir_scalar, unsigned_same};
use crate::interp::ScalarType;
use slate_ir::{FloatType, Function, Module, Type};

#[derive(Clone, Copy, PartialEq, Eq)]
pub enum Helper {
    Wide,
    Float,
}

impl Helper {
    pub fn item(self) -> Item {
        Item::Verbatim(match self {
            Helper::Wide => PRINT_128,
            Helper::Float => PRINT_FLOAT,
        })
    }
}

const PRINT_128: &str = "static void fuzz_print_128(int is_signed, unsigned __int128 v) {
    char digits[48];
    int i = 47;
    digits[i] = 0;
    if (is_signed && (__int128)v < 0) {
        putchar('-');
        v = -v;
    }
    do {
        digits[--i] = (char)('0' + (int)(v % 10));
        v /= 10;
    } while (v);
    printf(\"%s\\n\", digits + i);
}";

const PRINT_FLOAT: &str =
    "static void fuzz_print_float(const char *tag, const void *ptr, int n, int is_nan) {
    (void)tag;
    if (is_nan) {
        printf(\"nan\\n\");
        return;
    }
    const unsigned char *b = (const unsigned char *)ptr;
    printf(\"0x\");
    for (int i = n - 1; i >= 0; --i) printf(\"%02x\", b[i]);
    putchar('\\n');
}";

fn printf(format: String, arguments: Vec<Expr>) -> Stmt {
    let mut list = vec![Expr::String(format)];
    list.extend(arguments);
    Stmt::call("printf", list)
}

fn putchar(c: &str) -> Stmt {
    Stmt::call("putchar", vec![Expr::literal(c)])
}

fn local(ty: CType, name: &str, init: Expr) -> Stmt {
    Stmt::Declare(Declaration::local(ty, name, Some(init)))
}

pub fn print_result(
    module: &Module,
    function: &Function,
    call: Expr,
) -> Lift<(Vec<Stmt>, Option<Helper>)> {
    let name = &function.name;
    let returns = match &function.return_type {
        None | Some(Type::Void) => {
            let report = printf(format!("@{name}: return void\n"), Vec::new());
            return Ok((vec![Stmt::Expr(call), report], None));
        }
        Some(t) => ir_scalar(module, t)?,
    };
    let returns = match returns {
        ScalarType::Int(int_ty) => int_ty,
        ScalarType::Float(format) => {
            let helper = match format {
                FloatType::BF16 => "bf16",
                FloatType::F16 => "f16",
                FloatType::F32 => "f32",
                FloatType::F64 => "f64",
                FloatType::F80 => "f80",
                FloatType::F128 => "f128",
                FloatType::D32 | FloatType::D64 | FloatType::D128 => {
                    return Err(format!("decimal float {format}"));
                }
            };
            let result = Expr::name("_fr");
            let bytes = float_value_bytes(format).to_string();
            let statements = vec![
                local(float_ctype(format)?, "_fr", call),
                printf(format!("@{name}: return {helper} "), Vec::new()),
                Stmt::call(
                    "fuzz_print_float",
                    vec![
                        Expr::String(helper.to_owned()),
                        result.clone().unary(UnaryOp::AddressOf),
                        Expr::literal(bytes),
                        result.clone().binary(BinaryOp::Ne, result),
                    ],
                ),
            ];
            return Ok((statements, Some(Helper::Float)));
        }
    };
    let label = if returns.boolean {
        "bool".to_owned()
    } else {
        format!(
            "{}{}",
            if returns.signed { 'i' } else { 'u' },
            returns.width
        )
    };
    let simple = |conversion: &str, ty: &str| {
        let format = format!("@{name}: return {label} {conversion}\n");
        Ok((
            vec![printf(format, vec![call.clone().cast(CType::named(ty))])],
            None,
        ))
    };
    match (returns.boolean, returns.width, returns.signed) {
        (true, _, _) => simple("%d", "int"),
        (_, 0..=64, true) => simple("%lld", "long long"),
        (_, 0..=64, false) => simple("%llu", "unsigned long long"),
        (_, 65..=128, signed) => Ok((
            vec![
                printf(format!("@{name}: return {label} "), Vec::new()),
                Stmt::call(
                    "fuzz_print_128",
                    vec![
                        Expr::literal(if signed { "1" } else { "0" }),
                        call.cast(CType::named("unsigned __int128")),
                    ],
                ),
            ],
            Some(Helper::Wide),
        )),
        (_, width, signed) if returns.bit_precise => {
            let unsigned = int_ctype(unsigned_same(returns))?;
            let result = Expr::name("_wide_result");
            let magnitude = Expr::name("_wide_magnitude");
            let digits = Expr::name("_wide_digits");
            let index = Expr::name("_wide_index");
            let step = |e: Expr, op: BinaryOp, by: &str| {
                Stmt::assign(e.clone(), e.binary(op, Expr::literal(by)))
            };
            let mut statements = vec![
                local(int_ctype(returns)?, "_wide_result", call),
                local(
                    unsigned.clone(),
                    "_wide_magnitude",
                    result.clone().cast(unsigned),
                ),
                printf(format!("@{name}: return {label} "), Vec::new()),
            ];
            if signed {
                statements.push(Stmt::If(
                    result.binary(BinaryOp::Lt, Expr::literal("0")),
                    vec![
                        putchar("'-'"),
                        Stmt::assign(magnitude.clone(), magnitude.clone().unary(UnaryOp::Neg)),
                    ],
                    None,
                ));
            }
            let digit = Expr::literal("'0'")
                .binary(
                    BinaryOp::Add,
                    magnitude
                        .clone()
                        .binary(BinaryOp::Rem, Expr::literal("10"))
                        .cast(CType::named("int")),
                )
                .cast(CType::named("char"));
            statements.extend([
                Stmt::Declare(Declaration::local(
                    CType::Array(Box::new(CType::named("char")), Some(u64::from(width) + 1)),
                    "_wide_digits",
                    None,
                )),
                local(CType::named("unsigned"), "_wide_index", Expr::literal("0")),
                Stmt::DoWhile(
                    vec![
                        Stmt::assign(digits.clone().index(index.clone()), digit),
                        step(index.clone(), BinaryOp::Add, "1"),
                        step(magnitude.clone(), BinaryOp::Div, "10"),
                    ],
                    magnitude,
                ),
                Stmt::While(
                    index.clone(),
                    vec![
                        step(index.clone(), BinaryOp::Sub, "1"),
                        Stmt::call("putchar", vec![digits.index(index)]),
                    ],
                ),
                putchar("'\\n'"),
            ]);
            Ok((statements, None))
        }
        (_, width, _) => Err(format!("{width}-bit result")),
    }
}

pub fn selected(name: &str, body: Vec<Stmt>) -> Stmt {
    let only = Expr::name("only");
    let other = Expr::call("strcmp", vec![only.clone(), Expr::String(name.to_owned())]);
    let condition = only
        .unary(UnaryOp::Not)
        .binary(BinaryOp::Or, other.unary(UnaryOp::Not));
    Stmt::If(condition, body, None)
}

pub fn main(calls: Vec<Stmt>) -> Item {
    let char_type = CType::named("char");
    let argc = Expr::name("argc");
    let argv = Expr::name("argv");
    let only = argc
        .binary(BinaryOp::Gt, Expr::literal("1"))
        .conditional(argv.index(Expr::literal("1")), Expr::literal("0"));
    let mut body = vec![
        local(
            char_type.clone().qualified(Quals::CONST).pointer(),
            "only",
            only,
        ),
        Stmt::Expr(Expr::name("only").cast(CType::Void)),
    ];
    body.extend(calls);
    body.push(Stmt::Return(Some(Expr::literal("0"))));
    Item::Function(
        Signature {
            is_static: false,
            returns: CType::named("int"),
            name: "main".to_owned(),
            parameters: vec![
                (CType::named("int"), "argc".to_owned()),
                (char_type.pointer().pointer(), "argv".to_owned()),
            ],
        },
        Some(body),
    )
}

pub fn reset(statements: Vec<Stmt>) -> Item {
    Item::Function(
        Signature {
            is_static: true,
            returns: CType::Void,
            name: "slate_lift_reset".to_owned(),
            parameters: Vec::new(),
        },
        Some(statements),
    )
}
