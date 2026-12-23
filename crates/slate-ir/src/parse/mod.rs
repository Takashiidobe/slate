mod cursor;
mod statements;
mod types;
mod values;

use crate::ast::{FileId, Loc, Sequencing, SmeAttribute, SmeKind, Span, UnknownSequencing};
use crate::options::{CodeModel, Instrumentation, Pic, StackProtector};
use crate::target_info::{Endian, LongDoubleFormat, ScalarKey, StorageLayout, TargetInfo};
use crate::{
    AbiConvention, AbiPass, AbiSignature, Access, AllocaLayout, ArrayExtent, ArrayParameter,
    AsmRegister, AutoInit, BindingId, BitFieldUnit, CallConv, Deallocator, DllStorage, Enumerator,
    Fallthrough, Field, FloatType, Function, FunctionSemantics, Global, Inlining, Linkage,
    MemoryEffects, Module, Parameter, Parameters, PatternFill, RecordKind, RecordLayout,
    ReverseOrder, StorageDuration, SymbolAttributes, TargetFeature, TlsModel, Type, TypeDefinition,
    TypeDefinitionKind, TypeId, Variable, VariableExtent, Visibility,
};
use cursor::{Cursor, Result};
use foldhash::HashMap;
use std::sync::Arc;

/// An error in printed IR text; attach the text with `miette::Report::with_source_code`.
#[derive(Debug, thiserror::Error, miette::Diagnostic)]
pub enum ParseError {
    #[error("{message}")]
    Syntax {
        message: String,
        #[label("here")]
        at: miette::SourceSpan,
    },
    #[error("the IR text parser does not handle {construct} yet")]
    Unsupported {
        construct: String,
        #[label("here")]
        at: miette::SourceSpan,
    },
}

/// Parses the plain printed form of a module (`slate-parser ir`, without
/// `--show-metadata`). NodeIds are fresh, and the side tables the plain print
/// does not show (metadata, C types, macros, comments, literal spellings) are empty.
pub fn parse_module(text: &str) -> std::result::Result<Module, ParseError> {
    let (_, env) = Parser::new(text, Env::default()).module()?;
    Ok(Parser::new(text, env).module()?.0)
}

#[derive(Default)]
struct Env {
    bindings: HashMap<u32, (Type, Access)>,
    aliases: HashMap<u32, Type>,
    records: HashMap<u32, Vec<(Type, Access)>>,
}

struct Parser<'a> {
    cur: Cursor<'a>,
    env: Env,
    convention: AbiConvention,
    max_binding: u32,
    statement_sequencing: Vec<Arc<Vec<Sequencing>>>,
}

fn span<T>(value: T) -> Span<T> {
    let loc = Loc::new(FileId::default(), 0, 0);
    Span::new(value, loc, loc)
}

fn storage_duration(word: &str) -> Option<StorageDuration> {
    Some(match word {
        "automatic" => StorageDuration::Automatic,
        "static" => StorageDuration::Static,
        "thread" => StorageDuration::Thread,
        _ => return None,
    })
}

impl<'a> Parser<'a> {
    fn new(text: &'a str, env: Env) -> Self {
        Self {
            cur: Cursor::new(text),
            env,
            convention: AbiConvention::SysV64,
            max_binding: 0,
            statement_sequencing: Vec::new(),
        }
    }

    fn binding(&mut self) -> Result<BindingId> {
        let id = self.cur.binding()?;
        self.max_binding = self.max_binding.max(id.0);
        Ok(id)
    }

    fn bind(&mut self, id: BindingId, ty: Type, access: Access) {
        self.env.bindings.insert(id.0, (ty, access));
    }

    fn statement_end(&mut self) -> Result<()> {
        self.skip_metadata()?;
        self.cur.expect(";")?;
        self.cur.newline()
    }

    fn at_metadata(&mut self) -> bool {
        let start = self.cur.pos();
        let found = self.cur.eat("[")
            && self.cur.word().is_ok()
            && self.cur.eat("=")
            && self.cur.rest().starts_with('"');
        self.cur.reset(start);
        found
    }

    fn skip_metadata(&mut self) -> Result<()> {
        self.value_sequencing().map(drop)
    }

    fn value_sequencing(&mut self) -> Result<Option<Arc<Vec<Sequencing>>>> {
        let mut sequencing = None;
        while self.at_metadata() {
            self.cur.expect("[")?;
            let key = self.cur.word()?;
            self.cur.expect("=")?;
            let text = self.cur.string()?;
            match key {
                "sequencing" => sequencing = Some(self.markers(&text)?),
                "statement_sequencing" => {
                    let markers = self.markers(&text)?;
                    self.statement_sequencing.push(markers);
                }
                _ => {}
            }
            self.cur.expect("]")?;
        }
        Ok(sequencing)
    }

