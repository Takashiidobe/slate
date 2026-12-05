use crate::ast::Span;
use std::fmt;

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub struct BindingId(pub u32);

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum BindingKind {
    Object,
    Function,
    Parameter,
    Typedef,
    Enumerator,
    Tag,
    Label,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct Binding {
    pub id: BindingId,
    pub kind: BindingKind,
    pub name: String,
    pub display_name: String,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct Reference {
    pub binding: BindingId,
    pub kind: BindingKind,
    pub name: String,
    pub display_name: String,
}

#[derive(Debug, Clone, Default)]
pub struct NameResolution {
    pub bindings: Vec<Span<Binding>>,
    pub references: Vec<Span<Reference>>,
    pub label_definitions: foldhash::HashMap<crate::ast::NodeId, BindingId>,
    pub declarations: foldhash::HashMap<crate::ast::NodeId, BindingId>,
    pub tags: foldhash::HashMap<crate::ast::TagId, BindingId>,
    pub implicit_functions: foldhash::HashSet<BindingId>,
    pub ms_asm_members: foldhash::HashMap<crate::ast::NodeId, BindingId>,
    pub overload_sets: foldhash::HashMap<BindingId, Vec<BindingId>>,
    pub passes_object_size: foldhash::HashSet<BindingId>,
    pub builtin_typedefs: foldhash::HashMap<String, BindingId>,
    pub openmp_outer_references: foldhash::HashMap<crate::ast::NodeId, Vec<Span<BindingId>>>,
    pub openmp_iteration_copies: foldhash::HashMap<BindingId, BindingId>,
    pub block_ranges: foldhash::HashMap<crate::ast::NodeId, std::ops::Range<u32>>,
    pub nested_function_ranges: foldhash::HashMap<crate::ast::NodeId, std::ops::Range<u32>>,
    pub discarded_asserts: foldhash::HashMap<crate::ast::NodeId, crate::ast::DiscardedAssert>,
    pub library_calls: foldhash::HashMap<crate::ast::NodeId, BindingId>,
}

impl fmt::Display for NameResolution {
    fn fmt(&self, formatter: &mut fmt::Formatter<'_>) -> fmt::Result {
        for binding in &self.bindings {
            writeln!(
                formatter,
                "bind {} {} = %{}",
                kind_name(binding.kind),
                binding.display_name,
                binding.value.id.0
            )?;
        }
        for reference in &self.references {
            writeln!(
                formatter,
                "ref {} {} -> %{}",
                kind_name(reference.kind),
                reference.display_name,
                reference.binding.0
            )?;
        }
        Ok(())
    }
}

fn kind_name(kind: BindingKind) -> &'static str {
    match kind {
        BindingKind::Object => "object",
        BindingKind::Function => "function",
        BindingKind::Parameter => "parameter",
        BindingKind::Typedef => "typedef",
        BindingKind::Enumerator => "enumerator",
        BindingKind::Tag => "tag",
        BindingKind::Label => "label",
    }
}
