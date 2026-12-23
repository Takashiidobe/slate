#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Quals {
    pub is_const: bool,
    pub volatile: bool,
}

impl Quals {
    pub const CONST: Quals = Quals {
        is_const: true,
        volatile: false,
    };

    pub fn is_empty(self) -> bool {
        !self.is_const && !self.volatile
    }

    pub fn union(self, other: Quals) -> Quals {
        Quals {
            is_const: self.is_const || other.is_const,
            volatile: self.volatile || other.volatile,
        }
    }
}

#[derive(Clone, Debug, PartialEq)]
pub enum CType {
    Void,
    Named(String),
    BitInt {
        signed: bool,
        width: u32,
    },
    Record(String),
    Union(Vec<(CType, String)>),
    Qualified(Quals, Box<CType>),
    Pointer(Box<CType>),
    Array(Box<CType>, Option<u64>),
    Function {
        returns: Box<CType>,
        parameters: Option<Vec<CType>>,
        variadic: bool,
    },
}

impl CType {
    pub fn named(name: impl Into<String>) -> CType {
        CType::Named(name.into())
    }

    pub fn pointer(self) -> CType {
        CType::Pointer(Box::new(self))
    }

    pub fn qualified(self, quals: Quals) -> CType {
        match self {
            _ if quals.is_empty() => self,
            CType::Qualified(inner, base) => CType::Qualified(inner.union(quals), base),
            base => CType::Qualified(quals, Box::new(base)),
        }
    }