    fn markers(&self, text: &str) -> Result<Arc<Vec<Sequencing>>> {
        text.split_whitespace()
            .map(str::parse)
            .collect::<std::result::Result<_, _>>()
            .map(Arc::new)
            .map_err(|error: UnknownSequencing| self.cur.error(error.to_string()))
    }

    fn storage_attribute(&mut self) -> Result<StorageDuration> {
        self.cur.expect("[storage=")?;
        let word = self.cur.word()?;
        let storage = storage_duration(word)
            .ok_or_else(|| self.cur.error(format!("unknown storage `{word}`")))?;
        self.cur.expect("]")?;
        Ok(storage)
    }

    fn module(mut self) -> Result<(Module, Env)> {
        self.cur.skip_blank_lines();
        self.cur.expect_word("module")?;
        self.cur.expect("{")?;
        self.cur.newline()?;
        let target = self.target()?;
        let mut module = Module::new(target);
        self.convention = module.target.profile.convention;
        loop {
            self.cur.skip_blank_lines();
            if self.cur.line_at(0, "}") {
                self.cur.expect("}")?;
                self.cur.newline()?;
                break;
            }
            self.cur.indent(4)?;
            let start = self.cur.pos();
            let word = self.cur.word()?;
            match word {
                "freestanding" => module.hosted = false,
                "nostdinc" => module.nostdinc = true,
                "null_pointer_is_valid" => module.null_pointer_is_valid = true,
                "zero_init_padding_bits" => {
                    self.cur.expect("=")?;
                    let value = self.cur.word()?;
                    module.zero_init_padding_bits = value.parse().map_err(|error| {
                        self.cur
                            .error(format!("invalid zero_init_padding_bits `{value}`: {error}"))
                    })?;
                }
                "atomic_layout" => {
                    self.cur.expect("=")?;
                    let value = self.cur.word()?;
                    module.atomic_layout = value.parse().map_err(|error| {
                        self.cur
                            .error(format!("invalid atomic_layout `{value}`: {error}"))
                    })?;
                }
                "alloca" => {
                    self.cur.expect("[padding=")?;
                    let padding = self.cur.number()?;
                    self.cur.expect(", align=")?;
                    let alignment = self.cur.number()?;
                    self.cur.expect("]")?;
                    module.alloca = AllocaLayout { padding, alignment };
                }
                "machine" => self.machine(&mut module)?,
                "linker" => {
                    let option = self.cur.string()?;
                    module.linker_options.push(option);
                }
                "type" => {
                    let definition = self.type_definition()?;
                    module.types.push(definition);
                    continue;
                }
                "global" | "extern" => {
                    let global = self.global(word == "global")?;
                    module.globals.push(global);
                    continue;
                }
                "fn" => {
                    let function = self.function()?;
                    module.functions.push(function);
                    continue;
                }
                other => {
                    self.cur.reset(start);
                    return Err(self.cur.unsupported(format!("module item `{other}`")));
                }
            }
            self.cur.expect(";")?;
            self.cur.newline()?;
        }
        self.cur.skip_blank_lines();
        if !self.cur.rest().is_empty() {
            return Err(self.cur.error("text after the end of the module"));
        }
        module.next_binding = self.max_binding + 1;
        Ok((module, self.env))
    }

    fn target(&mut self) -> Result<TargetInfo> {
        self.cur.indent(4)?;
        self.cur.expect_word("target")?;
        let triple = self.cur.string()?;
        let mut target = TargetInfo::for_triple(&triple).map_err(|error| {
            self.cur
                .error(format!("unknown target `{triple}`: {error}"))
        })?;
        self.cur.expect("{")?;
        self.cur.newline()?;
        loop {
            if self.cur.line_at(4, "}") {
                self.cur.indent(4)?;
                self.cur.expect("}")?;
                self.cur.newline()?;
                return Ok(target);
            }
            self.cur.indent(8)?;
            match self.cur.word()? {
                "endian" => {
                    self.cur.expect("=")?;
                    target.endian = match self.cur.word()? {
                        "little" => Endian::Little,
                        "big" => Endian::Big,
                        other => return Err(self.cur.error(format!("unknown endian `{other}`"))),
                    };
                }
                "pointer" => target.pointer = self.size_align()?,
                "stack_alignment" => {
                    self.cur.expect("=")?;
                    target.abi.preferred_stack_alignment = self.cur.number()?;
                }
                "code16" => target.code16 = true,
                "bit_precise_align" => {
                    self.cur.expect("=")?;
                    target.set_bit_precise_alignment(self.cur.number()?);
                }
                "long_double" => {
                    self.cur.expect("=")?;
                    target.long_double = match self.float()? {
                        FloatType::F64 => LongDoubleFormat::Binary64,
                        FloatType::F80 => LongDoubleFormat::X87,
                        FloatType::F128 => LongDoubleFormat::Binary128,
                        other => {
                            return Err(self
                                .cur
                                .error(format!("`{other}` is not a long double format")));
                        }
                    };
                }
                "storage" => {
                    let mut keys = Vec::new();
                    loop {
                        let word = self.cur.word()?;
                        keys.push(match word {
                            "bool" => ScalarKey::Bool,
                            word => match types::numeric_type(word) {
                                Some(crate::NumericType::Integer { width, signed, .. }) => {
                                    ScalarKey::Integer { width, signed }
                                }
                                Some(crate::NumericType::Float(format)) => ScalarKey::Float(format),
                                None => {
                                    return Err(self
                                        .cur
                                        .error(format!("unknown storage `{word}`")));
                                }
                            },
                        });
                        if !self.cur.eat(",") {
                            break;
                        }
                    }
                    let layout = self.size_align()?;
                    for key in keys {
                        target
                            .scalars
                            .set(key, layout.size_bytes, layout.alignment_bytes);
                    }
                }
                other => return Err(self.cur.error(format!("unknown target fact `{other}`"))),
            }
            self.cur.expect(";")?;
            self.cur.newline()?;
        }
    }

