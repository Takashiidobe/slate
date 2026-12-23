use custom_debug::Debug as CustomDebug;
use std::cell::Cell;
use std::sync::Arc;
use std::sync::atomic::{AtomicU32, Ordering};

static NEXT_NODE_ID: AtomicU32 = AtomicU32::new(0);

thread_local! {
    static SHOW_NODE_IDS: Cell<bool> = const { Cell::new(false) };
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum OmpScheduleKind {
    Static,
    Dynamic,
    Guided,
    Auto,
    Runtime,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum OmpScheduleModifier {
    Monotonic,
    Nonmonotonic,
}

impl OmpScheduleKind {
    pub fn spelling(self) -> &'static str {
        match self {
            Self::Static => "static",
            Self::Dynamic => "dynamic",
            Self::Guided => "guided",
            Self::Auto => "auto",
            Self::Runtime => "runtime",
        }
    }
}

impl OmpScheduleModifier {
    pub fn spelling(self) -> &'static str {
        match self {
            Self::Monotonic => "monotonic",
            Self::Nonmonotonic => "nonmonotonic",
        }
    }
}

#[derive(Default, Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub struct FileId(pub u32);

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub struct Loc {
    pub file: FileId,
    pub offset: usize,
    pub length: usize,
}

impl Loc {
    pub fn new(file: FileId, offset: usize, length: usize) -> Self {
        Self {
            file,
            offset,
            length,
        }
    }

    pub fn end(self) -> usize {
        self.offset.saturating_add(self.length)
    }

    pub fn contains(self, other: Self) -> bool {
        self.file == other.file && self.offset <= other.offset && other.end() <= self.end()
    }

    pub fn through(self, end: Self) -> Self {
        if self.file != end.file {
            return self;
        }
        let end_offset = end.offset.saturating_add(end.length);
        Self::new(
            self.file,
            self.offset.min(end.offset),
            end_offset.saturating_sub(self.offset.min(end.offset)),
        )
    }
}

#[derive(Default, Debug, Clone, Copy, PartialEq, Eq, Hash, PartialOrd, Ord)]
pub struct NodeId(pub u32);

impl NodeId {
    pub fn next() -> Self {
        Self(NEXT_NODE_ID.fetch_add(1, Ordering::Relaxed))
    }
}

#[derive(Clone, Copy, PartialEq, Eq, Hash)]
pub enum Sequencing {
    Begin(u32),
    Operand { group: u32, index: usize },
    AssignmentStore(u32),
    CompletedBeforeResult(u32),
    BuiltinCall,
}

impl std::fmt::Display for Sequencing {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        match self {
            Self::Begin(group) => write!(f, "begin#{group}"),
            Self::Operand { group, index } => write!(f, "operand#{group}.{index}"),
            Self::AssignmentStore(group) => write!(f, "store#{group}"),
            Self::CompletedBeforeResult(group) => write!(f, "completed#{group}"),
            Self::BuiltinCall => f.write_str("call"),
        }
    }
}

#[derive(Debug, thiserror::Error)]
#[error("unknown sequencing marker `{0}`")]
pub struct UnknownSequencing(String);

impl std::str::FromStr for Sequencing {
    type Err = UnknownSequencing;

    fn from_str(text: &str) -> Result<Self, Self::Err> {
        let parse = || {
            if text == "call" {
                return Some(Self::BuiltinCall);
            }
            let (kind, group) = text.split_once('#')?;
            if kind == "operand" {
                let (group, index) = group.split_once('.')?;
                return Some(Self::Operand {
                    group: group.parse().ok()?,
                    index: index.parse().ok()?,
                });
            }
            let group = group.parse().ok()?;
            match kind {
                "begin" => Some(Self::Begin(group)),
                "store" => Some(Self::AssignmentStore(group)),
                "completed" => Some(Self::CompletedBeforeResult(group)),
                _ => None,
            }
        };
        parse().ok_or_else(|| UnknownSequencing(text.to_owned()))
    }
}

#[derive(Clone, PartialEq, Eq)]
pub struct Span<T> {
    pub id: NodeId,
    pub value: T,
    pub spelling: Loc,
    pub expansion: Loc,
    pub provenance: Provenance,
    pub macro_origin: Option<Arc<MacroOrigin>>,
    pub macro_nesting: Option<Arc<MacroNesting>>,
    pub sequencing: Option<Arc<Vec<Sequencing>>>,
    pub leading_space: bool,
    pub digraph: bool,
}

