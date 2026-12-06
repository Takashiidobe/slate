use foldhash::{HashMap, HashMapExt, HashSet, HashSetExt};
use std::collections::{BTreeMap, BTreeSet};

use super::literal_suffixes::untyped_literal;
use super::shadow::visit_names;
use super::walk::{child_exprs, child_exprs_mut, stmt_exprs, stmt_exprs_mut};
use crate::backend::codegen::MACRO_LIST_HOLE;
use crate::backend::codegen::is_rust_keyword;
use crate::backend::rust_ast::{
    Block, Cfg, Expr, Ident, ImplItem, Item, Label, LayoutQuery, MacroParam, MacroParamShape,
    Pointee, Program, Stmt, Type, UnaryOp, Unsafe, macro_template_base,
};
use crate::function_identity::CallBinding;

const STD_MACROS: &[&str] = &[
    "assert",
    "assert_eq",
    "assert_ne",
    "cfg",
    "column",
    "compile_error",
    "concat",
    "dbg",
    "debug_assert",
    "debug_assert_eq",
    "debug_assert_ne",
    "env",
    "eprint",
    "eprintln",
    "file",
    "format",
    "format_args",
    "include",
    "include_bytes",
    "include_str",
    "line",
    "macro_rules",
    "matches",
    "module_path",
    "option_env",
    "panic",
    "print",
    "println",
    "stringify",
    "todo",
    "unimplemented",
    "unreachable",
    "vec",
    "write",
    "writeln",
];

pub(crate) fn is_valid_macro_name(name: &str) -> bool {
    name != "_" && !is_rust_keyword(name) && !STD_MACROS.contains(&name)
}

fn expr_calls_template(expr: &Expr, names: &BTreeSet<String>) -> bool {
    matches!(expr, Expr::Macro { name, .. } if names.contains(name))
        || child_exprs(expr)
            .into_iter()
            .any(|child| expr_calls_template(child, names))
}

pub fn calls_template(stmts: &[Stmt], names: &BTreeSet<String>) -> bool {
    stmts.iter().any(|stmt| {
        let mut exprs = Vec::new();
        stmt_exprs(stmt, &mut exprs);
        exprs
            .into_iter()
            .any(|expr| expr_calls_template(expr, names))
    })
}

pub fn hole(parameter: &str) -> Expr {
    Expr::Call {
        func: Box::new(Expr::var(format!("${parameter}").into())),
        args: Vec::new(),
        binding: CallBinding::Generated,
        unsafe_: Unsafe(false),
    }
}

pub fn place_hole(parameter: &str) -> Expr {
    Expr::Unary {
        op: UnaryOp::Deref(Pointee::Raw),
        expr: Box::new(Expr::Call {
            func: Box::new(Expr::var(format!("$*{parameter}").into())),
            args: Vec::new(),
            binding: CallBinding::Generated,
            unsafe_: Unsafe(false),
        }),
    }
}

pub fn call_argument_parameter(parameter: &str, element: usize) -> String {
    format!("{parameter}__{element}")
}

fn repeat_hole_parameter(expr: &Expr) -> Option<&str> {
    hole_parameter(expr)?.strip_prefix("..")
}

fn expr_mentions_hole(expr: &Expr, parameter: &str) -> bool {
    hole_parameter(expr) == Some(parameter)
        || child_exprs(expr)
            .into_iter()
            .any(|child| expr_mentions_hole(child, parameter))
}

pub fn make_repeat_parameter(
    template: &mut [Stmt],
    parameter: &str,
    count: usize,
) -> Option<usize> {
    let last = call_argument_parameter(parameter, count.checked_sub(1)?);
    let mut mentions: HashMap<String, usize> = HashMap::new();
    visit_exprs_mut(template, &mut |expr| {
        if let Some(name) = hole_parameter(expr) {
            *mentions.entry(name.to_string()).or_default() += 1;
        }
    });
    let element = |index: usize| call_argument_parameter(parameter, index);
    for bare in [true, false] {
        let mut first = None;
        visit_exprs_mut(template, &mut |expr| {
            let Expr::Call { args, .. } = expr else {
                return;
            };
            let Some(tail) = args.last() else {
                return;
            };
            let found = if bare {
                hole_parameter(tail) == Some(last.as_str())
            } else {
                expr_mentions_hole(tail, &last)
            };
            if first.is_some() || !found {
                return;
            }
            let mut start = count;
            let mut position = args.len();
            while start > 0
                && position > 0
                && hole_parameter(&args[position - 1]) == Some(element(start - 1).as_str())
                && mentions.get(&element(start - 1)) == Some(&1)
            {
                start -= 1;
                position -= 1;
            }
            args.truncate(position);
            args.push(hole(&format!("..{parameter}")));
            first = Some(start);
        });
        if first.is_some() {
            return first;
        }
    }
    None
}

