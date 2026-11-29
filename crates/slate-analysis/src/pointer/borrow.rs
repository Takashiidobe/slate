use super::flow::{Flow, capability};
use super::ownership::OwnershipFacts;
use super::summary::{NodeKind, Summaries};
use super::{OFFSET, Origin, Reason, WRITE};
use foldhash::HashSet;

pub(super) fn unproven(
    index: &Summaries,
    flow: &Flow,
    ownership: &OwnershipFacts,
    covered: &HashSet<(usize, usize)>,
) -> Vec<Option<Origin>> {
    let Summaries {
        functions: summaries,
        base,
        candidates,
        parameters,
        ..
    } = index;
    let owned = &ownership.nodes;
    let total = flow.node_count();
    let owned_classes: HashSet<u32> = owned.keys().map(|&node| flow.class_of(node)).collect();
    let class_borrow = |flags: u8| capability(flags, false, false).borrow();
    let mut unproven = vec![None; total];
    let mut mark = |class: u32, reason: Reason| {
        unproven[class as usize].get_or_insert(Origin::local(reason));
    };
    for class in flow.classes() {
        if owned_classes.contains(&class) {
            continue;
        }
        if class_borrow(flow.flags(class)).is_none() {
            mark(class, Reason::NoBorrow);
        }
    }
    for &parameter in flow.pinned() {
        mark(flow.class_of(parameter), Reason::LeakedAutomatic);
    }
    for (function, summary) in summaries.iter().enumerate() {
        let Some(summary) = summary else { continue };
        let offset = base[function];
        if candidates[function] && !index.path_callable[function] {
            for &parameter in parameters[function].values() {
                let class = flow.class_of(parameter);
                if flow.flags(class) & OFFSET != 0 {
                    mark(class, Reason::NotPathCallable);
                }
            }
        }
        if let Some(node) = summary.returned
            && flow.raw(offset + node)
        {
            mark(flow.class_of(offset + node), Reason::RawReturn);
        }
        for site in &summary.calls {
            let callee = site.callee.0 as usize;
            if !candidates[callee] || index.external[callee] {
                continue;
            }
            for (index, &parameter) in &parameters[callee] {
                let class = flow.class_of(parameter);
                if site.pinned && flow.flags(class) & OFFSET != 0 {
                    mark(class, Reason::MacroCallSite);
                } else if covered.contains(&(callee, *index)) {
                    continue;
                } else if site.unproven.contains(index) {
                    mark(class, Reason::UnprovenArgument);
                } else if site.parts.contains(index) && flow.flags(class) & OFFSET != 0 {
                    mark(class, Reason::PartOffset);
                } else if site.read_only.contains(index) && flow.flags(class) & WRITE != 0 {
                    mark(class, Reason::UnprovenArgument);
                }
            }
            for &(index, node) in &site.arguments {
                if covered.contains(&(callee, index)) {
                    continue;
                }
                let global = offset + node;
                let item = &summary.nodes[node as usize];
                let class = flow.class_of(global);
                let Some(&parameter) = parameters[callee].get(&index) else {
                    continue;
                };
                let target = flow.class_of(parameter);
                let lowered_raw = if owned.contains_key(&global) {
                    site.parts.contains(&index)
                } else {
                    flow.raw(global)
                        || item.opaque_pointee
                        || matches!(item.kind, NodeKind::Temporary | NodeKind::Return)
                        || (item.kind == NodeKind::Local
                            && class_borrow(flow.flags(class)).is_none_or(|borrow| borrow.mutable))
                        || (flow.flags(target) & OFFSET != 0
                            && flow.borrow(global, item.byte_elements).is_none())
                };
                if lowered_raw {
                    mark(target, Reason::RawArgument);
                }
            }
        }
    }

    flow.propagate_unproven(covered, &index.external, &mut unproven);
    unproven
}