impl<T: std::hash::Hash> std::hash::Hash for Span<T> {
    fn hash<H: std::hash::Hasher>(&self, state: &mut H) {
        self.value.hash(state);
        self.spelling.hash(state);
        self.expansion.hash(state);
        self.provenance.hash(state);
        self.macro_origin.hash(state);
        self.macro_nesting.hash(state);
        self.sequencing.hash(state);
        self.leading_space.hash(state);
        self.digraph.hash(state);
    }
}

impl<T: std::fmt::Debug> std::fmt::Debug for Span<T> {
    fn fmt(&self, formatter: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        if SHOW_NODE_IDS.with(Cell::get) {
            write!(formatter, "#{} ", self.id.0)?;
        }
        if self.provenance.system_header_is_none() {
            self.value.fmt(formatter)
        } else {
            formatter
                .debug_struct("Spanned")
                .field("value", &self.value)
                .field("provenance", &self.provenance)
                .finish()
        }
    }
}

impl<T> Span<T> {
    pub fn new(value: T, spelling: Loc, expansion: Loc) -> Self {
        Self {
            id: NodeId::next(),
            value,
            spelling,
            expansion,
            provenance: Provenance::default(),
            macro_origin: None,
            macro_nesting: None,
            sequencing: None,
            leading_space: false,
            digraph: false,
        }
    }

    pub fn rehomed(&self, file: FileId) -> Self
    where
        T: Clone,
    {
        let mut span = self.clone();
        span.id = NodeId::next();
        span.spelling.file = file;
        span.expansion.file = file;
        span
    }

    pub fn with_leading_space(mut self, leading_space: bool) -> Self {
        self.leading_space = leading_space;
        self
    }

    pub fn with_macro_origin(mut self, macro_origin: Option<Arc<MacroOrigin>>) -> Self {
        self.macro_origin = macro_origin;
        self
    }

    pub fn with_macro_nesting(mut self, macro_nesting: Option<Arc<MacroNesting>>) -> Self {
        self.macro_nesting = macro_nesting;
        self
    }

    pub fn with_provenance(mut self, provenance: Provenance) -> Self {
        self.provenance = provenance;
        self
    }
}

impl<T> std::ops::Deref for Span<T> {
    type Target = T;

    fn deref(&self) -> &Self::Target {
        &self.value
    }
}

impl<T: std::fmt::Display> std::fmt::Display for Span<T> {
    fn fmt(&self, formatter: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        self.value.fmt(formatter)
    }
}

impl<T> Span<T> {
    pub fn erased(&self) -> Span<()> {
        Span {
            id: self.id,
            value: (),
            spelling: self.spelling,
            expansion: self.expansion,
            provenance: self.provenance,
            macro_origin: self.macro_origin.clone(),
            macro_nesting: self.macro_nesting.clone(),
            sequencing: self.sequencing.clone(),
            leading_space: self.leading_space,
            digraph: self.digraph,
        }
    }

    pub fn with_value<U>(self, value: U) -> Span<U> {
        Span {
            id: self.id,
            value,
            spelling: self.spelling,
            expansion: self.expansion,
            provenance: self.provenance,
            macro_origin: self.macro_origin,
            macro_nesting: self.macro_nesting,
            sequencing: self.sequencing,
            leading_space: self.leading_space,
            digraph: self.digraph,
        }
    }

    pub fn derive<U>(&self, value: U) -> Span<U> {
        Span {
            id: NodeId::next(),
            value,
            spelling: self.spelling,
            expansion: self.expansion,
            provenance: self.provenance,
            macro_origin: self.macro_origin.clone(),
            macro_nesting: self.macro_nesting.clone(),
            sequencing: None,
            leading_space: self.leading_space,
            digraph: self.digraph,
        }
    }

    pub fn map<U>(self, f: impl FnOnce(T) -> U) -> Span<U> {
        Span {
            id: self.id,
            value: f(self.value),
            spelling: self.spelling,
            expansion: self.expansion,
            provenance: self.provenance,
            macro_origin: self.macro_origin,
            macro_nesting: self.macro_nesting,
            sequencing: self.sequencing,
            leading_space: self.leading_space,
            digraph: self.digraph,
        }
    }