    fn size_align(&mut self) -> Result<StorageLayout> {
        self.cur.expect("[size=")?;
        let size_bytes = self.cur.number()?;
        self.cur.expect(", align=")?;
        let alignment_bytes = self.cur.number()?;
        self.cur.expect("]")?;
        Ok(StorageLayout {
            size_bytes,
            alignment_bytes,
        })
    }

    fn machine(&mut self, module: &mut Module) -> Result<()> {
        self.cur.expect("[")?;
        let facts = self.cur.until(&[']', '\n']);
        self.cur.expect("]")?;
        let machine = &mut module.machine;
        for fact in facts.split(',').map(str::trim) {
            let (key, value) = fact.split_once('=').unwrap_or((fact, ""));
            let bad = || self.cur.error(format!("unknown machine fact `{fact}`"));
            match key {
                "code_model" => machine.code_model = Some(CodeModel::parse(value).ok_or_else(bad)?),
                "pic" | "pie" => {
                    machine.pic = Some(if value == "none" {
                        Pic::OFF
                    } else {
                        Pic {
                            level: value.parse().map_err(|_| bad())?,
                            executable: key == "pie",
                        }
                    });
                }
                "red_zone" => machine.red_zone = Some(value == "on"),
                "frame_pointer" => machine.omit_frame_pointer = Some(value == "omit"),
                "cf_protection" => {
                    let (level, check) = match value.split_once('+') {
                        Some((level, "check")) => (level, true),
                        _ if value == "check" => ("none", true),
                        _ => (value, false),
                    };
                    let level = ["none", "branch", "return", "full"]
                        .iter()
                        .position(|name| *name == level)
                        .ok_or_else(bad)? as u8;
                    machine.cf_protection = Some(level | if check { 8 } else { 0 });
                }
                "indirect_branch_cs_prefix" => machine.indirect_branch_cs_prefix = true,
                "retpoline" => machine.retpoline = true,
                "function_return" => machine.function_return_thunk_extern = true,
                "stack_protector" => {
                    machine.stack_protector = Some(match value {
                        "off" => StackProtector::Off,
                        "on" => StackProtector::On,
                        "strong" => StackProtector::Strong,
                        "all" => StackProtector::All,
                        "explicit" => StackProtector::Explicit,
                        _ => return Err(bad()),
                    });
                }
                "stack_protector_guard" => machine.stack_protector_guard = true,
                "sanitize" => {
                    machine.sanitize = Some(match value {
                        "address" => Instrumentation::Address,
                        "kernel-address" => Instrumentation::KernelAddress,
                        "thread" => Instrumentation::Thread,
                        _ => return Err(bad()),
                    });
                }
                "reg_struct_return" => machine.reg_struct_return = true,
                "regparm" => machine.regparm = value.parse().map_err(|_| bad())?,
                _ => return Err(bad()),
            }
        }
        Ok(())
    }