    pub fn unqualified(&self) -> &CType {
        match self {
            CType::Qualified(_, base) => base,
            other => other,
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum UnaryOp {
    Neg,
    BitNot,
    Not,
    Deref,
    AddressOf,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum BinaryOp {
    Mul,
    Div,
    Rem,
    Add,
    Sub,
    Shl,
    Shr,
    Lt,
    Le,
    Gt,
    Ge,
    Eq,
    Ne,
    BitAnd,
    BitXor,
    BitOr,
    And,
    Or,
}

#[derive(Clone, Debug, PartialEq)]
pub enum Designator {
    None,
    Field(String),
    Index(u64),
    Range(u64, u64),
}

#[derive(Clone, Debug, PartialEq)]
pub enum Expr {
    Name(String),
    Literal(String),
    String(String),
    Unary(UnaryOp, Box<Expr>),
    Binary(BinaryOp, Box<Expr>, Box<Expr>),
    Assign(Box<Expr>, Box<Expr>),
    Conditional(Box<Expr>, Box<Expr>, Box<Expr>),
    Cast(CType, Box<Expr>),
    Call(Box<Expr>, Vec<Expr>),
    Index(Box<Expr>, Box<Expr>),
    Member(Box<Expr>, String),
    SizeofType(CType),
    SizeofValue(Box<Expr>),
    AlignofType(CType),
    Offsetof(CType, String),
    LabelAddress(String),
    InitList(Vec<(Designator, Expr)>),
    StatementExpression(Vec<Stmt>, Box<Expr>),
}

impl Expr {
    pub fn name(name: impl Into<String>) -> Expr {
        Expr::Name(name.into())
    }

    pub fn literal(text: impl Into<String>) -> Expr {
        Expr::Literal(text.into())
    }

    pub fn int(value: i64) -> Expr {
        if value < 0 {
            Expr::literal(value.unsigned_abs().to_string()).unary(UnaryOp::Neg)
        } else {
            Expr::literal(value.to_string())
        }
    }

    pub fn call(function: &str, arguments: Vec<Expr>) -> Expr {
        Expr::Call(Box::new(Expr::name(function)), arguments)
    }

    pub fn unary(self, op: UnaryOp) -> Expr {
        Expr::Unary(op, Box::new(self))
    }

    pub fn binary(self, op: BinaryOp, right: Expr) -> Expr {
        Expr::Binary(op, Box::new(self), Box::new(right))
    }

    pub fn cast(self, ty: CType) -> Expr {
        Expr::Cast(ty, Box::new(self))
    }

    pub fn member(self, name: impl Into<String>) -> Expr {
        Expr::Member(Box::new(self), name.into())
    }

    pub fn index(self, index: Expr) -> Expr {
        Expr::Index(Box::new(self), Box::new(index))
    }

    pub fn assign(self, value: Expr) -> Expr {
        Expr::Assign(Box::new(self), Box::new(value))
    }

    pub fn conditional(self, then: Expr, otherwise: Expr) -> Expr {
        Expr::Conditional(Box::new(self), Box::new(then), Box::new(otherwise))
    }
}

#[derive(Clone, Debug, PartialEq)]
pub struct Declaration {
    pub is_static: bool,
    pub align: Option<u64>,
    pub ty: CType,
    pub name: String,
    pub init: Option<Expr>,
}

impl Declaration {
    pub fn local(ty: CType, name: impl Into<String>, init: Option<Expr>) -> Declaration {
        Declaration {
            is_static: false,
            align: None,
            ty,
            name: name.into(),
            init,
        }
    }
}

#[derive(Clone, Debug, PartialEq)]
pub enum Stmt {
    Declare(Declaration),
    Expr(Expr),
    Return(Option<Expr>),
    Block(Vec<Stmt>),
    If(Expr, Vec<Stmt>, Option<Vec<Stmt>>),
    While(Expr, Vec<Stmt>),
    DoWhile(Vec<Stmt>, Expr),
    For(Option<Box<Stmt>>, Option<Expr>, Option<Expr>, Vec<Stmt>),
    Switch(Expr, Vec<Stmt>),
    Case(Expr, Option<Expr>),
    Default,
    Label(String),
    Goto(String),
    ComputedGoto(Expr),
    Break,
    Continue,
}

impl Stmt {
    pub fn assign(place: Expr, value: Expr) -> Stmt {
        Stmt::Expr(place.assign(value))
    }

    pub fn call(function: &str, arguments: Vec<Expr>) -> Stmt {
        Stmt::Expr(Expr::call(function, arguments))
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Attribute {
    Packed,
    Aligned(u64),
}

#[derive(Clone, Debug, PartialEq)]
pub struct FieldDeclaration {
    pub ty: CType,
    pub name: String,
    pub bits: Option<u32>,
    pub attributes: Vec<Attribute>,
}

#[derive(Clone, Debug, PartialEq)]
pub struct Signature {
    pub is_static: bool,
    pub returns: CType,
    pub name: String,
    pub parameters: Vec<(CType, String)>,
}

#[derive(Clone, Debug, PartialEq)]
pub enum Item {
    Include(&'static str),
    Pragma(&'static str),
    Comment(String),
    Guard {
        condition: String,
        message: String,
    },
    RecordDeclaration(String),
    Record {
        tag: String,
        fields: Vec<FieldDeclaration>,
        attributes: Vec<Attribute>,
    },
    StaticAssert(Expr, &'static str),
    Function(Signature, Option<Vec<Stmt>>),
    Variable(Declaration),
    Verbatim(&'static str),
}

pub type Section = Vec<Item>;

impl CType {
    fn visit(&self, f: &mut dyn FnMut(&CType)) {
        f(self);
        match self {
            CType::Union(fields) => fields.iter().for_each(|(ty, _)| ty.visit(f)),
            CType::Qualified(_, ty) | CType::Pointer(ty) | CType::Array(ty, _) => ty.visit(f),
            CType::Function {
                returns,
                parameters,
                ..
            } => {
                returns.visit(f);
                parameters.iter().flatten().for_each(|ty| ty.visit(f));
            }
            CType::Void | CType::Named(_) | CType::BitInt { .. } | CType::Record(_) => {}
        }
    }
}

impl Expr {
    fn visit(&self, f: &mut dyn FnMut(&CType)) {
        match self {
            Expr::Name(_) | Expr::Literal(_) | Expr::String(_) | Expr::LabelAddress(_) => {}
            Expr::Unary(_, e) | Expr::SizeofValue(e) | Expr::Member(e, _) => e.visit(f),
            Expr::Binary(_, l, r) | Expr::Assign(l, r) | Expr::Index(l, r) => {
                l.visit(f);
                r.visit(f);
            }
            Expr::Conditional(c, t, e) => {
                c.visit(f);
                t.visit(f);
                e.visit(f);
            }
            Expr::Cast(ty, e) => {
                ty.visit(f);
                e.visit(f);
            }
            Expr::Call(callee, arguments) => {
                callee.visit(f);
                arguments.iter().for_each(|e| e.visit(f));
            }
            Expr::SizeofType(ty) | Expr::AlignofType(ty) | Expr::Offsetof(ty, _) => ty.visit(f),
            Expr::InitList(members) => members.iter().for_each(|(_, e)| e.visit(f)),
            Expr::StatementExpression(body, value) => {
                body.iter().for_each(|s| s.visit(f));
                value.visit(f);
            }
        }
    }
}

impl Declaration {
    fn visit(&self, f: &mut dyn FnMut(&CType)) {
        self.ty.visit(f);
        if let Some(init) = &self.init {
            init.visit(f);
        }
    }
}

impl Stmt {
    fn visit(&self, f: &mut dyn FnMut(&CType)) {
        let body = |body: &[Stmt], f: &mut dyn FnMut(&CType)| body.iter().for_each(|s| s.visit(f));
        match self {
            Stmt::Declare(declaration) => declaration.visit(f),
            Stmt::Expr(e) | Stmt::ComputedGoto(e) | Stmt::Return(Some(e)) => e.visit(f),
            Stmt::Block(b) => body(b, f),
            Stmt::If(c, t, e) => {
                c.visit(f);
                body(t, f);
                body(e.as_deref().unwrap_or_default(), f);
            }
            Stmt::While(c, b) | Stmt::DoWhile(b, c) | Stmt::Switch(c, b) => {
                c.visit(f);
                body(b, f);
            }
            Stmt::For(init, c, step, b) => {
                if let Some(init) = init {
                    init.visit(f);
                }
                c.iter().chain(step).for_each(|e| e.visit(f));
                body(b, f);
            }
            Stmt::Case(start, end) => {
                start.visit(f);
                end.iter().for_each(|e| e.visit(f));
            }
            Stmt::Return(None)
            | Stmt::Default
            | Stmt::Label(_)
            | Stmt::Goto(_)
            | Stmt::Break
            | Stmt::Continue => {}
        }
    }
}

impl Item {
    pub fn visit_types(&self, f: &mut dyn FnMut(&CType)) {
        match self {
            Item::Record { fields, .. } => fields.iter().for_each(|field| field.ty.visit(f)),
            Item::StaticAssert(e, _) => e.visit(f),
            Item::Function(signature, body) => {
                signature.returns.visit(f);
                signature.parameters.iter().for_each(|(ty, _)| ty.visit(f));
                body.iter().flatten().for_each(|s| s.visit(f));
            }
            Item::Variable(declaration) => declaration.visit(f),
            Item::Include(_)
            | Item::Pragma(_)
            | Item::Comment(_)
            | Item::Guard { .. }
            | Item::RecordDeclaration(_)
            | Item::Verbatim(_) => {}
        }
    }
}