    pub fn cover<U>(value: T, spans: &[Span<U>]) -> Self {
        let Some(first) = spans.first() else {
            let loc = Loc::new(FileId(0), 0, 0);
            return Self::new(value, loc, loc);
        };
        let same_origin = spans
            .iter()
            .all(|span| span.macro_origin == first.macro_origin);
        Self::cover_runs(value, spans, same_origin)
    }

    fn cover_runs<U>(value: T, spans: &[Span<U>], same_origin: bool) -> Self {
        let (Some(first), Some(last)) = (spans.first(), spans.last()) else {
            let loc = Loc::new(FileId(0), 0, 0);
            return Self::new(value, loc, loc);
        };
        Self::new(
            value,
            first.spelling.through(last.spelling),
            if same_origin {
                first.expansion.through(last.expansion)
            } else {
                mixed_expansion(spans)
            },
        )
        .with_macro_origin(same_origin.then(|| first.macro_origin.clone()).flatten())
        .with_macro_nesting(shared_nesting(spans))
        .with_provenance(first.provenance)
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub struct MacroDefinitionId(pub u32);

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub struct MacroExpansionId(pub u32);

#[derive(Debug, Clone, PartialEq, Eq, Hash)]
pub struct MacroDefinition {
    pub name: Arc<str>,
    pub parameters: Option<Vec<String>>,
    pub variadic: bool,
    pub replacement: String,
    pub provenance: Provenance,
    pub from_source: bool,
    pub comments: Vec<Loc>,
}

#[derive(Debug, Clone, PartialEq, Eq, Hash)]
pub struct MacroExpansion {
    pub definition: MacroDefinitionId,
    pub parent: Option<MacroExpansionId>,
    pub spelled: Option<SpelledCall>,
    pub empty: bool,
    pub asserted: Option<String>,
    pub cover: Option<MacroCover>,
    pub argument_uses: Vec<MacroArgumentUse>,
}

#[derive(Debug, Clone, Default, PartialEq, Eq, Hash)]
pub struct MacroInvocations {
    pub definitions: Vec<MacroDefinition>,
    pub expansions: Vec<MacroExpansion>,
}

impl MacroInvocations {
    pub fn expansion(&self, id: MacroExpansionId) -> &MacroExpansion {
        &self.expansions[id.0 as usize]
    }

    pub fn definition(&self, id: MacroExpansionId) -> &MacroDefinition {
        &self.definitions[self.expansion(id).definition.0 as usize]
    }

    pub fn innermost_spelled<'n>(&self, nesting: &'n MacroNesting) -> Option<&'n MacroNesting> {
        nesting
            .iter()
            .filter(|link| self.expansion(link.expansion).spelled.is_some())
            .last()
    }

    pub fn library_macro_expansions(
        &self,
    ) -> impl Iterator<Item = (&MacroExpansion, &MacroDefinition)> {
        self.expansions.iter().filter_map(|expansion| {
            let definition = &self.definitions[expansion.definition.0 as usize];
            definition.provenance.system_header?;
            let parameters = definition.parameters.as_ref()?;
            (!definition.variadic
                && parameters.len() == 1
                && expansion.spelled.is_some()
                && CHARACTER_FUNCTIONS.contains(&&*definition.name))
            .then_some((expansion, definition))
        })
    }