    fn type_definition(&mut self) -> Result<Span<TypeDefinition>> {
        self.cur.expect("@type")?;
        let id = TypeId(self.cur.number()?);
        let name = self.cur.until(&['=', '\n']).trim();
        let name = (!name.is_empty()).then(|| name.to_owned());
        self.cur.expect("=")?;
        let is_tag = ["struct", "union", "enum"]
            .iter()
            .any(|word| self.cur.peek_word(word));
        if !is_tag {
            let ty = self.ty()?;
            self.env.aliases.insert(id.0, ty.clone());
            self.statement_end()?;
            return Ok(span(TypeDefinition {
                id,
                name,
                kind: TypeDefinitionKind::Alias(ty),
            }));
        }
        let kind = match self.cur.word()? {
            word @ ("struct" | "union") => {
                let kind = if word == "struct" {
                    RecordKind::Struct
                } else {
                    RecordKind::Union
                };
                let fields = if self.cur.eat_word("incomplete") {
                    None
                } else {
                    Some(self.fields()?)
                };
                let layout = if self.cur.peek("[size=") {
                    Some(self.record_layout(fields.as_ref().map_or(0, Vec::len))?)
                } else {
                    None
                };
                if let Some(fields) = &fields {
                    let types = fields
                        .iter()
                        .map(|field| (field.ty.clone(), field.access))
                        .collect();
                    self.env.records.insert(id.0, types);
                }
                TypeDefinitionKind::Record {
                    kind,
                    fields,
                    layout,
                }
            }
            "enum" => {
                let underlying = if self.cur.eat(":") {
                    Some(self.ty()?)
                } else {
                    None
                };
                let enumerators = if self.cur.eat_word("incomplete") {
                    None
                } else {
                    Some(self.enumerators(id)?)
                };
                let layout = if self.cur.peek("[size=") {
                    Some(self.size_align()?)
                } else {
                    None
                };
                TypeDefinitionKind::Enum {
                    underlying,
                    enumerators,
                    layout,
                }
            }
            _ => return Err(self.cur.error("expected struct, union, enum or a type")),
        };
        self.statement_end()?;
        Ok(span(TypeDefinition { id, name, kind }))
    }

    fn fields(&mut self) -> Result<Vec<Span<Field>>> {
        self.cur.expect("{")?;
        self.cur.newline()?;
        let mut fields = Vec::new();
        while !self.cur.line_at(4, "}") {
            self.cur.indent(8)?;
            self.cur.expect("field")?;
            let _index: usize = self.cur.number()?;
            let name = self.cur.until(&[':', '\n']).trim();
            let name = (name != "<anonymous>").then(|| name.to_owned());
            self.cur.expect(":")?;
            let is_const = self.cur.eat_word("const");
            let access = self.access_prefix();
            let ty = self.ty()?;
            let bit_width = if self.cur.eat(":") {
                Some(self.cur.number()?)
            } else {
                None
            };
            self.statement_end()?;
            fields.push(span(Field {
                name,
                ty,
                is_const,
                access,
                bit_width,
            }));
        }
        self.cur.indent(4)?;
        self.cur.expect("}")?;
        Ok(fields)
    }

    fn enumerators(&mut self, ty: TypeId) -> Result<Vec<Span<Enumerator>>> {
        self.cur.expect("{")?;
        self.cur.newline()?;
        let mut enumerators = Vec::new();
        while !self.cur.line_at(4, "}") {
            self.cur.indent(8)?;
            let id = self.binding()?;
            let name = self.cur.until(&['=', '\n']).trim().to_owned();
            self.cur.expect("=")?;
            let value = self.value()?;
            self.statement_end()?;
            self.bind(id, Type::Defined(ty), Access::default());
            enumerators.push(span(Enumerator { id, name, value }));
        }
        self.cur.indent(4)?;
        self.cur.expect("}")?;
        Ok(enumerators)
    }

    fn int_list<T: std::str::FromStr>(&mut self) -> Result<Vec<T>> {
        self.cur.expect("[")?;
        let mut items = Vec::new();
        while !self.cur.peek("]") {
            if !items.is_empty() {
                self.cur.expect(",")?;
            }
            items.push(self.cur.number()?);
        }
        self.cur.expect("]")?;
        Ok(items)
    }

    fn option_list(&mut self) -> Result<Vec<Option<u64>>> {
        self.cur.expect("[")?;
        let mut items = Vec::new();
        while !self.cur.peek("]") {
            if !items.is_empty() {
                self.cur.expect(",")?;
            }
            items.push(self.option_number()?);
        }
        self.cur.expect("]")?;
        Ok(items)
    }

    fn option_number<T: std::str::FromStr>(&mut self) -> Result<Option<T>> {
        if self.cur.eat_word("None") {
            return Ok(None);
        }
        self.cur.expect("Some(")?;
        let value = self.cur.number()?;
        self.cur.expect(")")?;
        Ok(Some(value))
    }