pub fn mentions_hole(template: &mut [Stmt], parameter: &str) -> bool {
    let mut found = false;
    visit_exprs_mut(template, &mut |expr| {
        found |= hole_parameter(expr) == Some(parameter);
    });
    found
}

pub fn make_field_parameter(template: &mut [Stmt], parameter: &str, field_name: &str) -> bool {
    let mut found = false;
    let hole = format!("${parameter}");
    visit_exprs_mut(template, &mut |expr| {
        if let Expr::Field { field: name, .. } | Expr::MacroName(name) = expr
            && name == field_name
        {
            name.clone_from(&hole);
            found = true;
        }
    });
    found
}

fn replace_type(ty: &mut Type, concrete: &Type, parameter: &str) -> bool {
    if ty == concrete {
        *ty = Type::TyVar(Ident::new(format!("${parameter}")));
        return true;
    }
    match ty {
        Type::Ptr { inner, .. } | Type::Ref { inner, .. } | Type::Slice(inner) => {
            replace_type(inner, concrete, parameter)
        }
        Type::Array { elem, .. } => replace_type(elem, concrete, parameter),
        _ => false,
    }
}

fn each_template_type(stmts: &mut [Stmt], visit: &mut impl FnMut(&mut Type)) {
    for stmt in stmts.iter_mut() {
        if let Stmt::Let { ty: Some(ty), .. } = stmt {
            visit(ty);
        }
        for body in stmt.child_bodies_mut() {
            each_template_type(body, visit);
        }
        let mut exprs = Vec::new();
        stmt_exprs_mut(stmt, &mut exprs);
        for expr in exprs {
            visit_expr_mut(expr, &mut |expr| match expr {
                Expr::Cast { expr: operand, .. }
                    if matches!(**operand, Expr::Value(_) | Expr::LayoutQuery { .. }) => {}
                Expr::Cast { ty, .. }
                | Expr::MacroType(ty)
                | Expr::ZeroOf(ty)
                | Expr::LayoutQuery {
                    query:
                        LayoutQuery::SizeOf(ty)
                        | LayoutQuery::AlignOf(ty)
                        | LayoutQuery::OffsetOf { ty, .. },
                    ..
                } => visit(ty),
                Expr::Block(block) => {
                    each_template_type(&mut block.stmts, visit);
                }
                _ => {}
            });
        }
    }
}

pub fn make_type_parameter(template: &mut [Stmt], parameter: &str, concrete: &Type) -> bool {
    let mut found = false;
    each_template_type(template, &mut |ty| {
        found |= replace_type(ty, concrete, parameter);
    });
    found
}

fn fill_type(ty: &mut Type, params: &[MacroParam], args: &[Expr]) {
    match ty {
        Type::TyVar(name) => {
            let Some(parameter) = name.as_str().strip_prefix('$') else {
                return;
            };
            let value = params
                .iter()
                .position(|param| param.name == parameter)
                .and_then(|index| args.get(index));
            if let Some(Expr::MacroType(concrete)) = value {
                *ty = concrete.clone();
            }
        }
        Type::Ptr { inner, .. } | Type::Ref { inner, .. } | Type::Slice(inner) => {
            fill_type(inner, params, args);
        }
        Type::Array { elem, .. } => fill_type(elem, params, args),
        _ => {}
    }
}

fn fill_field(field: &mut String, params: &[MacroParam], args: &[Expr]) {
    let Some(parameter) = field.strip_prefix('$') else {
        return;
    };
    let value = params
        .iter()
        .position(|param| param.name == parameter)
        .and_then(|index| args.get(index));
    if let Some(Expr::MacroName(name)) = value {
        field.clone_from(name);
    }
}

fn any_hole_name(expr: &Expr) -> Option<&str> {
    let Expr::Call { func, args, .. } = expr else {
        return None;
    };
    let Expr::Var { name, .. } = &**func else {
        return None;
    };
    if args.is_empty() {
        name.as_str().strip_prefix('$')
    } else {
        None
    }
}

fn hole_parameter(expr: &Expr) -> Option<&str> {
    any_hole_name(expr).filter(|name| !name.starts_with('*'))
}

fn place_pointer_parameter(expr: &Expr) -> Option<&str> {
    any_hole_name(expr)?.strip_prefix('*')
}

fn place_hole_parameter(expr: &Expr) -> Option<&str> {
    let Expr::Unary {
        op: UnaryOp::Deref(_),
        expr,
    } = expr
    else {
        return None;
    };
    place_pointer_parameter(expr)
}

fn place_of_argument(argument: &Expr) -> Expr {
    match argument {
        Expr::AddrOf { expr, .. } | Expr::Ref { expr, .. } => (**expr).clone(),
        other => Expr::Unary {
            op: UnaryOp::Deref(Pointee::Raw),
            expr: Box::new(other.clone()),
        },
    }
}

