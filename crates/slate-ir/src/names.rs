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
