use super::{AllocId, HashMap, Site, Stop, UbKind, unsupported};

#[derive(Debug, Clone, Copy, Default)]
struct Accesses {
    reads: u64,
    writes: u64,
    atomic_reads: u64,
    atomic_writes: u64,
}

/// The bytes that each thread of a team used since the last barrier.
#[derive(Debug, Clone, Default)]
pub(super) struct Races {
    thread: usize,
    atomic: Option<(AllocId, u64)>,
    synchronized: bool,
    bytes: HashMap<(AllocId, u64), Accesses>,
}

impl Races {
    pub(super) fn switch_to(&mut self, thread: usize) {
        self.thread = thread;
        self.atomic = None;
    }

    pub(super) fn barrier(&mut self) {
        self.bytes.clear();
        self.synchronized = false;
        self.atomic = None;
    }

    pub(super) fn start_atomic(&mut self, place: Option<(AllocId, u64)>, synchronizes: bool) {
        self.atomic = place;
        self.synchronized |= synchronizes;
    }

    pub(super) fn access(
        &mut self,
        alloc: AllocId,
        offset: u64,
        size: u64,
        write: bool,
        at: &Site,
    ) -> Result<(), Stop> {
        let me = 1u64 << self.thread;
        let atomic = self.atomic == Some((alloc, offset));
        for byte in offset..offset.saturating_add(size) {
            let seen = self.bytes.entry((alloc, byte)).or_default();
            let mut conflicts = seen.writes;
            if write {
                conflicts |= seen.reads;
            }
            if !atomic {
                conflicts |= seen.atomic_writes;
                if write {
                    conflicts |= seen.atomic_reads;
                }
            }
            if conflicts & !me != 0 {
                if self.synchronized {
                    return unsupported("data race check across atomic synchronization");
                }
                return Err(Stop::Ub {
                    kind: UbKind::DataRace,
                    at: at.clone(),
                });
            }
            *match (atomic, write) {
                (false, false) => &mut seen.reads,
                (false, true) => &mut seen.writes,
                (true, false) => &mut seen.atomic_reads,
                (true, true) => &mut seen.atomic_writes,
            } |= me;
        }
        Ok(())
    }
}
