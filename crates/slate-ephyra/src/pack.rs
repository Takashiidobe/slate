use c2rust::backend::rust_ast::{
    Attr, CrateAttr, ExternDecl, FnDef, Item, Program, Runtime, Visibility,
};
use std::collections::BTreeSet;

pub struct Case {
    pub name: String,
    pub program: Program,
}

pub struct Batch {
    pub names: Vec<String>,
    pub source: String,
    pub alone: Option<&'static str>,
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
        linux: first.linux,
        ..Program::default()
    };
    let mut crate_attrs = BTreeSet::from([CrateAttr::NoMain]);
    let mut modules = Vec::new();
    let mut entries = Vec::new();
    let mut names = Vec::new();
    for (index, case) in cases.into_iter().enumerate() {
        if has_entry(&case.program) {
            entries.push(index);
        }
        let mut items = Vec::new();
        for item in case.program.items {
            match item {
                Item::CrateAttrs(attrs) => crate_attrs.extend(attrs),
                item => items.push(item),
            }
        }
        packed.macro_outcomes.extend(case.program.macro_outcomes);
        modules.push(Item::InlineMod {
            vis: Visibility::Pub,
            name: format!("case_{index}").into(),
            items,
        });
        names.push(case.name);
    }
    packed
        .items
        .push(Item::CrateAttrs(crate_attrs.into_iter().collect()));
    packed.items.extend(modules);
    let mut source = packed.emit();
    source.push_str(&dispatcher(&entries));
    Batch {
        names,
        source,
        alone,
    }
}

fn dispatcher(entries: &[usize]) -> String {
    let arms: String = entries
        .iter()
        .map(|index| {
            format!(
                "        {index} => unsafe {{ case_{index}::main(argc - 1, argv.add(1), envp) }},\n"
            )
        })
        .collect();
    format!(
        "
#[unsafe(no_mangle)]
unsafe extern \"C-unwind\" fn main(
    argc: i32,
    argv: *mut *mut core::ffi::c_char,
    envp: *mut *mut core::ffi::c_char,
) -> i32 {{
    if argc < 2 {{
        return 99;
    }}
    let case: usize = unsafe {{ core::ffi::CStr::from_ptr(*argv.add(1)) }}
        .to_str()
        .ok()
        .and_then(|case| case.parse().ok())
        .unwrap_or(usize::MAX);
    unsafe {{ *argv.add(1) = *argv }};
    match case {{
{arms}        _ => 99,
    }}
}}
"
    )
}
