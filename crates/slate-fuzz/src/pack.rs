use crate::rustc::{self, Emit};
use c2rust::backend::rust_ast::{
    Attr, CrateAttr, ExternDecl, FnDef, Item, Program, Runtime, Visibility,
};
use std::collections::BTreeSet;
use std::ops::Range;
use std::path::{Path, PathBuf};

#[derive(Clone)]
pub struct Case {
    pub name: String,
    pub program: Program,
    pub call: Option<Call>,
}

#[derive(Clone)]
pub struct Call {
    pub function: String,
    pub arity: usize,
}

pub struct Batch {
    pub cases: Vec<Case>,
    pub source: String,
    lines: Vec<Range<usize>>,
    pub rustflags: Vec<String>,
    pub dispatched: bool,
    pub alone: Option<&'static str>,
}

pub struct Built {
    pub names: Vec<String>,
    pub binary: Option<PathBuf>,
    pub dispatched: bool,
}

pub struct Failure {
    pub name: String,
    pub error: String,
}

#[derive(Default)]
pub struct Outcome {
    pub built: Vec<Built>,
    pub failures: Vec<Failure>,
    pub compiles: usize,
}

impl Batch {
    fn case_at(&self, line: usize) -> Option<usize> {
        self.lines.iter().position(|range| range.contains(&line))
    }
}

pub fn build(
    runtime: &rustc::Runtime,
    emit: Emit,
    batch: &Batch,
    dir: &Path,
    name: &str,
) -> Result<Outcome, String> {
    let mut outcome = Outcome::default();
    settle(runtime, emit, batch, dir, name, &mut outcome)?;
    Ok(outcome)
}

fn settle(
    runtime: &rustc::Runtime,
    kind: Emit,
    batch: &Batch,
    dir: &Path,
    name: &str,
    outcome: &mut Outcome,
) -> Result<(), String> {
    let compiled = runtime.compile(kind, &batch.source, &batch.rustflags, dir, name)?;
    outcome.compiles += 1;
    if compiled.ok() {
        outcome.built.push(Built {
            names: batch.cases.iter().map(|case| case.name.clone()).collect(),
            binary: compiled.binary,
            dispatched: batch.dispatched,
        });
        return Ok(());
    }
    let errors = compiled.errors();
    if let [case] = &batch.cases[..] {
        outcome.failures.push(Failure {
            name: case.name.clone(),
            error: errors[0].rendered.clone(),
        });
        return Ok(());
    }
    let suspects: BTreeSet<usize> = errors
        .iter()
        .filter_map(|error| batch.case_at(error.line?))
        .collect();
    let mut failing = BTreeSet::new();
    for &index in &suspects {
        let alone = self::emit(vec![batch.cases[index].clone()], batch.alone);
        let compiled = runtime.compile(
            kind,
            &alone.source,
            &alone.rustflags,
            dir,
            &format!("{name}_{index}"),
        )?;
        outcome.compiles += 1;
        if !compiled.ok() {
            outcome.failures.push(Failure {
                name: batch.cases[index].name.clone(),
                error: compiled.errors()[0].rendered.clone(),
            });
            failing.insert(index);
        }
    }
    let mut cases = batch.cases.clone();
    if failing.is_empty() {
        let back = cases.split_off(cases.len() / 2);
        for (half, cases) in [("a", cases), ("b", back)] {
            let half_batch = self::emit(cases, batch.alone);
            settle(
                runtime,
                kind,
                &half_batch,
                dir,
                &format!("{name}{half}"),
                outcome,
            )?;
        }
        return Ok(());
    }
    let rest: Vec<Case> = cases
        .into_iter()
        .enumerate()
        .filter(|(index, _)| !failing.contains(index))
        .map(|(_, case)| case)
        .collect();
    if rest.is_empty() {
        return Ok(());
    }
    let rest = self::emit(rest, batch.alone);
    settle(runtime, kind, &rest, dir, &format!("{name}r"), outcome)
}