pub fn make_place_parameter(template: &mut [Stmt], parameter: &str) {
    let read = place_hole(parameter);
    visit_exprs_mut(template, &mut |expr| {
        if hole_parameter(expr) == Some(parameter) {
            *expr = read.clone();
        }
    });
}

fn mutated_parameter(place: &Expr) -> Option<&str> {
    match place {
        Expr::Field { base, .. } | Expr::TupleField { base, .. } | Expr::Index { base, .. } => {
            mutated_parameter(base)
        }
        other => place_hole_parameter(other),
    }
}

fn reads_place_parameter(expr: &Expr, parameter: &str) -> bool {
    place_pointer_parameter(expr) == Some(parameter)
        || child_exprs(expr)
            .into_iter()
            .any(|child| reads_place_parameter(child, parameter))
}

fn expr_mutates_parameter(expr: &Expr, parameter: &str) -> bool {
    let here = match expr {
        Expr::AddrOf {
            mutable: true,
            expr,
        }
        | Expr::Ref {
            mutable: true,
            expr,
        }
        | Expr::ArrayPtr {
            mutable: true,
            array: expr,
        } => mutated_parameter(expr) == Some(parameter),
        Expr::MethodCall { recv, .. } | Expr::MethodCallGeneric { recv, .. } => {
            mutated_parameter(recv) == Some(parameter)
        }
        Expr::AtomicRef { .. }
        | Expr::AtomicLoad { .. }
        | Expr::AtomicStore { .. }
        | Expr::AtomicFetch { .. }
        | Expr::AtomicSwap { .. }
        | Expr::AtomicCompareExchange { .. } => reads_place_parameter(expr, parameter),
        Expr::Block(block) => stmts_mutate_parameter(&block.stmts, parameter),
        _ => false,
    };
    here || child_exprs(expr)
        .into_iter()
        .any(|child| expr_mutates_parameter(child, parameter))
}

fn stmts_mutate_parameter(stmts: &[Stmt], parameter: &str) -> bool {
    stmts.iter().any(|stmt| {
        if let Stmt::Assign { target, .. } | Stmt::CompoundAssign { target, .. } = stmt
            && mutated_parameter(target) == Some(parameter)
        {
            return true;
        }
        let mut stmt = stmt.clone();
        let mut exprs = Vec::new();
        stmt_exprs_mut(&mut stmt, &mut exprs);
        exprs
            .into_iter()
            .any(|expr| expr_mutates_parameter(expr, parameter))
            || stmt
                .child_bodies_mut()
                .into_iter()
                .any(|body| stmts_mutate_parameter(body, parameter))
    })
}

pub fn parameter_is_written(template: &[Stmt], parameter: &str) -> bool {
    stmts_mutate_parameter(template, parameter)
}

pub(crate) fn visit_exprs_mut(stmts: &mut [Stmt], visit: &mut impl FnMut(&mut Expr)) {
    for stmt in stmts {
        let mut exprs = Vec::new();
        stmt_exprs_mut(stmt, &mut exprs);
        for expr in exprs {
            visit_expr_mut(expr, visit);
        }
    }
}

fn visit_expr_mut(expr: &mut Expr, visit: &mut impl FnMut(&mut Expr)) {
    visit(expr);
    for child in child_exprs_mut(expr) {
        visit_expr_mut(child, visit);
    }
}

pub fn fill_holes(template: &mut [Stmt], params: &[MacroParam], args: &[Expr]) {
    let argument = |parameter: &str| {
        let index = params.iter().position(|param| param.name == parameter)?;
        args.get(index)
    };
    each_template_type(template, &mut |ty| fill_type(ty, params, args));
    visit_exprs_mut(template, &mut |expr| {
        if let Expr::Call { args: values, .. } = expr
            && let Some(parameter) = values.last().and_then(repeat_hole_parameter)
            && let Some(index) = params.iter().position(|param| param.name == parameter)
        {
            values.pop();
            values.extend(args.get(index..).unwrap_or_default().iter().cloned());
        }
        match expr {
            Expr::Field { field, .. } | Expr::MacroName(field) => fill_field(field, params, args),
            _ => {}
        }
        let value = if let Some(parameter) = place_hole_parameter(expr) {
            argument(parameter).map(place_of_argument)
        } else if let Some(parameter) = place_pointer_parameter(expr) {
            argument(parameter).cloned()
        } else {
            hole_parameter(expr)
                .and_then(argument)
                .map(|argument| match argument {
                    Expr::MacroName(name) => Expr::var(name.as_str().into()),
                    other => other.clone(),
                })
        };
        if let Some(value) = value {
            *expr = value;
        }
    });
}

pub fn collapse_address_of_deref(stmts: &mut [Stmt]) {
    visit_exprs_mut(stmts, &mut |expr| {
        if let Expr::AddrOf { expr: inner, .. } = expr
            && let Expr::Unary {
                op: UnaryOp::Deref(_),
                expr: pointer,
            } = &**inner
        {
            *expr = (**pointer).clone();
        }
    });
}

