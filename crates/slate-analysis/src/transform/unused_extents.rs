use crate::def_use::captured;
use foldhash::HashSet;
use slate_parser::ast::{MacroExpansionId, NodeId, Span};
use slate_parser::ir::{
    ArrayExtent, BindingId, CaptureKind, Function, LayoutQuery, Parameters, Place, PlaceKind,
    Statement, Type, Value, ValueKind, VariableExtent, Visitor, walk_function_body_with_macros,
};

use super::PassContext;

pub(super) fn transform(function: &mut Function, cx: &mut PassContext) {
    let Some(body) = &mut function.body else {
        return;
    };
    let mut scan = Scan::default();
    walk_function_body_with_macros(body, &cx.module.macro_values, &mut scan);
    if scan.openmp || scan.temporaries.is_empty() {
        return;
    }
    if let Parameters::Prototype { fixed, .. } = &function.parameters {
        for parameter in fixed {
            scan.needed.extend(sizing(&parameter.value.ty));
        }
    }
    if let Some(ty) = &function.return_type {
        scan.needed.extend(captured(ty));
    }
    let unused: HashSet<BindingId> = scan
        .temporaries
        .into_iter()
        .filter(|id| !scan.needed.contains(id) && !cx.captured.contains(id))
        .collect();
    if unused.is_empty() {
        return;
    }
    let mut rewrite = Unbind {
        unused: &unused,
        retired: Vec::new(),
    };
    walk_function_body_with_macros(body, &cx.module.macro_values, &mut rewrite);
    if let Parameters::Prototype { fixed, .. } = &mut function.parameters {
        for parameter in fixed {
            if let Some(array) = &mut parameter.value.array
                && let ArrayExtent::Variable(extent) = &mut array.extent
            {
                unbind_extent(extent, &unused);
            }
            unbind(&mut parameter.value.ty, &unused);
        }
    }
    for (node, binding) in rewrite.retired {
        cx.module.c_types.bindings.remove(&binding);
        cx.retire([node]);
    }
}

#[derive(Default)]
struct Scan {
    temporaries: Vec<BindingId>,
    needed: HashSet<BindingId>,
    openmp: bool,
    depth: usize,
}

impl Scan {
    fn mention(&mut self, ty: &Type) {
        if self.depth != 0 {
            self.needed.extend(captured(ty));
        }
    }
}

impl Visitor for Scan {
    fn enter_expansion(&mut self, _: MacroExpansionId) {
        self.depth += 1;
    }

    fn leave_expansion(&mut self, _: MacroExpansionId) {
        self.depth -= 1;
    }

    fn enter_value_hole(&mut self, expansion: MacroExpansionId) {
        self.enter_expansion(expansion);
    }

    fn leave_value_hole(&mut self, expansion: MacroExpansionId) {
        self.leave_expansion(expansion);
    }

    fn enter_place_hole(&mut self, expansion: MacroExpansionId, _: &Place) {
        self.enter_expansion(expansion);
    }

    fn leave_place_hole(&mut self, expansion: MacroExpansionId) {
        self.leave_expansion(expansion);
    }

    fn binding(&mut self, binding: BindingId) {
        self.needed.insert(binding);
    }

    fn capture(&mut self, binding: BindingId, _: CaptureKind) {
        self.needed.insert(binding);
    }

    fn statement(&mut self, statement: &Statement) {
        match statement {
            Statement::Temporary {
                id,
                ty,
                initializer,
                unsequenced,
            } => {
                self.mention(ty);
                if self.depth == 0
                    && !unsequenced
                    && matches!(ty, Type::Numeric(_))
                    && initializer.as_ref().is_some_and(pure)
                {
                    self.temporaries.push(*id);
                }
            }
            Statement::Let(variable) => {
                self.mention(&variable.ty);
                self.needed.extend(sizing(&variable.ty));
            }
            Statement::NestedFunction(nested) => {
                for capture in &nested.captures {
                    self.needed.extend(captured(&capture.ty));
                }
            }
            Statement::OmpParallel(_) | Statement::OmpFor(_) => self.openmp = true,
            #[expect(
                slate::sensitive_wildcard,
                reason = "every other statement carries types only in its places and values"
            )]
            _ => {}
        }
    }

    fn value_kind(&mut self, kind: &ValueKind) {
        match kind {
            ValueKind::PointerOffset { element, .. }
            | ValueKind::PointerDifference { element, .. } => {
                self.needed.extend(sizing(element));
            }
            ValueKind::Call { signature, .. } => self.needed.extend(captured(signature)),
            ValueKind::LayoutQuery {
                query:
                    LayoutQuery::SizeOf { ty, .. }
                    | LayoutQuery::AlignOf { ty, .. }
                    | LayoutQuery::OffsetOf { ty, .. },
                ..
            } => self.needed.extend(sizing(ty)),
            ValueKind::Block(block) => {
                for capture in &block.captures {
                    self.needed.extend(captured(&capture.ty));
                }
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "every other value carries types only in its operands and its own type"
            )]
            _ => {}
        }
    }

    fn rewrite_value(&mut self, value: &mut Value) {
        self.mention(&value.ty);
    }

    fn rewrite_place(&mut self, place: &mut Place) {
        self.mention(&place.ty);
    }
}

