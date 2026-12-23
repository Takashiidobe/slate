use super::{AllocId, ResolvedPlace, Site, Stop, UbKind};
use slate_ir::ast::{Loc, Sequencing, Span};
use std::collections::HashMap;

#[derive(Clone, Copy, PartialEq, Eq)]
enum Location {
    Slot(usize),
    Memory {
        alloc: AllocId,
        start: u128,
        end: u128,
    },
}

impl Location {
    fn overlaps(self, other: Self) -> bool {
        match (self, other) {
            (Self::Slot(a), Self::Slot(b)) => a == b,
            (
                Self::Memory {
                    alloc: a,
                    start,
                    end,
                },
                Self::Memory {
                    alloc: b,
                    start: other_start,
                    end: other_end,
                },
            ) => a == b && start < other_end && other_start < end,
            _ => false,
        }
    }
}

#[derive(Clone, Copy, PartialEq, Eq)]
struct Access {
    operand: usize,
    location: Location,
    write: bool,
    pending: bool,
}

#[derive(Default)]
pub(super) struct SequencingState {
    active: Vec<Sequencing>,
    accesses: HashMap<u32, Vec<Access>>,
}

impl SequencingState {
    pub(super) fn reset(&mut self) {
        self.active.clear();
        self.accesses.clear();
    }

    pub(super) fn enter<T>(&mut self, span: &Span<T>) -> usize {
        let saved = self.active.len();
        if let Some(markers) = &span.sequencing {
            for marker in markers.iter() {
                match *marker {
                    Sequencing::Begin(group) => self.accesses.entry(group).or_default().clear(),
                    Sequencing::BuiltinCall => {}
                    Sequencing::Operand { .. }
                    | Sequencing::AssignmentStore(_)
                    | Sequencing::CompletedBeforeResult(_) => self.active.push(*marker),
                }
            }
        }
        saved
    }

    pub(super) fn depth(&self) -> usize {
        self.active.len()
    }

    pub(super) fn leave(&mut self, saved: usize) {
        self.active.truncate(saved);
    }

    pub(super) fn slot(&mut self, slot: usize, write: bool, loc: Loc) -> Result<(), Stop> {
        self.access(Location::Slot(slot), write, Some(loc))
    }

    pub(super) fn memory(
        &mut self,
        place: &ResolvedPlace,
        write: bool,
        at: &Site,
    ) -> Result<(), Stop> {
        if self.active.is_empty() {
            return Ok(());
        }
        let mut record = |alloc, start, size| {
            if size == 0 {
                return Ok(());
            }
            self.access(
                Location::Memory {
                    alloc,
                    start,
                    end: start + size,
                },
                write,
                at.loc,
            )
        };
        match *place {
            ResolvedPlace::Memory {
                alloc,
                offset,
                size,
            }
            | ResolvedPlace::Reversed {
                alloc,
                offset,
                size,
                ..
            } => record(alloc, u128::from(offset) * 8, u128::from(size) * 8),
            ResolvedPlace::BitField {
                alloc,
                unit_offset,
                bit_offset,
                width,
                ..
            } => record(
                alloc,
                u128::from(unit_offset) * 8 + u128::from(bit_offset),
                u128::from(width),
            ),
            ResolvedPlace::Swizzle {
                alloc,
                ref offsets,
                lane_size,
                ..
            } => {
                for &offset in offsets {
                    record(alloc, u128::from(offset) * 8, lane_size as u128 * 8)?;
                }
                Ok(())
            }
            ResolvedPlace::Function(_) => Ok(()),
        }
    }

    fn access(&mut self, location: Location, write: bool, loc: Option<Loc>) -> Result<(), Stop> {
        for marker in &self.active {
            let (group, operand) = match *marker {
                Sequencing::Operand { group, index } => (group, Some(index)),
                Sequencing::AssignmentStore(group) => {
                    let in_operand = self.active.iter().any(
                        |other| matches!(*other, Sequencing::Operand { group: g, .. } if g == group),
                    );
                    if in_operand {
                        continue;
                    }
                    (group, (!write).then_some(0))
                }
                Sequencing::Begin(_)
                | Sequencing::CompletedBeforeResult(_)
                | Sequencing::BuiltinCall => continue,
            };
            let Some(accesses) = self.accesses.get_mut(&group) else {
                continue;
            };
            if accesses.iter().any(|prior| {
                location.overlaps(prior.location)
                    && match operand {
                        Some(operand) => operand != prior.operand && (write || prior.write),
                        None => prior.pending,
                    }
            }) {
                return Err(Stop::Ub {
                    kind: UbKind::UnsequencedAccess,
                    at: Site {
                        op: "expression".into(),
                        loc,
                    },
                });
            }
            let Some(operand) = operand else {
                continue;
            };
            let access = Access {
                operand,
                location,
                write,
                pending: write
                    && !self
                        .active
                        .contains(&Sequencing::CompletedBeforeResult(group)),
            };
            if !accesses.contains(&access) {
                accesses.push(access);
            }
        }
        Ok(())
    }
}