    pub fn library_calls(&self) -> impl Iterator<Item = LibraryMacroCall<'_>> {
        self.library_macro_expansions()
            .filter_map(|(expansion, definition)| {
                let Some(MacroCover::Expr(root)) = expansion.cover else {
                    return None;
                };
                let parameters = definition.parameters.as_ref()?;
                let arguments = (0..parameters.len())
                    .map(|index| {
                        expansion
                            .argument_uses
                            .iter()
                            .find_map(|used| match used.cover {
                                MacroCover::Expr(node) if used.argument == index => Some(node),
                                _ => None,
                            })
                    })
                    .collect::<Option<Vec<_>>>()?;
                Some(LibraryMacroCall {
                    root,
                    name: &definition.name,
                    arguments,
                })
            })
    }
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum Register {
    X86(RegisterInfo<X86RegisterWidth>),
    Aarch64(RegisterInfo<AArch64RegisterWidth>),
    Arm(RegisterInfo<ArmRegisterWidth>),
    Other(String),
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct RegisterInfo<RW> {
    pub spelling: String,
    pub number: usize,
    pub canonical: &'static str,
    pub width: Option<RW>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum X86RegisterWidth {
    Low8,
    High8,
    Bits16,
    Bits32,
    Bits64,
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum AArch64RegisterWidth {
    Bits8,
    Bits16,
    Bits32,
    Bits64,
    Bits128,
    ScalableVector,
    ScalablePredicate,
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum ArmRegisterWidth {
    Bits32,
    Bits64,
    Bits128,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct SmeAttribute {
    pub kind: SmeKind,
    pub states: Vec<String>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum SmeKind {
    Streaming,
    StreamingCompatible,
    LocallyStreaming,
    New,
    In,
    Out,
    InOut,
    Preserves,
}

#[derive(CustomDebug, Clone, Copy, Default, PartialEq, Eq)]
pub struct Qualifiers {
    #[debug(skip_if = is_false)]
    pub is_const: bool,
    #[debug(skip_if = is_false)]
    pub is_volatile: bool,
    #[debug(skip_if = is_false)]
    pub is_restrict: bool,
    #[debug(skip_if = is_false)]
    pub is_atomic: bool,
    #[debug(skip_if = is_false)]
    pub is_unaligned: bool,
    #[debug(skip_if = is_false)]
    pub is_ptr32: bool,
    #[debug(skip_if = is_false)]
    pub is_ptr64: bool,
    #[debug(skip_if = is_false)]
    pub is_sptr: bool,
    #[debug(skip_if = is_false)]
    pub is_uptr: bool,
    #[debug(skip_if = is_false)]
    pub is_seg_fs: bool,
    #[debug(skip_if = is_false)]
    pub is_seg_gs: bool,
}

impl Qualifiers {
    pub fn is_default(value: &Self) -> bool {
        *value == Self::default()
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash, PartialOrd, Ord)]
pub struct TagId(pub usize);

#[derive(CustomDebug, Clone, PartialEq)]
pub struct CommentGroup {
    pub comment: Comment,
    pub attach: CommentAttach,
    #[debug(skip_if = is_false)]
    pub doc: bool,
}

impl CommentGroup {
    pub fn into_trailing(self) -> Self {
        Self {
            attach: CommentAttach::Trailing,
            ..self
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum CommentAttach {
    Leading,
    Trailing,
    Detached,
}

pub fn set_show_node_ids(show: bool) {
    SHOW_NODE_IDS.with(|cell| cell.set(show));
}

fn shared_nesting<U>(spans: &[Span<U>]) -> Option<Arc<MacroNesting>> {
    let (first, rest) = spans.split_first()?;
    rest.iter()
        .try_fold(first.macro_nesting.clone()?, |shared, span| {
            shared.shared_with(span.macro_nesting.as_ref()?)
        })
}

#[derive(Default)]
pub struct SpanRangeIndex {
    origin_runs: Vec<usize>,
}

impl SpanRangeIndex {
    pub fn new<T>(spans: &[Span<T>]) -> Self {
        let mut origin_runs = Vec::with_capacity(spans.len());
        let mut run = 0;
        for (index, span) in spans.iter().enumerate() {
            if index > 0 && span.macro_origin != spans[index - 1].macro_origin {
                run += 1;
            }
            origin_runs.push(run);
        }
        Self { origin_runs }
    }

    pub fn cover<T, U>(&self, value: T, spans: &[Span<U>], start: usize, end: usize) -> Span<T> {
        if end > spans.len() || end > self.origin_runs.len() || start > end {
            return Span::cover(value, spans);
        }
        if start == end {
            return Span::cover(value, &[] as &[Span<U>]);
        }
        Span::cover_runs(
            value,
            &spans[start..end],
            self.origin_runs[start] == self.origin_runs[end - 1],
        )
    }
}

#[derive(Default, Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub enum HeaderKind {
    #[default]
    System,
    User,
}

#[derive(Default, Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub struct Provenance {
    pub file: FileId,
    pub kind: HeaderKind,
    pub line: usize,
    pub system_header: Option<FileId>,
}

impl Provenance {
    pub fn system_header_is_none(&self) -> bool {
        self.system_header.is_none()
    }
}

#[derive(Debug, Clone, PartialEq, Eq, Hash)]
pub struct MacroOrigin {
    pub name: Arc<str>,
    pub definition: Provenance,
    pub inner: Option<Arc<MacroOriginLink>>,
}

#[derive(Debug, Clone, PartialEq, Eq, Hash)]
pub struct MacroOriginLink {
    pub name: Arc<str>,
    pub definition: Provenance,
    pub parent: Option<Arc<MacroOriginLink>>,
}

#[derive(Debug, Clone, PartialEq, Eq, Hash)]
pub struct SpelledCall {
    pub site: Loc,
    pub arguments: Vec<Loc>,
}

#[derive(Debug, Clone, PartialEq, Eq, Hash)]
pub enum MacroCover {
    Expr(NodeId),
    Callee(NodeId),
    CallArguments(NodeId),
    CallArgumentRun {
        call: NodeId,
        arguments: std::ops::Range<usize>,
    },
    Statements(Vec<NodeId>),
    Decl(NodeId),
    Type,
    Name(String),
    Split,
}

impl MacroCover {
    pub fn is_call_list(&self) -> bool {
        matches!(self, Self::CallArguments(_) | Self::CallArgumentRun { .. })
    }

    pub fn label(&self) -> &'static str {
        match self {
            Self::Expr(_) => "expr",
            Self::Callee(_) => "callee",
            Self::CallArguments(_) => "call_arguments",
            Self::CallArgumentRun { .. } => "call_argument_run",
            Self::Statements(_) => "statements",
            Self::Decl(_) => "decl",
            Self::Type => "type",
            Self::Name(_) => "name",
            Self::Split => "split",
        }
    }
}

#[derive(Debug, Clone, PartialEq, Eq, Hash)]
pub struct MacroArgumentUse {
    pub argument: usize,
    pub cover: MacroCover,
}

#[derive(Debug, PartialEq, Eq, Hash)]
pub struct MacroNesting {
    pub expansion: MacroExpansionId,
    pub argument: Option<usize>,
    pub enclosing: Option<Arc<MacroNesting>>,
}

impl MacroNesting {
    pub fn iter(&self) -> impl Iterator<Item = &MacroNesting> {
        std::iter::successors(Some(self), |link| link.enclosing.as_deref())
    }

    pub fn site_of(&self, expansion: MacroExpansionId) -> Option<&MacroNesting> {
        self.iter().find(|link| link.expansion == expansion)
    }

    fn shared_with(self: Arc<Self>, other: &Arc<Self>) -> Option<Arc<Self>> {
        if Arc::ptr_eq(&self, other) {
            return Some(self);
        }
        // Scan `other` once, staying on the stack for typical shallow chains
        // (depth <= 8) and spilling to a hash map for deeply nested expansions.
        // Preserves first-seen semantics for repeated expansion IDs.
        let mut other_small: [Option<(MacroExpansionId, Option<usize>)>; 8] = [None; 8];
        let mut other_small_len = 0usize;
        let mut other_map: Option<foldhash::HashMap<MacroExpansionId, Option<usize>>> = None;
        for link in other.iter() {
            if let Some(map) = other_map.as_mut() {
                map.entry(link.expansion).or_insert(link.argument);
            } else {
                let mut seen = false;
                for entry in other_small[..other_small_len].iter().flatten() {
                    if entry.0 == link.expansion {
                        seen = true;
                        break;
                    }
                }
                if seen {
                    continue;
                }
                if other_small_len < other_small.len() {
                    other_small[other_small_len] = Some((link.expansion, link.argument));
                    other_small_len += 1;
                } else {
                    let mut map = foldhash::HashMap::with_capacity_and_hasher(
                        16,
                        foldhash::fast::RandomState::default(),
                    );
                    for entry in other_small.iter().flatten() {
                        map.insert(entry.0, entry.1);
                    }
                    map.insert(link.expansion, link.argument);
                    other_map = Some(map);
                }
            }
        }
        let lookup_other = |expansion: MacroExpansionId| -> Option<Option<usize>> {
            if let Some(map) = other_map.as_ref() {
                map.get(&expansion).copied()
            } else {
                for entry in other_small[..other_small_len].iter().flatten() {
                    if entry.0 == expansion {
                        return Some(entry.1);
                    }
                }
                None
            }
        };

        type KeptLink<'a> = (usize, &'a Arc<MacroNesting>, Option<usize>);
        let mut kept_small: [Option<KeptLink<'_>>; 8] = [None; 8];
        let mut kept_small_len = 0usize;
        let mut kept_vec: Option<Vec<KeptLink<'_>>> = None;
        let mut self_len = 0usize;
        let mut cursor = Some(&self);
        while let Some(node) = cursor {
            if let Some(theirs_arg) = lookup_other(node.expansion) {
                let argument = node.argument.filter(|_| node.argument == theirs_arg);
                let item = (self_len, node, argument);
                if let Some(vec) = kept_vec.as_mut() {
                    vec.push(item);
                } else if kept_small_len < kept_small.len() {
                    kept_small[kept_small_len] = Some(item);
                    kept_small_len += 1;
                } else {
                    let mut vec = Vec::with_capacity(16);
                    vec.extend(kept_small.iter().flatten().copied());
                    vec.push(item);
                    kept_vec = Some(vec);
                }
            }
            self_len += 1;
            cursor = node.enclosing.as_ref();
        }

        let kept_len = kept_vec.as_ref().map_or(kept_small_len, Vec::len);
        if kept_len == 0 {
            return None;
        }
        let kept_at = |i: usize| -> Option<(usize, &Arc<MacroNesting>, Option<usize>)> {
            match kept_vec.as_ref() {
                Some(vec) => vec.get(i).copied(),
                None => kept_small.get(i).copied().flatten(),
            }
        };

        let mut expected_index = self_len - 1;
        let mut rebuild_len = kept_len;
        while rebuild_len > 0 {
            let Some((node_index, node, argument)) = kept_at(rebuild_len - 1) else {
                break;
            };
            if node_index != expected_index || argument != node.argument {
                break;
            }
            rebuild_len -= 1;
            if rebuild_len > 0 {
                expected_index -= 1;
            }
        }
        if rebuild_len == 0 {
            return if kept_len == self_len {
                Some(self)
            } else {
                kept_at(0).map(|(_, node, _)| node.clone())
            };
        }
        let mut enclosing = (rebuild_len < kept_len)
            .then(|| kept_at(rebuild_len).map(|(_, node, _)| node.clone()))
            .flatten();
        for i in (0..rebuild_len).rev() {
            if let Some((_, node, argument)) = kept_at(i) {
                enclosing = Some(Arc::new(MacroNesting {
                    expansion: node.expansion,
                    argument,
                    enclosing,
                }));
            }
        }
        enclosing
    }
}

pub fn is_false(value: &bool) -> bool {
    !*value
}

fn mixed_expansion<U>(spans: &[Span<U>]) -> Loc {
    let first = spans[0].expansion;
    let (start, end) = spans
        .iter()
        .map(|span| span.expansion)
        .filter(|expansion| expansion.file == first.file)
        .fold((first.offset, first.end()), |(start, end), expansion| {
            (start.min(expansion.offset), end.max(expansion.end()))
        });
    Loc::new(first.file, start, end - start)
}

const CHARACTER_FUNCTIONS: &[&str] = &[
    "isalnum",
    "isalpha",
    "isblank",
    "iscntrl",
    "isdigit",
    "isgraph",
    "islower",
    "isprint",
    "ispunct",
    "isspace",
    "isupper",
    "isxdigit",
    "tolower",
    "toupper",
    "iswalnum",
    "iswalpha",
    "iswblank",
    "iswcntrl",
    "iswdigit",
    "iswgraph",
    "iswlower",
    "iswprint",
    "iswpunct",
    "iswspace",
    "iswupper",
    "iswxdigit",
    "towlower",
    "towupper",
];

#[derive(Debug, Clone)]
pub struct LibraryMacroCall<'m> {
    pub root: NodeId,
    pub name: &'m str,
    pub arguments: Vec<NodeId>,
}

#[derive(Debug, Clone, PartialEq)]
pub struct Comment {
    pub text: Vec<String>,
    pub loc: Loc,
}
