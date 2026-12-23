mod arith;
mod c;
mod constant;
mod function;
mod harness;
mod print;
mod types;
mod value;

use crate::interp::Scalar;
use c::{CType, Item, Section, Signature, Stmt};
use constant::LiftedGlobal;
use function::Lowerer;
use harness::Helper;
use slate_ir::{BindingId, Function, Global, Module, Parameters, TypeId};
use std::collections::{HashMap, HashSet};
use types::Record;

pub use constant::global_name;

type Lift<T> = Result<T, String>;

pub struct Entry {
    pub function: String,
    pub arguments: Vec<Scalar>,
}

struct Dependencies {
    callees: HashSet<BindingId>,
    used: HashSet<BindingId>,
    records: HashMap<TypeId, Record>,
}

impl Dependencies {
    fn of(lowerer: Lowerer) -> Self {
        Dependencies {
            callees: lowerer.callees,
            used: lowerer.used,
            records: lowerer.types.records,
        }
    }
}

struct LiftedFunction<'m> {
    function: &'m Function,
    signature: Signature,
    body: Vec<Stmt>,
    label_values: bool,
    dependencies: Dependencies,
}

struct LoweredGlobal {
    object: LiftedGlobal,
    dependencies: Dependencies,
}

fn sorted(ids: &HashSet<BindingId>) -> Vec<BindingId> {
    let mut ids: Vec<BindingId> = ids.iter().copied().collect();
    ids.sort_by_key(|id| id.0);
    ids
}

struct Program<'m> {
    module: &'m Module,
    globals: HashMap<BindingId, &'m Global>,
    functions: Vec<LiftedFunction<'m>>,
    objects: HashMap<BindingId, LoweredGlobal>,
    failed: HashMap<BindingId, String>,
    skipped: Vec<(String, String)>,
}

impl<'m> Program<'m> {
    fn missing(&self, dependencies: &Dependencies) -> Option<String> {
        if let Some(id) = sorted(&dependencies.used)
            .into_iter()
            .find(|id| !self.objects.contains_key(id))
        {
            let reason = self.failed.get(&id).map_or("not lifted", String::as_str);
            return Some(format!(
                "global {}: {reason}",
                self.globals[&id].variable.name
            ));
        }
        let present: HashSet<BindingId> = self.functions.iter().map(|f| f.function.id).collect();
        (!dependencies.callees.is_subset(&present))
            .then(|| "calls a function that is not lifted".to_owned())
    }

    fn prune(&mut self) {
        loop {
            let broken_global = sorted(&self.objects.keys().copied().collect())
                .into_iter()
                .find_map(|id| {
                    self.missing(&self.objects[&id].dependencies)
                        .map(|reason| (id, reason))
                });
            if let Some((id, reason)) = broken_global {
                self.objects.remove(&id);
                self.failed.insert(id, reason);
                continue;
            }
            let broken_function =
                self.functions.iter().enumerate().find_map(|(index, f)| {
                    self.missing(&f.dependencies).map(|reason| (index, reason))
                });
            let Some((index, reason)) = broken_function else {
                return;
            };
            let function = self.functions.remove(index).function;
            self.skipped.push((function.name.clone(), reason));
        }
    }