    fn record_layout(&mut self, fields: usize) -> Result<RecordLayout> {
        self.cur.expect("[size=")?;
        let size = self.cur.number()?;
        self.cur.expect(", align=")?;
        let align = self.cur.number()?;
        self.cur.expect(", offsets=")?;
        let offsets: Vec<u64> = self.int_list()?;
        let count = fields.max(offsets.len());
        let mut layout = RecordLayout {
            size,
            align,
            required_align: None,
            offsets,
            bit_offsets: vec![None; count],
            bit_units: Vec::new(),
            field_units: vec![None; count],
            underaligned: vec![false; count],
            reverse_order: None,
        };
        while self.cur.eat(",") {
            match self.cur.word()? {
                "bit_offsets" => {
                    self.cur.expect("=")?;
                    layout.bit_offsets = self.option_list()?;
                }
                "bit_units" => {
                    self.cur.expect("=")?;
                    self.cur.expect("[")?;
                    while !self.cur.peek("]") {
                        if !layout.bit_units.is_empty() {
                            self.cur.expect(",")?;
                        }
                        self.cur.expect("(")?;
                        let offset = self.cur.number()?;
                        self.cur.expect(",")?;
                        let size = self.cur.number()?;
                        self.cur.expect(")")?;
                        layout.bit_units.push(BitFieldUnit { offset, size });
                    }
                    self.cur.expect("]")?;
                }
                "field_units" => {
                    self.cur.expect("=")?;
                    layout.field_units = self
                        .option_list()?
                        .into_iter()
                        .map(|unit| unit.map(|unit| unit as usize))
                        .collect();
                }
                "underaligned" => {
                    self.cur.expect("=")?;
                    for index in self.int_list::<usize>()? {
                        if index >= layout.underaligned.len() {
                            layout.underaligned.resize(index + 1, false);
                        }
                        layout.underaligned[index] = true;
                    }
                }
                key @ ("order" | "bit_order") => {
                    let order = if key == "order" {
                        ReverseOrder::Members
                    } else {
                        ReverseOrder::BitFields
                    };
                    self.cur.expect("=")?;
                    layout.reverse_order = Some(order(match self.cur.word()? {
                        "big" => Endian::Big,
                        "little" => Endian::Little,
                        other => {
                            return Err(self.cur.error(format!("unknown storage order `{other}`")));
                        }
                    }));
                }
                other => {
                    return Err(self
                        .cur
                        .error(format!("unknown record layout key `{other}`")));
                }
            }
        }
        self.cur.expect("]")?;
        Ok(layout)
    }

    fn variable(&mut self) -> Result<Variable> {
        let id = self.binding()?;
        let name = self.cur.until(&[':', '\n']).trim().to_owned();
        self.cur.expect(":")?;
        let access = self.access_prefix();
        let ty = self.ty()?;
        let storage = self.storage_attribute()?;
        let mut variable = Variable {
            id,
            name,
            ty,
            storage,
            restrict: false,
            is_const: false,
            access,
            constexpr: false,
            alignment: None,
            cleanup: None,
            register: None,
            initializer: None,
            auto_init: None,
            byref: false,
        };
        loop {
            let start = self.cur.pos();
            if !self.cur.eat("[") {
                break;
            }
            match self.cur.word()? {
                "restrict" => variable.restrict = true,
                "const" => variable.is_const = true,
                "constexpr" => variable.constexpr = true,
                "byref" => variable.byref = true,
                "align" => {
                    self.cur.expect("=")?;
                    variable.alignment = Some(self.cur.number()?);
                }
                "cleanup" => {
                    self.cur.expect("=")?;
                    variable.cleanup = Some(self.binding()?);
                }
                "register" => {
                    self.cur.expect("=")?;
                    variable.register = Some(AsmRegister {
                        spelling: self.cur.string()?,
                        canonical: None,
                    });
                }
                "auto_init" => {
                    self.cur.expect("=")?;
                    variable.auto_init = Some(if self.cur.eat_word("zero") {
                        AutoInit::Zero
                    } else {
                        self.cur.expect("pattern(")?;
                        let fill = if self.cur.eat("typed, integer=") {
                            let integer = self.cur.hex_u128()? as u8;
                            self.cur.expect(", floating=")?;
                            let floating = self.cur.hex_u128()? as u8;
                            PatternFill::Typed { integer, floating }
                        } else {
                            self.cur.expect("value_bits=")?;
                            PatternFill::ValueBits(self.cur.hex_u128()? as u8)
                        };
                        self.cur.expect(")")?;
                        AutoInit::Pattern(fill)
                    });
                }
                _ => {
                    self.cur.reset(start);
                    break;
                }
            }
            self.cur.expect("]")?;
        }
        self.bind(id, variable.ty.clone(), access);
        if self.cur.eat("=") {
            variable.initializer = Some(self.value()?);
        }
        Ok(variable)
    }

    fn linkage(&mut self) -> Result<Linkage> {
        self.cur.expect("[linkage=")?;
        let linkage = match self.cur.word()? {
            "internal" => Linkage::Internal,
            "external" => Linkage::External,
            other => return Err(self.cur.error(format!("unknown linkage `{other}`"))),
        };
        self.cur.expect("]")?;
        Ok(linkage)
    }

