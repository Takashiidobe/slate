use crate::ast::NodeId;

#[derive(Clone, Copy, PartialEq, Eq)]
pub(super) struct SehScope {
    pub(super) node: NodeId,
    pub(super) handler: bool,
    pub(super) finally: bool,
    pub(super) openmp: bool,
    pub(super) defer: bool,
}

impl SehScope {
    pub(super) fn openmp(node: NodeId) -> Self {
        Self {
            node,
            handler: false,
            finally: false,
            openmp: true,
            defer: false,
        }
    }

    pub(super) fn defer(node: NodeId) -> Self {
        Self {
            node,
            handler: false,
            finally: false,
            openmp: false,
            defer: true,
        }
    }
}