#[derive(Clone, PartialEq, Eq)]
struct Key {
    stack_protector: Option<slate_parser::compiler_options::StackProtector>,
    stack_protector_guard: bool,
    sanitize: Option<slate_parser::sanitizers::Instrumentation>,
    reg_struct_return: bool,
    regparm: u8,
    linux: bool,
}

impl Key {
    fn of(program: &Program) -> Self {
        Self {
            stack_protector: program.stack_protector,
            stack_protector_guard: program.stack_protector_guard,
            sanitize: program.sanitize,
            reg_struct_return: program.reg_struct_return,
            regparm: program.regparm,
            linux: program.linux,
        }
    }
}

#[derive(Default)]
struct Symbols {
    exports: BTreeSet<String>,
    imports: BTreeSet<String>,
}

impl Symbols {
    fn conflicts(&self, other: &Symbols) -> bool {
        !self.exports.is_disjoint(&other.exports)
            || !self.exports.is_disjoint(&other.imports)
            || !self.imports.is_disjoint(&other.exports)
    }

    fn extend(&mut self, other: Symbols) {
        self.exports.extend(other.exports);
        self.imports.extend(other.imports);
    }
}

fn hazard(attr: &Attr) -> Option<&'static str> {
    match attr {
        Attr::CfgAttr(_, inner) => hazard(inner),
        Attr::Used(_) => Some("#[used]"),
        Attr::WeakLinkage | Attr::ExternWeakLinkage => Some("weak linkage"),
        Attr::LinkSection(section)
            if [".init_array", ".fini_array", ".ctors", ".dtors"]
                .iter()
                .any(|prefix| section.starts_with(prefix)) =>
        {
            Some("constructor or destructor section")
        }
        _ => None,
    }
}

fn symbol<'a>(attrs: &'a [Attr], name: &'a str) -> Option<&'a str> {
    attrs.iter().find_map(|attr| match attr {
        Attr::NoMangle => Some(name),
        Attr::ExportName(symbol) | Attr::LinkName(symbol) => Some(symbol.as_str()),
        Attr::CfgAttr(_, inner) => symbol(std::slice::from_ref(inner), name),
        _ => None,
    })
}

fn scan(items: &[Item], symbols: &mut Symbols) -> Result<(), &'static str> {
    let check = |attrs: &[Attr]| attrs.iter().find_map(hazard).map_or(Ok(()), Err);
    for item in items {
        match item {
            Item::Fn(FnDef { attrs, name, .. }) | Item::Static { attrs, name, .. } => {
                check(attrs)?;
                if let Some(symbol) = symbol(attrs, name) {
                    symbols.exports.insert(symbol.to_string());
                }
            }
            Item::ExternBlock { decls, .. } => {
                for decl in decls {
                    let (attrs, name) = match decl {
                        ExternDecl::Fn(function) => (&function.attrs, &function.name),
                        ExternDecl::Static { attrs, name, .. } => (attrs, name),
                    };
                    check(attrs)?;
                    symbols
                        .imports
                        .insert(symbol(attrs, name).unwrap_or(name).to_string());
                }
            }
            Item::InlineMod { items, .. } => scan(items, symbols)?,
            Item::Cfg { item, .. } => scan(std::slice::from_ref(item), symbols)?,
            Item::GlobalAsm(_) | Item::Comdat { .. } => return Err("global asm"),
            _ => {}
        }
    }
    Ok(())
}

fn classify(program: &Program) -> Result<(Key, Symbols), &'static str> {
    if program.runtime != Runtime::Std || program.no_builtins {
        return Err("freestanding or no_std");
    }
    let mut symbols = Symbols::default();
    scan(&program.items, &mut symbols)?;
    Ok((Key::of(program), symbols))
}

fn exports_main(program: &Program) -> bool {
    program.items.iter().any(|item| {
        matches!(item, Item::Fn(FnDef { name, attrs, .. }) if symbol(attrs, name) == Some("main"))
    })
}

fn has_entry(program: &Program) -> bool {
    program.items.iter().any(
        |item| matches!(item, Item::Fn(FnDef { name, vis: Visibility::Pub, .. }) if name == "main"),
    )
}