    fn symbol_attribute(&mut self, key: &str, symbol: &mut SymbolAttributes) -> Result<bool> {
        match key {
            "asm_name" | "alias" | "weakref" | "ifunc" | "section" | "fallback" => {
                self.cur.expect("=")?;
                let value = Some(self.cur.string()?);
                match key {
                    "asm_name" => symbol.asm_name = value,
                    "alias" => symbol.alias = value,
                    "weakref" => symbol.weakref = value,
                    "ifunc" => symbol.ifunc = value,
                    "section" => symbol.section = value,
                    _ => symbol.fallback = value,
                }
            }
            "visibility" => {
                self.cur.expect("=")?;
                symbol.visibility = Some(match self.cur.word()? {
                    "default" => Visibility::Default,
                    "hidden" => Visibility::Hidden,
                    "protected" => Visibility::Protected,
                    "internal" => Visibility::Internal,
                    other => return Err(self.cur.error(format!("unknown visibility `{other}`"))),
                });
            }
            "tls_model" => {
                self.cur.expect("=")?;
                symbol.tls_model = Some(match self.cur.until(&[']']).trim() {
                    "global-dynamic" => TlsModel::GlobalDynamic,
                    "local-dynamic" => TlsModel::LocalDynamic,
                    "initial-exec" => TlsModel::InitialExec,
                    "local-exec" => TlsModel::LocalExec,
                    other => return Err(self.cur.error(format!("unknown tls model `{other}`"))),
                });
            }
            "weak" => symbol.weak = true,
            "used" => symbol.used = true,
            "retain" => symbol.retain = true,
            "dllimport" => symbol.dll_storage = Some(DllStorage::Import),
            "dllexport" => symbol.dll_storage = Some(DllStorage::Export),
            "selectany" => symbol.selectany = true,
            "include" => symbol.include = true,
            _ => return Ok(false),
        }
        Ok(true)
    }

    fn global(&mut self, definition: bool) -> Result<Span<Global>> {
        let variable = self.variable()?;
        let linkage = self.linkage()?;
        let mut symbol = SymbolAttributes::default();
        let mut common = false;
        loop {
            let start = self.cur.pos();
            if !self.cur.eat("[") {
                break;
            }
            let key = self.cur.word()?;
            if key == "common" {
                common = true;
            } else if !self.symbol_attribute(key, &mut symbol)? {
                self.cur.reset(start);
                break;
            }
            self.cur.expect("]")?;
        }
        self.statement_end()?;
        Ok(span(Global {
            variable,
            linkage,
            symbol,
            definition,
            common,
        }))
    }

    fn parameters(&mut self) -> Result<Parameters> {
        self.cur.expect("(")?;
        if self.cur.eat_word("unprototyped") {
            self.cur.expect(")")?;
            return Ok(Parameters::Unprototyped);
        }
        let mut fixed = Vec::new();
        let mut variadic = false;
        while !self.cur.peek(")") {
            if !fixed.is_empty() {
                self.cur.expect(",")?;
            }
            if self.cur.eat("...") {
                variadic = true;
                continue;
            }
            let id = self.binding()?;
            let name = self.cur.until(&[':', '\n']).trim();
            let name = (name != "<unnamed>").then(|| name.to_owned());
            self.cur.expect(":")?;
            let access = self.access_prefix();
            let ty = self.ty()?;
            let mut parameter = Parameter {
                id,
                name,
                ty,
                restrict: false,
                is_const: false,
                access,
                array: None,
            };
            loop {
                if self.cur.eat("[restrict]") {
                    parameter.restrict = true;
                } else if self.cur.eat("[const]") {
                    parameter.is_const = true;
                } else if self.cur.eat("[array") {
                    let guaranteed = self.cur.eat("=static");
                    let extent = if self.cur.peek("]") {
                        ArrayExtent::Unspecified
                    } else {
                        if !guaranteed {
                            self.cur.expect("=")?;
                        }
                        if self.cur.eat("*") {
                            ArrayExtent::Variable(VariableExtent::Unspecified)
                        } else if self.cur.peek("%") {
                            ArrayExtent::Variable(VariableExtent::Captured(self.binding()?))
                        } else {
                            ArrayExtent::Fixed(self.cur.number()?)
                        }
                    };
                    self.cur.expect("]")?;
                    parameter.array = Some(ArrayParameter { extent, guaranteed });
                } else {
                    break;
                }
            }
            self.skip_metadata()?;
            self.bind(id, parameter.ty.clone(), access);
            fixed.push(span(parameter));
        }
        self.cur.expect(")")?;
        Ok(Parameters::Prototype { fixed, variadic })
    }

    pub(super) fn trivial_abi(&self, arguments: usize, returns: bool) -> AbiSignature {
        AbiSignature {
            convention: self.convention,
            calling: CallConv::C,
            regparm: 0,
            sse_regparm: false,
            result_register: false,
            skipped_registers: Vec::new(),
            stack_padding: Vec::new(),
            register_order: Vec::new(),
            arguments: vec![AbiPass::Scalar; arguments],
            result: if returns {
                AbiPass::Scalar
            } else {
                AbiPass::Void
            },
        }
    }