fn sizing(ty: &Type) -> Vec<BindingId> {
    match ty {
        Type::Pointer { .. } | Type::BlockPointer { .. } => Vec::new(),
        Type::VariableArray { element, extent } => {
            let mut bindings = sizing(element);
            if let VariableExtent::Captured(binding) = extent {
                bindings.push(*binding);
            }
            bindings
        }
        Type::Array { element, .. } => sizing(element),
        #[expect(
            slate::sensitive_wildcard,
            reason = "any other type keeps every extent it names"
        )]
        _ => captured(ty),
    }
}

fn pure(value: &Value) -> bool {
    match &value.node.value {
        ValueKind::Constant(_) => true,
        ValueKind::Read {
            place,
            ordering: None,
        } => matches!(place.kind, PlaceKind::Binding(_)) && place.access.is_plain(),
        ValueKind::Copy { operand, .. } | ValueKind::Convert { operand, .. } => pure(operand),
        ValueKind::Arith { left, right, .. } => {
            matches!(value.ty, Type::Numeric(_)) && pure(left) && pure(right)
        }
        #[expect(
            slate::sensitive_wildcard,
            reason = "any value not proven free of effects keeps its extent"
        )]
        _ => false,
    }
}

fn unbind_extent(extent: &mut VariableExtent, unused: &HashSet<BindingId>) {
    if matches!(extent, VariableExtent::Captured(id) if unused.contains(id)) {
        *extent = VariableExtent::Unspecified;
    }
}

fn unbind(ty: &mut Type, unused: &HashSet<BindingId>) {
    match ty {
        Type::VariableArray { element, extent } => {
            unbind_extent(extent, unused);
            unbind(element, unused);
        }
        Type::Array { element, .. } => unbind(element, unused),
        Type::Pointer {
            pointee, space: _, ..
        } => unbind(pointee, unused),
        Type::BlockPointer { function } => unbind(function, unused),
        Type::Function {
            return_type,
            parameters,
            variadic: _,
            convention: _,
            ..
        } => {
            if let Some(ty) = return_type {
                unbind(ty, unused);
            }
            for ty in parameters {
                unbind(ty, unused);
            }
        }
        Type::Void
        | Type::Bool
        | Type::Numeric(_)
        | Type::Complex(_)
        | Type::Imaginary(_)
        | Type::FixedPoint(_)
        | Type::Vector { .. }
        | Type::VaList
        | Type::Sizeless(_)
        | Type::Defined(_) => {}
    }
}

struct Unbind<'a> {
    unused: &'a HashSet<BindingId>,
    retired: Vec<(NodeId, BindingId)>,
}

impl Visitor for Unbind<'_> {
    fn rewrite_value(&mut self, value: &mut Value) {
        unbind(&mut value.ty, self.unused);
        match &mut value.node.value {
            ValueKind::PointerOffset { element, .. }
            | ValueKind::PointerDifference { element, .. } => unbind(element, self.unused),
            ValueKind::LayoutQuery {
                query:
                    LayoutQuery::SizeOf { ty, .. }
                    | LayoutQuery::AlignOf { ty, .. }
                    | LayoutQuery::OffsetOf { ty, .. },
                ..
            } => unbind(ty, self.unused),
            #[expect(
                slate::sensitive_wildcard,
                reason = "every other value that names an extent keeps it"
            )]
            _ => {}
        }
    }

    fn rewrite_place(&mut self, place: &mut Place) {
        unbind(&mut place.ty, self.unused);
    }

    fn rewrite_statement(&mut self, statement: &mut Statement) {
        match statement {
            Statement::Let(variable) => unbind(&mut variable.ty, self.unused),
            Statement::Temporary { ty, .. } => unbind(ty, self.unused),
            #[expect(
                slate::sensitive_wildcard,
                reason = "every other statement carries types only in its places and values"
            )]
            _ => {}
        }
    }

    fn rewrite_statement_list(&mut self, body: &mut Vec<Span<Statement>>) {
        body.retain(|statement| {
            let Statement::Temporary { id, .. } = &statement.value else {
                return true;
            };
            if !self.unused.contains(id) {
                return true;
            }
            self.retired.push((statement.id, *id));
            false
        });
    }
}