struct Open {
    key: Key,
    cases: Vec<usize>,
    symbols: Symbols,
}

pub fn pack(cases: Vec<Case>, size: usize) -> Vec<Batch> {
    let mut groups: Vec<(Option<&'static str>, Vec<usize>)> = Vec::new();
    let mut open: Vec<(usize, Open)> = Vec::new();
    for (index, case) in cases.iter().enumerate() {
        let (key, symbols) = match classify(&case.program) {
            Ok(classified) => classified,
            Err(reason) => {
                groups.push((Some(reason), vec![index]));
                continue;
            }
        };
        let slot = open.iter_mut().find(|(_, batch)| {
            batch.key == key && batch.cases.len() < size && !batch.symbols.conflicts(&symbols)
        });
        match slot {
            Some((_, batch)) => {
                batch.cases.push(index);
                batch.symbols.extend(symbols);
            }
            None => {
                groups.push((None, Vec::new()));
                open.push((
                    groups.len() - 1,
                    Open {
                        key,
                        cases: vec![index],
                        symbols,
                    },
                ));
            }
        }
        open.retain(|(group, batch)| {
            if batch.cases.len() < size {
                return true;
            }
            groups[*group].1 = batch.cases.clone();
            false
        });
    }
    for (group, batch) in open {
        groups[group].1 = batch.cases;
    }
    let mut cases: Vec<Option<Case>> = cases.into_iter().map(Some).collect();
    groups
        .into_iter()
        .map(|(alone, indices)| {
            let members: Vec<Case> = indices
                .iter()
                .map(|&index| cases[index].take().expect("case packed twice"))
                .collect();
            emit(members, alone)
        })
        .collect()
}

fn emit(cases: Vec<Case>, alone: Option<&'static str>) -> Batch {
    let first = &cases[0].program;
    let mut packed = Program {
        runtime: first.runtime,
        no_unwind: first.no_unwind,
        no_builtins: first.no_builtins,
        stack_protector: first.stack_protector,
        stack_protector_guard: first.stack_protector_guard,
        sanitize: first.sanitize,
        reg_struct_return: first.reg_struct_return,
        regparm: first.regparm,
        long_double_flag: first.long_double_flag,
        neon_records: first.neon_records,
        linux: first.linux,
        ..Program::default()
    };
    let mut crate_attrs = BTreeSet::from([CrateAttr::NoMain]);
    let mut modules = Vec::new();
    for (index, case) in cases.iter().enumerate() {
        let mut items = Vec::new();
        for item in &case.program.items {
            match item {
                Item::CrateAttrs(attrs) => crate_attrs.extend(attrs.iter().cloned()),
                item => items.push(item.clone()),
            }
        }
        packed
            .macro_outcomes
            .extend(case.program.macro_outcomes.iter().cloned());
        modules.push(Item::InlineMod {
            vis: Visibility::Pub,
            name: format!("case_{index}").into(),
            items,
        });
    }
    packed
        .items
        .push(Item::CrateAttrs(crate_attrs.into_iter().collect()));
    packed.items.extend(modules);
    let units = [(String::new(), packed)];
    let rustflags = c2rust::project::rustflags::crate_codegen_rustflags(&units).unwrap_or_default();
    let [(_, packed)] = units;
    let mut source = packed.emit();
    let lines = case_lines(&source, cases.len());
    let dispatched = !cases.iter().any(|case| exports_main(&case.program));
    if dispatched {
        source.push_str(&dispatcher(
            &cases,
            packed.regparm > 0 && packed.runtime.has_std(),
        ));
    }
    Batch {
        cases,
        source,
        lines,
        rustflags,
        dispatched,
        alone,
    }
}

fn case_lines(source: &str, cases: usize) -> Vec<Range<usize>> {
    let mut starts = Vec::with_capacity(cases + 1);
    for (number, line) in source.lines().enumerate() {
        if line
            .strip_prefix("pub mod case_")
            .and_then(|rest| rest.strip_suffix(" {"))
            == Some(starts.len().to_string().as_str())
        {
            starts.push(number + 1);
        }
    }
    starts.push(source.lines().count() + 1);
    starts.windows(2).map(|pair| pair[0]..pair[1]).collect()
}

fn call_arm(index: usize, call: &Call) -> String {
    let arguments: Vec<String> = (0..call.arity)
        .map(|k| format!("input[{k}].parse().unwrap()"))
        .collect();
    let invoke = format!(
        "println!(\"{{:?}}\", unsafe {{ case_{index}::{}({}) }})",
        call.function,
        arguments.join(", ")
    );
    if call.arity == 0 {
        return format!("        {index} => {{ {invoke}; }}\n");
    }
    format!(
        "        {index} => {{
            for input in args.chunks_exact({arity}) {{
                {invoke};
            }}
        }}\n",
        arity = call.arity
    )
}