    fn function(&mut self) -> Result<Span<Function>> {
        let id = self.binding()?;
        self.cur.expect("@")?;
        let name = self.cur.until(&['(', '\n']).to_owned();
        let parameters = self.parameters()?;
        self.cur.expect("->")?;
        let return_type = self.return_type()?;
        let linkage = self.linkage()?;
        let (fixed_types, variadic, prototyped) = match &parameters {
            Parameters::Prototype { fixed, variadic } => (
                fixed
                    .iter()
                    .map(|parameter| parameter.ty.clone())
                    .collect::<Vec<_>>(),
                *variadic,
                true,
            ),
            Parameters::Unprototyped => (Vec::new(), false, false),
        };
        let mut function = Function {
            id,
            name,
            abi: Some(self.trivial_abi(fixed_types.len(), return_type.is_some())),
            parameters,
            return_type,
            linkage,
            symbol: SymbolAttributes::default(),
            semantics: FunctionSemantics::default(),
            body: None,
            fallthrough: None,
        };
        let mut definition = None;
        loop {
            let start = self.cur.pos();
            if !self.cur.eat("[") {
                break;
            }
            let key = self.cur.word()?;
            if !self.symbol_attribute(key, &mut function.symbol)?
                && !self.function_attribute(key, &mut function, &mut definition)?
            {
                self.cur.reset(start);
                break;
            }
            self.cur.expect("]")?;
        }
        if let Some(definition) = definition {
            let semantics = &mut function.semantics;
            match definition {
                "inline_only" => semantics.inline_only = true,
                "discardable" => semantics.discardable = true,
                "weak_odr" => semantics.weak_odr = true,
                _ => {}
            }
        }
        self.skip_metadata()?;
        self.bind(
            id,
            Type::Function {
                return_type: function.return_type.clone().map(Box::new),
                parameters: fixed_types,
                variadic,
                prototyped,
                convention: function.abi.as_ref().map_or(CallConv::C, |abi| abi.calling),
            },
            Access::default(),
        );
        if self.cur.eat("{") {
            self.cur.newline()?;
            function.body = Some(self.body(8)?);
            self.cur.indent(4)?;
            self.cur.expect("}")?;
            self.cur.newline()?;
        } else {
            self.cur.expect(";")?;
            self.cur.newline()?;
        }
        Ok(span(function))
    }