pub fn collapse_literal_casts(stmts: &mut [Stmt]) {
    visit_exprs_mut(stmts, &mut |expr| {
        if let Expr::Cast {
            expr: inner, ty, ..
        } = expr
        {
            let literal = std::mem::replace(&mut **inner, Expr::Todo(String::new()));
            **inner = untyped_literal(literal, ty);
        }
    });
}

pub fn expand_template_calls(stmts: &mut Vec<Stmt>, templates: &BTreeMap<String, Item>) {
    let mut out = Vec::with_capacity(stmts.len());
    for mut stmt in std::mem::take(stmts) {
        if let Stmt::Expr(Expr::Macro { name, args }) = &stmt
            && let Some(Item::MacroRules {
                params,
                body,
                value: false,
                ..
            }) = templates.get(name)
        {
            let mut body = body.clone();
            fill_holes(&mut body, params, args);
            expand_template_calls(&mut body, templates);
            out.extend(body);
            continue;
        }
        for body in stmt.child_bodies_mut() {
            expand_template_calls(body, templates);
        }
        let mut exprs = Vec::new();
        stmt_exprs_mut(&mut stmt, &mut exprs);
        for expr in exprs {
            visit_expr_mut(expr, &mut |expr| expand_value_call(expr, templates));
        }
        out.push(stmt);
    }
    *stmts = out;
}

fn expand_value_call(expr: &mut Expr, templates: &BTreeMap<String, Item>) {
    let Expr::Macro { name, args } = expr else {
        return;
    };
    let Some(Item::MacroRules {
        params,
        body,
        value: true,
        ..
    }) = templates.get(name)
    else {
        return;
    };
    let mut body = body.clone();
    fill_holes(&mut body, params, args);
    expand_template_calls(&mut body, templates);
    let Some(Stmt::Return(Some(value))) = body.pop() else {
        return;
    };
    *expr = if body.is_empty() {
        value
    } else {
        Expr::Block(Box::new(Block {
            stmts: body,
            tail: Some(Box::new(value)),
        }))
    };
}

fn template_local_base(name: &str) -> (String, bool) {
    let trimmed = name.trim_end_matches(|c: char| c.is_ascii_digit());
    if trimmed.len() < name.len()
        && let Some(original) = trimmed.strip_suffix("__slate_shadow_")
    {
        return template_local_base(original);
    }
    if trimmed.len() == name.len() {
        return (name.to_string(), false);
    }
    if trimmed.ends_with("__") && trimmed.len() > 2 {
        return (trimmed.to_string(), true);
    }
    if name.starts_with("__") {
        return (trimmed.to_string(), false);
    }
    (name.to_string(), false)
}

fn each_label(stmts: &mut [Stmt], visit: &mut impl FnMut(&mut Label)) {
    for stmt in stmts {
        match stmt {
            Stmt::Loop {
                label: Some(label), ..
            }
            | Stmt::For {
                label: Some(label), ..
            }
            | Stmt::While {
                label: Some(label), ..
            }
            | Stmt::Break(Some(label))
            | Stmt::Continue(Some(label))
            | Stmt::LabeledBlock { label, .. } => visit(label),
            _ => {}
        }
        for body in stmt.child_bodies_mut() {
            each_label(body, visit);
        }
        let mut exprs = Vec::new();
        stmt_exprs_mut(stmt, &mut exprs);
        for expr in exprs {
            visit_expr_mut(expr, &mut |expr| {
                if let Expr::Block(block) = expr {
                    each_label(&mut block.stmts, visit);
                }
            });
        }
    }
}

pub fn erase_binding_names(stmts: &mut [Stmt]) {
    let mut current = HashMap::new();
    let mut next = 0;
    for stmt in stmts.iter_mut() {
        visit_names(stmt, |name, binds| {
            if binds {
                next += 1;
                current.insert(*name, Ident::new(format!("__local_{next}")));
            }
            if let Some(fresh) = current.get(name) {
                *name = *fresh;
            }
        });
    }
    let erased = Ident::new("__label");
    each_label(stmts, &mut |label| *label.ident_mut() = erased);
}