fn dispatcher(cases: &[Case], std_arguments: bool) -> String {
    let mut calls = String::new();
    let mut arms = String::new();
    for (index, case) in cases.iter().enumerate() {
        if let Some(call) = &case.call {
            calls.push_str(&call_arm(index, call));
            arms.push_str(&format!(
                "        {index} => {{ __slate_fuzz_call({index}, &args[1..]); 0 }}\n"
            ));
        } else if has_entry(&case.program) {
            arms.push_str(&format!(
                "        {index} => unsafe {{ case_{index}::main(argc - 1, argv.add(1), envp) }},\n"
            ));
        }
    }
    let selector = if calls.is_empty() {
        "unsafe { core::ffi::CStr::from_ptr(*argv.add(1)) }.to_str().ok()"
    } else {
        "args.first()"
    };
    let (multi, helpers) = if calls.is_empty() {
        (String::new(), String::new())
    } else {
        (
            "    let text;
    let args: Vec<&str> = if unsafe { core::ffi::CStr::from_ptr(*argv.add(1)) }.to_bytes() == b\"stdin\" {
        text = std::io::read_to_string(std::io::stdin()).unwrap();
        text.split_ascii_whitespace().collect()
    } else {
        (1..argc as usize)
            .map(|i| unsafe { core::ffi::CStr::from_ptr(*argv.add(i)) }.to_str().unwrap())
            .collect()
    };
    if args.first() == Some(&\"multi\") {
        let mut rest = &args[1..];
        while rest.len() >= 2 {
            let case: usize = rest[0].parse().unwrap();
            let count: usize = rest[1].parse().unwrap();
            println!(\"#{case}\");
            __slate_fuzz_call(case, &rest[2..2 + count]);
            rest = &rest[2 + count..];
        }
        return 0;
    }
"
            .to_string(),
            format!(
                "
fn __slate_fuzz_call(case: usize, args: &[&str]) {{
    match case {{
{calls}        _ => {{}}
    }}
}}
"
            ),
        )
    };
    let prologue = if std_arguments {
        "    let arguments: Vec<std::ffi::CString> = std::env::args_os()
        .map(|argument| std::ffi::CString::new(std::os::unix::ffi::OsStringExt::into_vec(argument)).unwrap())
        .collect();
    let mut pointers: Vec<*mut core::ffi::c_char> = arguments
        .iter()
        .map(|argument| argument.as_ptr().cast_mut())
        .chain(core::iter::once(core::ptr::null_mut()))
        .collect();
    let argc = arguments.len() as i32;
    let argv = pointers.as_mut_ptr();
    unsafe extern \"C\" {
        static mut environ: *mut *mut core::ffi::c_char;
    }
    let envp = unsafe { environ };
"
    } else {
        ""
    };
    format!(
        "
#[unsafe(no_mangle)]
unsafe extern \"C-unwind\" fn main(
    argc: i32,
    argv: *mut *mut core::ffi::c_char,
    envp: *mut *mut core::ffi::c_char,
) -> i32 {{
{prologue}    if argc < 2 {{
        return 99;
    }}
{multi}    let case: usize = {selector}
        .and_then(|case| case.parse().ok())
        .unwrap_or(usize::MAX);
    unsafe {{ *argv.add(1) = *argv }};
    match case {{
{arms}        _ => 99,
    }}
}}
{helpers}"
    )
}