    fn function_attribute(
        &mut self,
        key: &str,
        function: &mut Function,
        definition: &mut Option<&'static str>,
    ) -> Result<bool> {
        let semantics = &mut function.semantics;
        match key {
            "inline" => {
                self.cur.expect("=")?;
                semantics.inlining = Some(match self.cur.word()? {
                    "hint" => Inlining::Hint,
                    "always" => Inlining::Always,
                    "never" => Inlining::Never,
                    other => return Err(self.cur.error(format!("unknown inlining `{other}`"))),
                });
            }
            "definition" => {
                self.cur.expect("=")?;
                *definition = Some(match self.cur.word()? {
                    "inline_only" => "inline_only",
                    "discardable" => "discardable",
                    "weak_odr" => "weak_odr",
                    "emitted" => "emitted",
                    other => return Err(self.cur.error(format!("unknown definition `{other}`"))),
                });
            }
            "noreturn" => semantics.noreturn = true,
            "cold" => semantics.cold = true,
            "naked" => semantics.naked = true,
            "interrupt" => semantics.interrupt = true,
            "overloadable" => semantics.overloadable = true,
            "constructor" => {
                self.cur.expect("=")?;
                semantics.constructor = Some(self.cur.number()?);
            }
            "destructor" => {
                self.cur.expect("=")?;
                semantics.destructor = Some(self.cur.number()?);
            }
            "target" => {
                self.cur.expect("=")?;
                let features = self.cur.until(&[']', '\n']);
                for feature in features.split(',') {
                    semantics
                        .target
                        .push(if let Some(name) = feature.strip_prefix('+') {
                            TargetFeature::Enable(name.to_owned())
                        } else if let Some(name) = feature.strip_prefix('-') {
                            TargetFeature::Disable(name.to_owned())
                        } else if let Some(cpu) = feature.strip_prefix("arch=") {
                            TargetFeature::Arch(cpu.to_owned())
                        } else if let Some(cpu) = feature.strip_prefix("tune=") {
                            TargetFeature::Tune(cpu.to_owned())
                        } else if let Some(kind) = feature.strip_prefix("branch-protection=") {
                            TargetFeature::BranchProtection(kind.to_owned())
                        } else {
                            return Err(self
                                .cur
                                .error(format!("unknown target feature `{feature}`")));
                        });
                }
            }
            "sme" => {
                self.cur.expect("=")?;
                let kind = match self.cur.word()? {
                    "streaming" => SmeKind::Streaming,
                    "streaming_compatible" => SmeKind::StreamingCompatible,
                    "locally_streaming" => SmeKind::LocallyStreaming,
                    "new" => SmeKind::New,
                    "in" => SmeKind::In,
                    "out" => SmeKind::Out,
                    "inout" => SmeKind::InOut,
                    "preserves" => SmeKind::Preserves,
                    other => return Err(self.cur.error(format!("unknown sme kind `{other}`"))),
                };
                let mut states = Vec::new();
                if self.cur.eat("(") {
                    let list = self.cur.until(&[')', '\n']);
                    states = list.split(',').map(str::to_owned).collect();
                    self.cur.expect(")")?;
                }
                semantics.sme.push(SmeAttribute { kind, states });
            }
            "memory" => {
                self.cur.expect("=")?;
                semantics.memory = Some(match self.cur.word()? {
                    "none" => MemoryEffects::None,
                    "read" => MemoryEffects::Read,
                    other => {
                        return Err(self.cur.error(format!("unknown memory effect `{other}`")));
                    }
                });
            }
            "deallocator" => {
                self.cur.expect("=")?;
                let deallocator = self.binding()?;
                self.cur.expect(", argument=")?;
                function.semantics.deallocators.push(Deallocator {
                    function: deallocator,
                    argument: self.cur.number()?,
                });
            }
            "abi" => {
                self.cur.expect("=")?;
                function.abi = if self.cur.eat_word("incomplete") {
                    None
                } else {
                    Some(self.abi_signature()?)
                };
            }
            "fallthrough" => {
                self.cur.expect("=")?;
                function.fallthrough = Some(if self.cur.eat("ret(") {
                    let value = self.value()?;
                    self.cur.expect(")")?;
                    Fallthrough::Return(Box::new(value))
                } else {
                    match self.cur.word()? {
                        "ub" => Fallthrough::Undefined,
                        "ret_zero" => Fallthrough::ReturnZero,
                        "ret_void" => Fallthrough::ReturnVoid,
                        "ub_if_used" => Fallthrough::UndefinedIfUsed,
                        other => {
                            return Err(self.cur.error(format!("unknown fallthrough `{other}`")));
                        }
                    }
                });
            }
            _ => return Ok(false),
        }
        Ok(true)
    }
}

#[cfg(test)]
mod tests {
    use super::parse_module;
    use crate::options::ZeroInitPaddingBits;
    use crate::target_info::TargetInfo;
    use crate::{AllocaLayout, Module};

    #[test]
    fn roundtrip_padding_and_alloca_facts() -> std::result::Result<(), Box<dyn std::error::Error>> {
        let mut module = Module::new(TargetInfo::for_triple("x86_64-unknown-linux-gnu")?);
        let printed_default = module.display(false).to_string();
        assert!(!printed_default.contains("zero_init_padding_bits"));
        assert!(!printed_default.contains("alloca ["));
        let reparsed_default = parse_module(&printed_default)?;
        assert_eq!(
            reparsed_default.zero_init_padding_bits,
            ZeroInitPaddingBits::Standard
        );
        assert_eq!(reparsed_default.alloca, AllocaLayout::default());

        for (padding_bits, alloca) in [
            (
                ZeroInitPaddingBits::Unions,
                AllocaLayout {
                    padding: 8,
                    alignment: 16,
                },
            ),
            (
                ZeroInitPaddingBits::All,
                AllocaLayout {
                    padding: 0,
                    alignment: 8,
                },
            ),
            (
                ZeroInitPaddingBits::Standard,
                AllocaLayout {
                    padding: 12,
                    alignment: 32,
                },
            ),
        ] {
            module.zero_init_padding_bits = padding_bits;
            module.alloca = alloca;
            let printed = module.display(false).to_string();
            let reparsed = parse_module(&printed)?;
            assert_eq!(reparsed.zero_init_padding_bits, padding_bits);
            assert_eq!(reparsed.alloca, alloca);
            assert_eq!(reparsed.display(false).to_string(), printed);
        }

        let explicit_standard = r#"module {
    target "x86_64-unknown-linux-gnu" {
        endian = little;
        pointer [size=8, align=8];
        stack_alignment = 16;
        long_double = f80;
    }
    zero_init_padding_bits = standard;
    alloca [padding=0, align=16];
}
"#;
        let parsed = parse_module(explicit_standard)?;
        assert_eq!(parsed.zero_init_padding_bits, ZeroInitPaddingBits::Standard);
        assert_eq!(parsed.alloca, AllocaLayout::default());

        let invalid = explicit_standard.replace("standard", "bogus");
        assert!(parse_module(&invalid).is_err());
        Ok(())
    }
}