    fn emitted(&self) -> Vec<&'m Global> {
        self.module
            .globals
            .iter()
            .map(|global| &global.value)
            .filter(|global| self.objects.contains_key(&global.variable.id))
            .collect()
    }

    fn records(&self) -> Lift<[Section; 3]> {
        let mut records: HashMap<TypeId, &Record> = HashMap::new();
        let all = self
            .functions
            .iter()
            .map(|f| &f.dependencies)
            .chain(self.objects.values().map(|g| &g.dependencies));
        for dependencies in all {
            records.extend(
                dependencies
                    .records
                    .iter()
                    .map(|(id, record)| (*id, record)),
            );
        }
        if records.is_empty() {
            return Ok(Default::default());
        }
        let mut ids: Vec<TypeId> = records.keys().copied().collect();
        ids.sort_by_key(|id| id.0);
        let declarations: Section = ids
            .iter()
            .map(|id| Item::RecordDeclaration(records[id].tag.clone()))
            .collect();
        let triple = &self.module.target.triple;
        let guard = vec![Item::Guard {
            condition: format!("!defined({})", types::arch_macro(triple)?),
            message: format!("lifted C targets {triple}"),
        }];
        let mut done = HashSet::new();
        let mut order = Vec::new();
        for id in ids {
            types::record_order(self.module, id, &mut done, &mut order);
        }
        let definitions = order
            .iter()
            .filter_map(|id| records.get(id))
            .flat_map(|record| record.items.iter().cloned())
            .collect();
        Ok([guard, declarations, definitions])
    }
}

fn entry_calls(
    module: &Module,
    lifted: &[LiftedFunction],
    entries: Option<&[Entry]>,
    resets: bool,
    skipped: &mut Vec<(String, String)>,
) -> (Vec<Stmt>, Vec<Helper>) {
    let calls: Vec<(&Function, Lift<c::Expr>, bool)> = match entries {
        Some(entries) => entries
            .iter()
            .filter_map(|entry| {
                let function = lifted
                    .iter()
                    .find(|f| f.function.name == entry.function)?
                    .function;
                let arguments = entry
                    .arguments
                    .iter()
                    .map(types::scalar_literal)
                    .collect::<Lift<Vec<_>>>();
                let call = arguments.map(|arguments| c::Expr::call(&function.name, arguments));
                Some((function, call, false))
            })
            .collect(),
        None => lifted
            .iter()
            .map(|f| f.function)
            .filter(|function| {
                matches!(&function.parameters, Parameters::Prototype { fixed, .. } if fixed.is_empty())
            })
            .map(|function| (function, Ok(c::Expr::call(&function.name, Vec::new())), true))
            .collect(),
    };
    let mut statements = Vec::new();
    let mut helpers = Vec::new();
    for (function, call, selectable) in calls {
        let printed = call.and_then(|call| harness::print_result(module, function, call));
        let (mut body, helper) = match printed {
            Ok(printed) => printed,
            Err(reason) => {
                skipped.push((function.name.clone(), reason));
                continue;
            }
        };
        if let Some(helper) = helper
            && !helpers.contains(&helper)
        {
            helpers.push(helper);
        }
        if resets {
            body.insert(0, Stmt::call("slate_lift_reset", Vec::new()));
        }
        if selectable {
            statements.push(harness::selected(&function.name, body));
        } else {
            statements.extend(body);
        }
    }
    helpers.sort_by_key(|helper| *helper == Helper::Float);
    (statements, helpers)
}

fn max_bitint(sections: &[Section]) -> u32 {
    let mut width = 0;
    for item in sections.iter().flatten() {
        item.visit_types(&mut |ty| {
            if let CType::BitInt { width: w, .. } = ty {
                width = width.max(*w);
            }
        });
    }
    width
}