pub fn normalize_locals(template: &mut [Stmt]) {
    let mut bound = Vec::new();
    let mut known = HashSet::new();
    for stmt in template.iter_mut() {
        visit_names(stmt, |name, binds| {
            if binds && known.insert(*name) {
                bound.push(*name);
            }
        });
    }
    let mut taken: HashSet<Ident> = HashSet::new();
    for stmt in template.iter_mut() {
        visit_names(stmt, |name, _| {
            if !known.contains(name) {
                taken.insert(*name);
            }
        });
    }
    let mut renamed = HashMap::new();
    for name in bound {
        let (base, needs_suffix) = template_local_base(name.as_str());
        let mut suffix = 1;
        let mut fresh = if needs_suffix {
            Ident::new(format!("{base}{suffix}"))
        } else {
            Ident::new(base.clone())
        };
        while !taken.insert(fresh) {
            suffix += 1;
            fresh = Ident::new(format!("{base}{suffix}"));
        }
        renamed.insert(name, fresh);
    }
    for stmt in template.iter_mut() {
        visit_names(stmt, |name, _| {
            if let Some(fresh) = renamed.get(name) {
                *name = *fresh;
            }
        });
    }
    let mut labels: HashMap<String, Ident> = HashMap::new();
    each_label(template, &mut |label| {
        let next = labels.len();
        let fresh = *labels
            .entry(label.as_str().to_string())
            .or_insert_with(|| Ident::new(format!("__slate_label_{next}")));
        *label.ident_mut() = fresh;
    });
}

fn place_parameter_indices(params: &[MacroParam], body: &mut [Stmt]) -> Vec<usize> {
    let mut names = HashSet::new();
    visit_exprs_mut(body, &mut |expr| {
        if let Some(parameter) = place_pointer_parameter(expr) {
            names.insert(parameter.to_string());
        }
    });
    params
        .iter()
        .enumerate()
        .filter(|(_, param)| names.contains(&param.name))
        .map(|(index, _)| index)
        .collect()
}

fn finish_expr(expr: &mut Expr) {
    let finished = if let Some(parameter) = repeat_hole_parameter(expr) {
        Some(Expr::var(format!("{MACRO_LIST_HOLE}{parameter}").into()))
    } else if let Some(parameter) = place_hole_parameter(expr) {
        Some(Expr::var(format!("${parameter}").into()))
    } else if let Some(parameter) = place_pointer_parameter(expr) {
        Some(Expr::AddrOf {
            mutable: true,
            expr: Box::new(Expr::var(format!("${parameter}").into())),
        })
    } else {
        hole_parameter(expr).map(|parameter| Expr::var(format!("${parameter}").into()))
    };
    if let Some(finished) = finished {
        *expr = finished;
    }
}

pub(super) type PlaceParameters = HashMap<String, Vec<usize>>;

pub(super) fn finish_holes(program: &mut Program) -> PlaceParameters {
    let mut places = HashMap::new();
    for item in &mut program.items {
        if let Item::MacroRules {
            name, params, body, ..
        } = item
        {
            places.insert(name.clone(), place_parameter_indices(params, body));
            visit_exprs_mut(body, &mut finish_expr);
        }
    }
    places
}

pub(super) fn finish_place_arguments(program: &mut Program, places: &PlaceParameters) {
    each_body(&mut program.items, &mut |body| {
        visit_exprs_mut(body, &mut |expr| {
            if let Expr::Macro { name, args } = expr
                && let Some(indices) = places.get(name)
            {
                for &index in indices {
                    if let Some(argument) = args.get_mut(index) {
                        *argument = place_of_argument(argument);
                    }
                }
            }
        });
    });
}

pub(super) fn each_body(items: &mut [Item], visit: &mut impl FnMut(&mut [Stmt])) {
    for item in items {
        match item {
            Item::Fn(func) => visit(&mut func.body),
            Item::MacroRules { body, .. } => visit(body),
            Item::Cfg { item, .. } => each_body(std::slice::from_mut(item), visit),
            Item::InlineMod { items, .. } => each_body(items, visit),
            Item::Impl(impl_block) => {
                for impl_item in &mut impl_block.items {
                    if let ImplItem::Method(method) = impl_item
                        && let Expr::Block(block) = &mut method.body
                    {
                        visit(&mut block.stmts);
                    }
                }
            }
            _ => {}
        }
    }
}

fn each_rules_name(items: &mut [Item], visit: &mut impl FnMut(&mut String)) {
    for item in items {
        match item {
            Item::MacroRules { name, .. } => visit(name),
            Item::Cfg { item, .. } => each_rules_name(std::slice::from_mut(item), visit),
            Item::InlineMod { items, .. } => each_rules_name(items, visit),
            _ => {}
        }
    }
}

fn each_call_name(stmts: &mut [Stmt], visit: &mut impl FnMut(&mut String)) {
    visit_exprs_mut(stmts, &mut |expr| {
        if let Expr::Macro { name, .. } = expr {
            visit(name);
        }
    });
}

fn each_rules<'a>(items: &'a [Item], visit: &mut impl FnMut(&'a Item)) {
    for item in items {
        match item {
            Item::MacroRules { .. } => visit(item),
            Item::Cfg { item, .. } => each_rules(std::slice::from_ref(item), visit),
            Item::InlineMod { items, .. } => each_rules(items, visit),
            _ => {}
        }
    }
}

