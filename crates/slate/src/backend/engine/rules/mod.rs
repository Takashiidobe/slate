mod branch_init;
mod mutation;
mod slot_promote;
pub(super) mod walk;

use super::NodeRule;

pub(super) fn registry() -> Vec<Box<dyn NodeRule>> {
    vec![
        Box::new(slot_promote::SlotPromote) as Box<dyn NodeRule>,
        Box::new(slot_promote::DeclSink),
        Box::new(branch_init::BranchInitFold),
    ]
}