pub fn lift(module: &Module, entries: Option<&[Entry]>) -> String {
    let functions: HashMap<BindingId, &Function> = module
        .functions
        .iter()
        .map(|function| (function.value.id, &function.value))
        .collect();
    let globals: HashMap<BindingId, &Global> = module
        .globals
        .iter()
        .map(|global| (global.value.variable.id, &global.value))
        .collect();
    let mut program = Program {
        module,
        globals: globals.clone(),
        functions: Vec::new(),
        objects: HashMap::new(),
        failed: HashMap::new(),
        skipped: Vec::new(),
    };
    for function in module.functions.iter().map(|function| &function.value) {
        if function.body.is_none() {
            continue;
        }
        let mut lowerer = Lowerer::new(module, &functions, &globals);
        match lowerer.function(function) {
            Ok((signature, body)) => program.functions.push(LiftedFunction {
                function,
                signature,
                body,
                label_values: lowerer.label_values,
                dependencies: Dependencies::of(lowerer),
            }),
            Err(reason) => program.skipped.push((function.name.clone(), reason)),
        }
    }
    for global in module.globals.iter().map(|global| &global.value) {
        let mut lowerer = Lowerer::new(module, &functions, &globals);
        match lowerer.global_object(global) {
            Ok(object) => {
                let dependencies = Dependencies::of(lowerer);
                program.objects.insert(
                    global.variable.id,
                    LoweredGlobal {
                        object,
                        dependencies,
                    },
                );
            }
            Err(reason) => {
                program.failed.insert(global.variable.id, reason);
            }
        }
    }
    program.prune();
    for global in module.globals.iter().map(|global| &global.value) {
        if let Some(reason) = program.failed.get(&global.variable.id)
            && global.definition
        {
            program
                .skipped
                .push((format!("global {}", global.variable.name), reason.clone()));
        }
    }
    let emitted: Vec<&LiftedGlobal> = program
        .emitted()
        .iter()
        .map(|global| &program.objects[&global.variable.id].object)
        .collect();
    let resets: Vec<Stmt> = emitted
        .iter()
        .filter_map(|global| global.pristine.as_ref().map(|(_, reset)| reset.clone()))
        .collect();
    let mut skipped = std::mem::take(&mut program.skipped);
    let (calls, helpers) = entry_calls(
        module,
        &program.functions,
        entries,
        !resets.is_empty(),
        &mut skipped,
    );
    let [record_guard, record_declarations, record_definitions] =
        program.records().unwrap_or_else(|reason| {
            [
                vec![Item::Guard {
                    condition: "1".to_owned(),
                    message: format!("lifted C: {reason}"),
                }],
                Vec::new(),
                Vec::new(),
            ]
        });
    let mut sections: Vec<Section> = vec![
        vec![
            Item::Include("stdint.h"),
            Item::Include("stdio.h"),
            Item::Include("string.h"),
            Item::Pragma("STDC FP_CONTRACT OFF"),
        ],
        skipped
            .iter()
            .map(|(name, reason)| Item::Comment(format!("@{name}: not lifted: {reason}")))
            .collect(),
        record_guard,
        record_declarations,
        record_definitions,
        program
            .functions
            .iter()
            .map(|f| Item::Function(f.signature.clone(), None))
            .collect(),
        emitted
            .iter()
            .map(|global| Item::Variable(global.declaration.clone()))
            .collect(),
        emitted
            .iter()
            .flat_map(|global| {
                let twin = global.pristine.iter().map(|(twin, _)| twin.clone());
                std::iter::once(global.definition.clone())
                    .chain(twin)
                    .map(Item::Variable)
            })
            .collect(),
    ];
    if !resets.is_empty() {
        sections.push(vec![harness::reset(resets)]);
    }
    sections.push(
        program
            .functions
            .iter()
            .map(|f| Item::Function(f.signature.clone(), Some(f.body.clone())))
            .collect(),
    );
    sections.push(helpers.into_iter().map(Helper::item).collect());
    sections.push(vec![harness::main(calls)]);
    let mut guards = Vec::new();
    let width = max_bitint(&sections);
    if width > 128 {
        guards.push(Item::Guard {
            condition: format!("!defined(__BITINT_MAXWIDTH__) || __BITINT_MAXWIDTH__ < {width}"),
            message: format!("lifted C requires _BitInt({width}) support"),
        });
    }
    if program.functions.iter().any(|f| f.label_values) {
        guards.push(Item::Guard {
            condition: "!defined(__GNUC__) && !defined(__clang__)".to_owned(),
            message: "lifted C requires GNU labels as values support".to_owned(),
        });
    }
    sections.insert(0, guards);
    print::print(&sections)
}