fn identical_templates<'a>(rules: impl IntoIterator<Item = &'a Item>) -> HashMap<String, String> {
    let rules: Vec<&Item> = rules.into_iter().collect();
    let mut leaders: HashMap<String, String> = HashMap::new();
    loop {
        type Shape<'b> = (&'b str, &'b [MacroParam], bool, bool, Vec<Stmt>);
        let mut seen: HashMap<Shape, &str> = HashMap::new();
        let mut next: HashMap<String, String> = HashMap::new();
        for rule in &rules {
            let Item::MacroRules {
                name,
                params,
                body,
                value,
                returns,
                ..
            } = rule
            else {
                continue;
            };
            let Some(base) = macro_template_base(name) else {
                continue;
            };
            let mut body = body.clone();
            each_call_name(&mut body, &mut |call| {
                if let Some(leader) = leaders.get(call.as_str()) {
                    call.clone_from(leader);
                }
            });
            let leader = *seen
                .entry((base, params, *value, *returns, body))
                .or_insert(name);
            if leader != name {
                next.insert(name.clone(), leader.to_string());
            }
        }
        if next == leaders {
            return leaders;
        }
        leaders = next;
    }
}

fn drop_repeated_rules(items: &mut Vec<Item>) {
    let ungated: HashSet<Item> = items
        .iter()
        .filter(|item| matches!(item, Item::MacroRules { .. }))
        .cloned()
        .collect();
    let mut kept: HashSet<Item> = HashSet::new();
    items.retain(|item| match item {
        Item::MacroRules { .. } => kept.insert(item.clone()),
        Item::Cfg { item: inner, .. } if matches!(**inner, Item::MacroRules { .. }) => {
            !ungated.contains(&**inner) && kept.insert(item.clone())
        }
        _ => true,
    });
    for item in items {
        if let Item::InlineMod { items, .. } = item {
            drop_repeated_rules(items);
        }
    }
}

pub fn assign_template_names<'a>(programs: impl Iterator<Item = &'a mut Program>) {
    let mut programs: Vec<&mut Program> = programs.collect();
    let mut rules = Vec::new();
    for program in &programs {
        each_rules(&program.items, &mut |rule| rules.push(rule.clone()));
    }
    let leaders = identical_templates(&rules);
    if !leaders.is_empty() {
        for program in &mut programs {
            rename_templates(&mut program.items, &leaders);
            drop_repeated_rules(&mut program.items);
        }
    }
    let mut uses: BTreeMap<String, usize> = BTreeMap::new();
    for program in &mut programs {
        each_rules_name(&mut program.items, &mut |name| {
            uses.entry(name.clone()).or_default();
        });
        each_body(&mut program.items, &mut |body| {
            each_call_name(body, &mut |name| {
                if macro_template_base(name).is_some() {
                    *uses.entry(name.clone()).or_default() += 1;
                }
            });
        });
    }
    let mut by_base: BTreeMap<String, Vec<(usize, String)>> = BTreeMap::new();
    for (name, count) in uses {
        let base = macro_template_base(&name).unwrap_or_default().to_string();
        by_base.entry(base).or_default().push((count, name));
    }
    let mut renamed: HashMap<String, String> = HashMap::new();
    for (base, mut variants) in by_base {
        variants.sort_by(|a, b| b.0.cmp(&a.0).then_with(|| a.1.cmp(&b.1)));
        for (index, (_, name)) in variants.into_iter().enumerate() {
            let fresh = match index {
                0 => base.clone(),
                _ => format!("{base}__{}", index + 1),
            };
            renamed.insert(name, fresh);
        }
    }
    for program in &mut programs {
        rename_templates(&mut program.items, &renamed);
        constant_templates(&mut program.items);
    }
}

fn taken_names(items: &mut [Item], taken: &mut HashSet<String>) {
    for item in items.iter_mut() {
        match item {
            Item::Fn(func) => {
                taken.insert(func.name.clone());
                taken.extend(func.params.iter().map(|param| param.name.clone()));
            }
            Item::Static { name, .. } | Item::Const { name, .. } | Item::TypeAlias { name, .. } => {
                taken.insert(name.clone());
            }
            Item::Cfg { item, .. } => taken_names(std::slice::from_mut(item), taken),
            Item::InlineMod { items, .. } => taken_names(items, taken),
            _ => {}
        }
    }
    each_body(items, &mut |body| {
        for stmt in body {
            visit_names(stmt, |name, _| {
                taken.insert(name.to_string());
            });
        }
    });
}

fn constant_template(item: &Item, taken: &HashSet<String>) -> Option<Item> {
    let Item::MacroRules {
        name,
        params,
        body,
        value: true,
        constant: Some(ty),
        ..
    } = item
    else {
        return None;
    };
    let [Stmt::Return(Some(init))] = body.as_slice() else {
        return None;
    };
    (params.is_empty() && !taken.contains(name) && const_evaluable(init)).then(|| Item::Const {
        attrs: Vec::new(),
        name: name.clone(),
        ty: ty.clone(),
        init: init.clone(),
    })
}

