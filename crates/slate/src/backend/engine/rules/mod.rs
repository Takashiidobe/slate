mod array_iter;
mod branch_init;
mod effects;
mod for_range;
mod mutation;
mod singleton_scopes;
mod slot_promote;
pub(super) mod walk;

use super::NodeRule;

pub(super) fn control_flow_registry() -> Vec<Box<dyn NodeRule>> {
    vec![
        Box::new(singleton_scopes::ScopeFlatten),
        Box::new(for_range::ForRangeRecover),
    ]
}

pub(super) fn registry() -> Vec<Box<dyn NodeRule>> {
    let mut rules = control_flow_registry();
    rules.extend(vec![
        Box::new(slot_promote::SlotPromote) as Box<dyn NodeRule>,
        Box::new(slot_promote::DeclSink),
        Box::new(branch_init::BranchInitFold),
        Box::new(array_iter::ForArrayIterRecover),
    ]);
    rules
}

pub(super) fn unsafe_registry() -> Vec<Box<dyn NodeRule>> {
    vec![Box::new(singleton_scopes::ScopeFlatten)]
}
