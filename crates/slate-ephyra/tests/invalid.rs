use slate_ephyra::validate;
use slate_ir::{Module, Statement, Type, ValueKind};
use std::process::Command;

fn module() -> Module {
    slate_ir::parse::parse_module(include_str!("fixtures/refine/ub_to_wrap.tgt.ir")).unwrap()
}

fn result(m: &mut Module) -> &mut slate_ir::Value {
    let body = m.functions[0].value.body.as_mut().unwrap();
    let Statement::Return(Some(v)) = &mut body[0].value else {
        panic!()
    };
    v
}

#[test]
fn conditional_and_comparison() {
    let mut m = module();
    let v = result(&mut m);
    let ValueKind::Arith { left, right, .. } = &v.node.value else {
        panic!()
    };
    v.node.value = ValueKind::Compare {
        op: slate_ir::CompareOp::Eq,
        left: left.clone(),
        right: right.clone(),
        exceptions: None,
        reason: None,
    };
    assert!(
        validate(&m)
            .unwrap_err()
            .rule
            .contains("invalid comparison")
    );
    let mut m = module();
    let v = result(&mut m);
    let ValueKind::Arith { left, right, .. } = &v.node.value else {
        panic!()
    };
    let mut condition = right.clone();
    condition.node.id = slate_ir::ast::NodeId::next();
    v.node.value = ValueKind::Conditional {
        condition,
        then_value: left.clone(),
        else_value: right.clone(),
    };
    assert!(
        validate(&m)
            .unwrap_err()
            .rule
            .contains("invalid conditional")
    );
}

#[test]
fn malformed_layout() {
    let mut m = module();
    m.target.pointer.size_bytes = 4;
    assert_eq!(
        validate(&m).unwrap_err().rule,
        "invalid pointer or alloca layout"
    );
}

#[test]
fn validate_cli() {
    for (fixture, valid) in [
        ("ub_to_wrap.tgt.ir", true),
        ("invalid.tgt.ir", false),
        ("invalid.c", true),
    ] {
        let output = Command::new(env!("CARGO_BIN_EXE_slate-ephyra"))
            .args(["validate", &format!("tests/fixtures/refine/{fixture}")])
            .output()
            .unwrap();
        assert_eq!(output.status.success(), valid, "{output:?}");
        let stdout = String::from_utf8(output.stdout).unwrap();
        if valid {
            assert_eq!(stdout, "valid\n")
        } else {
            assert!(stdout.contains("invalid add operands"), "{stdout}")
        }
    }
}

#[test]
fn scope_and_identity() {
    let mut m = module();
    let body = m.functions[0].value.body.as_mut().unwrap();
    let Statement::Return(Some(v)) = &mut body[0].value else {
        panic!()
    };
    let ValueKind::Arith { left, .. } = &mut v.node.value else {
        panic!()
    };
    let ValueKind::Read { place, .. } = &mut left.node.value else {
        panic!()
    };
    place.kind = slate_ir::PlaceKind::Binding(slate_ir::BindingId(99));
    let bad = place.id;
    let e = validate(&m).unwrap_err();
    assert_eq!(e.node, Some(bad));
    assert!(e.rule.contains("out of scope"));
    let mut m = module();
    let id = m.functions[0].body.as_ref().unwrap()[0].id;
    m.functions[0].id = id;
    assert_eq!(validate(&m).unwrap_err().rule, "duplicate node id");
}

#[test]
fn conversion_direction() {
    let mut m = module();
    let body = m.functions[0].value.body.as_mut().unwrap();
    let Statement::Return(Some(v)) = &mut body[0].value else {
        panic!()
    };
    let ValueKind::Arith { left, .. } = &v.node.value else {
        panic!()
    };
    let mut operand = left.clone();
    operand.ty = Type::integer(64, true);
    v.node.value = ValueKind::Convert {
        kind: slate_ir::ConversionKind::Widen,
        operand,
        reason: slate_ir::ConversionReason::Explicit,
        semantics: slate_ir::ConversionSema::Exact,
    };
    assert!(validate(&m).unwrap_err().rule.contains("invalid widen"));
}