fn const_evaluable(expr: &Expr) -> bool {
    matches!(
        expr,
        Expr::Value(_)
            | Expr::HexFloat(_)
            | Expr::Unary { .. }
            | Expr::Binary { .. }
            | Expr::Cast { .. }
    ) && child_exprs(expr).into_iter().all(const_evaluable)
}

fn convert_constant_templates(
    items: &mut [Item],
    taken: &HashSet<String>,
    converted: &mut HashSet<String>,
) {
    for item in items {
        match item {
            Item::Cfg { item, .. } => {
                convert_constant_templates(std::slice::from_mut(item), taken, converted)
            }
            Item::InlineMod { items, .. } => convert_constant_templates(items, taken, converted),
            _ => {
                if let Some(constant) = constant_template(item, taken) {
                    if let Item::Const { name, .. } = &constant {
                        converted.insert(name.clone());
                    }
                    *item = constant;
                }
            }
        }
    }
}

fn constant_templates(items: &mut [Item]) {
    let mut taken = HashSet::new();
    taken_names(items, &mut taken);
    let mut converted = HashSet::new();
    convert_constant_templates(items, &taken, &mut converted);
    if converted.is_empty() {
        return;
    }
    each_body(items, &mut |body| {
        visit_exprs_mut(body, &mut |expr| {
            if let Expr::Macro { name, args } = expr
                && args.is_empty()
                && converted.contains(name)
            {
                *expr = Expr::var(Ident::new(name.as_str()));
            }
        });
    });
}

fn each_stmt_list(stmts: &mut Vec<Stmt>, visit: &mut impl FnMut(&mut Vec<Stmt>)) {
    for stmt in stmts.iter_mut() {
        match stmt {
            Stmt::If {
                then_body,
                else_body,
                ..
            }
            | Stmt::LetIf {
                then_body,
                else_body,
                ..
            } => {
                each_stmt_list(then_body, visit);
                each_stmt_list(else_body, visit);
            }
            Stmt::LetElse {
                else_body: body, ..
            }
            | Stmt::Loop { body, .. }
            | Stmt::For { body, .. }
            | Stmt::Scope { body }
            | Stmt::LabeledBlock { body, .. }
            | Stmt::Cfg { body, .. } => each_stmt_list(body, visit),
            Stmt::Unsafe { body } | Stmt::While { body, .. } | Stmt::Block(body) => {
                each_stmt_list(&mut body.stmts, visit);
            }
            _ => {}
        }
    }
    visit(stmts);
}

fn each_fn_body(items: &mut [Item], visit: &mut impl FnMut(&mut Vec<Stmt>)) {
    for item in items {
        match item {
            Item::Fn(func) => visit(&mut func.body),
            Item::Cfg { item, .. } => each_fn_body(std::slice::from_mut(item), visit),
            Item::InlineMod { items, .. } => each_fn_body(items, visit),
            _ => {}
        }
    }
}

fn each_rules_body(items: &mut [Item], visit: &mut impl FnMut(&mut Vec<Stmt>)) {
    for item in items {
        match item {
            Item::MacroRules { body, .. } => visit(body),
            Item::Cfg { item, .. } => each_rules_body(std::slice::from_mut(item), visit),
            Item::InlineMod { items, .. } => each_rules_body(items, visit),
            _ => {}
        }
    }
}

pub fn drop_empty_templates<'a>(programs: impl Iterator<Item = &'a mut Program>) {
    let mut programs: Vec<&mut Program> = programs.collect();
    let mut empty: BTreeMap<String, bool> = BTreeMap::new();
    for program in &programs {
        each_rules(&program.items, &mut |rule| {
            if let Item::MacroRules {
                name, body, value, ..
            } = rule
                && macro_template_base(name).is_some()
            {
                let all_empty = empty.entry(name.clone()).or_insert(true);
                *all_empty &= !*value && body.is_empty();
            }
        });
    }
    empty.retain(|_, all_empty| *all_empty);
    if empty.is_empty() {
        return;
    }
    let mut drop_calls = |stmts: &mut Vec<Stmt>| {
        stmts.retain(|stmt| match stmt {
            Stmt::Expr(Expr::Macro { name, .. }) => !empty.contains_key(name),
            Stmt::Cfg { body, .. } => !body.is_empty(),
            _ => true,
        });
    };
    for program in &mut programs {
        program.items.retain(|item| {
            let rule = match item {
                Item::Cfg { item, .. } => &**item,
                _ => item,
            };
            !matches!(rule, Item::MacroRules { name, .. } if empty.contains_key(name))
        });
        let mut visit = |body: &mut Vec<Stmt>| each_stmt_list(body, &mut drop_calls);
        each_fn_body(&mut program.items, &mut visit);
        each_rules_body(&mut program.items, &mut visit);
    }
}

fn nonempty_statement_macros(items: &[Item]) -> BTreeMap<String, Cfg> {
    let mut gated: BTreeMap<&str, Option<Vec<Cfg>>> = BTreeMap::new();
    for item in items {
        let (cfg, rule) = match item {
            Item::MacroRules { .. } => (None, item),
            Item::Cfg { cfg, item } => (Some(cfg), &**item),
            _ => continue,
        };
        let Item::MacroRules { name, value, .. } = rule else {
            continue;
        };
        let cfgs = gated.entry(name).or_insert_with(|| Some(Vec::new()));
        match (cfg, cfgs.as_mut()) {
            (Some(cfg), Some(known)) if !*value => known.push(cfg.clone()),
            _ => *cfgs = None,
        }
    }
    gated
        .into_iter()
        .filter_map(|(name, cfgs)| {
            let mut cfgs = cfgs?;
            let cfg = match cfgs.len() {
                1 => cfgs.pop()?,
                _ => Cfg::Any(cfgs),
            };
            Some((name.to_string(), cfg))
        })
        .collect()
}

enum GatedStmt {
    Keep,
    Comment,
    Call(String),
}

pub fn ungate_empty_macro_calls(items: &mut Vec<Item>, equivalent: &dyn Fn(&Cfg, &Cfg) -> bool) {
    let nonempty = nonempty_statement_macros(items);
    if nonempty.is_empty() {
        return;
    }
    let classify = |stmt: &Stmt, cfg: &Cfg| match stmt {
        Stmt::Comment(_) => GatedStmt::Comment,
        Stmt::Expr(Expr::Macro { name, .. })
            if nonempty
                .get(name)
                .is_some_and(|condition| equivalent(cfg, condition)) =>
        {
            GatedStmt::Call(name.clone())
        }
        _ => GatedStmt::Keep,
    };
    let mut ungated: BTreeSet<String> = BTreeSet::new();
    each_fn_body(items, &mut |body| {
        each_stmt_list(body, &mut |stmts| {
            if !stmts.iter().any(|stmt| matches!(stmt, Stmt::Cfg { .. })) {
                return;
            }
            let mut out = Vec::with_capacity(stmts.len());
            for stmt in stmts.drain(..) {
                let Stmt::Cfg { cfg, body } = stmt else {
                    out.push(stmt);
                    continue;
                };
                let kinds: Vec<GatedStmt> = body.iter().map(|stmt| classify(stmt, &cfg)).collect();
                let calls = kinds.iter().any(|kind| matches!(kind, GatedStmt::Call(_)));
                let kept = kinds.iter().any(|kind| matches!(kind, GatedStmt::Keep));
                let declares = body.iter().any(|stmt| {
                    matches!(
                        stmt,
                        Stmt::Let { .. } | Stmt::LetElse { .. } | Stmt::LetIf { .. }
                    )
                });
                if !calls || (kept && declares) {
                    out.push(Stmt::Cfg { cfg, body });
                    continue;
                }
                let mut run = Vec::new();
                for (stmt, kind) in body.into_iter().zip(kinds) {
                    match kind {
                        GatedStmt::Keep => run.push(stmt),
                        GatedStmt::Comment if !run.is_empty() => run.push(stmt),
                        GatedStmt::Comment => out.push(stmt),
                        GatedStmt::Call(name) => {
                            if !run.is_empty() {
                                out.push(Stmt::Cfg {
                                    cfg: cfg.clone(),
                                    body: std::mem::take(&mut run),
                                });
                            }
                            ungated.insert(name);
                            out.push(stmt);
                        }
                    }
                }
                if !run.is_empty() {
                    out.push(Stmt::Cfg { cfg, body: run });
                }
            }
            *stmts = out;
        });
    });
    for name in ungated {
        let Some(last) = items
            .iter()
            .rposition(|item| matches!(item, Item::Cfg { item, .. } if matches!(&**item, Item::MacroRules { name: known, .. } if *known == name)))
        else {
            continue;
        };
        let empty = Item::Cfg {
            cfg: Cfg::Not(Box::new(nonempty[&name].clone())),
            item: Box::new(Item::MacroRules {
                comments: Vec::new(),
                name,
                params: vec![MacroParam {
                    name: "tokens".to_string(),
                    shape: MacroParamShape::Tokens,
                }],
                body: Vec::new(),
                value: false,
                returns: false,
                constant: None,
            }),
        };
        items.insert(last + 1, empty);
    }
}

pub fn rename_templates(items: &mut [Item], renamed: &HashMap<String, String>) {
    let mut apply = |name: &mut String| {
        if let Some(fresh) = renamed.get(name) {
            name.clone_from(fresh);
        }
    };
    each_rules_name(items, &mut apply);
    each_body(items, &mut |body| {
        each_call_name(body, &mut apply);
    });
}
