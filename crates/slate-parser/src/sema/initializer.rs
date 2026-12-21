use std::rc::Rc;

use super::ctype::convert::ConversionContext;
use super::ctype::{CTypeKind, Extent, QualType};
use super::expression::Lowerer;
use super::hir::{ExprId, InitializerPlan, Planned, Site, Write};
use super::numeric::ResolveError;
use super::operand::Operand;
use super::types::{Elaborator, TypeResolver};
use crate::ast::{Designator, Expr, ExprKind, Initializer, InitializerItem, Span};
use crate::const_expr::{Encoding, StringLiteral, wrap_to_width};
use crate::ir::*;

#[derive(Clone)]
enum Shape {
    Scalar,
    Struct(Vec<Field>),
    Union(Vec<Field>),
    Array {
        element: Type,
        length: Option<u64>,
        vector: bool,
    },
}

#[derive(Clone)]
enum Entry {
    Leaf(Value),
    Sub(Builder),
}

#[derive(Clone)]
struct Builder {
    ty: Type,
    shape: Shape,
    members: Vec<(AggregateTarget, Entry)>,
    frontier: u64,
    tail_disjoint: bool,
}

type Step = (AggregateTarget, Type);

type Path = Vec<(AggregateTarget, QualType)>;

pub(super) type RecordedPlan = Result<Rc<InitializerPlan>, ResolveError>;

#[derive(Clone, Copy)]
pub(super) enum InitializerSource<'e> {
    Initializer(&'e Initializer),
    CompoundLiteral(&'e [InitializerItem]),
}

struct Planner {
    writes: Vec<Write>,
    check: bool,
}

impl Planner {
    fn write(&mut self, path: &[(AggregateTarget, QualType)], value: Planned) {
        self.writes.push(Write {
            path: path.to_vec(),
            value,
        });
    }
}

fn initializable(field: &Field) -> bool {
    field.name.is_some() || field.bit_width.is_none()
}

fn is_flexible(field: &Field) -> bool {
    matches!(field.ty, Type::Array { length: None, .. })
}

fn bounds(target: AggregateTarget) -> (u64, u64) {
    match target {
        AggregateTarget::Field(index) => (index as u64, index as u64),
        AggregateTarget::Index(index) => (index, index),
        AggregateTarget::Range { start, end } => (start, end),
    }
}

fn cover(start: u64, end: u64) -> AggregateTarget {
    if start == end {
        AggregateTarget::Index(start)
    } else {
        AggregateTarget::Range { start, end }
    }
}

fn last_position(target: AggregateTarget) -> AggregateTarget {
    match target {
        AggregateTarget::Range { end, .. } => AggregateTarget::Index(end),
        other => other,
    }
}

fn sized(ty: &Type) -> Result<Type, ResolveError> {
    match ty {
        Type::Array { length: None, .. } => Err(ResolveError::Unimplemented(
            "flexible array member initializer",
        )),
        _ => Ok(ty.clone()),
    }
}

fn shape_full(shape: &Shape, next: u64, members: usize) -> bool {
    match shape {
        Shape::Struct(fields) => !fields.iter().skip(next as usize).any(initializable),
        Shape::Union(fields) => members > 0 || !fields.iter().any(initializable),
        Shape::Array { length, .. } => length.is_some_and(|length| next >= length),
        Shape::Scalar => true,
    }
}

fn shape_next_target(shape: &Shape, next: u64) -> Result<Step, ResolveError> {
    match shape {
        Shape::Struct(fields) | Shape::Union(fields) => fields
            .iter()
            .enumerate()
            .skip(next as usize)
            .find(|(_, field)| initializable(field))
            .map(|(index, field)| (AggregateTarget::Field(index), field.ty.clone()))
            .ok_or(ResolveError::Rejected("excess elements in initializer")),
        Shape::Array { element, .. } => Ok((AggregateTarget::Index(next), sized(element)?)),
        Shape::Scalar => Err(ResolveError::Rejected("initializer list for scalar")),
    }
}

fn fresh_entry(
    entry: &Entry,
    inherit: &mut impl FnMut(crate::ast::NodeId, crate::ast::NodeId),
) -> Entry {
    struct FreshIds<'a, F>(&'a mut F);
    impl<F: FnMut(crate::ast::NodeId, crate::ast::NodeId)> FreshIds<'_, F> {
        fn id(&mut self, id: &mut crate::ast::NodeId) {
            let old = *id;
            let fresh = crate::ast::NodeId::next();
            (self.0)(old, fresh);
            *id = fresh;
        }
    }
    impl<F: FnMut(crate::ast::NodeId, crate::ast::NodeId)> Visitor for FreshIds<'_, F> {
        fn rewrite_place(&mut self, place: &mut Place) {
            self.id(&mut place.id);
        }
        fn rewrite_value(&mut self, value: &mut Value) {
            self.id(&mut value.node.id);
        }
        fn rewrite_statement_list(&mut self, body: &mut Vec<Span<Statement>>) {
            for statement in body {
                self.id(&mut statement.id);
            }
        }
    }
    match entry {
        Entry::Leaf(value) => {
            let mut copy = value.clone();
            walk_value(&mut copy, &mut FreshIds(inherit));
            Entry::Leaf(copy)
        }
        Entry::Sub(builder) => Entry::Sub(Builder {
            ty: builder.ty.clone(),
            shape: builder.shape.clone(),
            members: builder
                .members
                .iter()
                .map(|(target, entry)| (*target, fresh_entry(entry, inherit)))
                .collect(),
            frontier: builder.frontier,
            tail_disjoint: builder.tail_disjoint,
        }),
    }
}

impl Builder {
    fn split_out(
        &mut self,
        start: u64,
        end: u64,
        inherit: &mut impl FnMut(crate::ast::NodeId, crate::ast::NodeId),
    ) {
        let members = std::mem::take(&mut self.members);
        for (target, entry) in members {
            let (existing_start, existing_end) = bounds(target);
            let straddles = matches!(
                target,
                AggregateTarget::Index(_) | AggregateTarget::Range { .. }
            ) && existing_start <= end
                && start <= existing_end
                && !(start <= existing_start && existing_end <= end);
            if !straddles {
                self.members.push((target, entry));
                continue;
            }
            if existing_start < start {
                self.members.push((
                    cover(existing_start, start - 1),
                    fresh_entry(&entry, inherit),
                ));
            }
            self.members.push((
                cover(existing_start.max(start), existing_end.min(end)),
                fresh_entry(&entry, inherit),
            ));
            if existing_end > end {
                self.members.push((cover(end + 1, existing_end), entry));
            }
        }
    }

    fn contains(&self, position: usize, start: u64, end: u64) -> bool {
        let (existing_start, existing_end) = bounds(self.members[position].0);
        start <= existing_start && existing_end <= end
    }

    fn append(&mut self, target: AggregateTarget, entry: Entry) {
        self.frontier = self.frontier.max(bounds(target).1 + 1);
        self.members.push((target, entry));
    }

    fn write(
        &mut self,
        target: AggregateTarget,
        entry: Entry,
        inherit: &mut impl FnMut(crate::ast::NodeId, crate::ast::NodeId),
    ) {
        let (start, end) = bounds(target);
        let indexed = !matches!(target, AggregateTarget::Field(_));
        self.tail_disjoint = indexed && start >= self.frontier;
        if self.tail_disjoint {
            self.append(target, entry);
            return;
        }
        if matches!(self.shape, Shape::Union(_)) {
            self.members.clear();
            self.members.push((target, entry));
            return;
        }
        self.split_out(start, end, inherit);
        self.members.retain(|(existing, _)| {
            let (existing_start, existing_end) = bounds(*existing);
            !(start <= existing_start && existing_end <= end)
        });
        self.members.push((target, entry));
        if indexed {
            self.frontier = self.frontier.max(end + 1);
        }
    }

    fn partitions(
        &mut self,
        target: AggregateTarget,
        fresh: &Builder,
        inherit: &mut impl FnMut(crate::ast::NodeId, crate::ast::NodeId),
    ) -> Result<Vec<usize>, ResolveError> {
        let indexed = !matches!(target, AggregateTarget::Field(_));
        if indexed
            && self.tail_disjoint
            && self.members.last().is_some_and(|(last, _)| *last == target)
        {
            let last = self.members.len() - 1;
            self.decompose(last, fresh)?;
            return Ok(vec![last]);
        }
        self.tail_disjoint = indexed && bounds(target).0 >= self.frontier;
        if self.tail_disjoint {
            self.append(target, Entry::Sub(fresh.clone()));
            return Ok(vec![self.members.len() - 1]);
        }
        if matches!(self.shape, Shape::Union(_)) {
            if self.members.iter().any(|(existing, _)| *existing != target) {
                self.members.clear();
            }
            if self.members.is_empty() {
                self.members.push((target, Entry::Sub(fresh.clone())));
            }
        } else if !indexed {
            if !self.members.iter().any(|(existing, _)| *existing == target) {
                self.members.push((target, Entry::Sub(fresh.clone())));
            }
        } else {
            let (start, end) = bounds(target);
            self.split_out(start, end, inherit);
            let mut covered: Vec<(u64, u64)> = (0..self.members.len())
                .filter(|&position| self.contains(position, start, end))
                .map(|position| bounds(self.members[position].0))
                .collect();
            covered.sort_unstable();
            let mut open = start;
            let mut gaps = Vec::new();
            for (covered_start, covered_end) in covered {
                if open < covered_start {
                    gaps.push((open, covered_start - 1));
                }
                open = covered_end + 1;
            }
            if open <= end {
                gaps.push((open, end));
            }
            for (gap_start, gap_end) in gaps {
                self.append(cover(gap_start, gap_end), Entry::Sub(fresh.clone()));
            }
        }
        let (start, end) = bounds(target);
        let mut positions: Vec<usize> = (0..self.members.len())
            .filter(|&position| self.contains(position, start, end))
            .collect();
        positions.sort_by_key(|&position| bounds(self.members[position].0).0);
        for &position in &positions {
            self.decompose(position, fresh)?;
        }
        Ok(positions)
    }

    fn decompose(&mut self, position: usize, fresh: &Builder) -> Result<(), ResolveError> {
        let Entry::Leaf(value) = &self.members[position].1 else {
            return Ok(());
        };
        let (ValueKind::CodeUnits(units), Shape::Array { element, .. }) =
            (&value.node.value, &fresh.shape)
        else {
            return Err(ResolveError::Unimplemented(
                "designator into initialized scalar or copied aggregate",
            ));
        };
        let (width, signed) = element.integer_bits().ok_or(ResolveError::Internal(
            "string initializer for non-integer elements",
        ))?;
        let mut sub = fresh.clone();
        for (index, unit) in units.iter().enumerate() {
            let unit = wrap_to_width(u64::from(*unit), width, signed);
            let number = if signed {
                Number::SignedInteger(unit.into())
            } else {
                Number::Integer((unit as u64).into())
            };
            sub.append(
                AggregateTarget::Index(index as u64),
                Entry::Leaf(Value {
                    ty: element.clone(),
                    node: value.node.derive(ValueKind::Constant(number)),
                }),
            );
        }
        self.members[position].1 = Entry::Sub(sub);
        Ok(())
    }

    fn place(
        &mut self,
        path: &[(AggregateTarget, QualType)],
        entry: &Entry,
        consumed: &mut bool,
        open: bool,
        fresh: &impl Fn(QualType) -> Result<Builder, ResolveError>,
        inherit: &mut impl FnMut(crate::ast::NodeId, crate::ast::NodeId),
    ) -> Result<(), ResolveError> {
        let [(target, c), rest @ ..] = path else {
            return Err(ResolveError::Internal("empty initializer path"));
        };
        if rest.is_empty() && !open {
            let value = if *consumed {
                fresh_entry(entry, inherit)
            } else {
                *consumed = true;
                entry.clone()
            };
            self.write(*target, value, inherit);
            return Ok(());
        }
        if rest.is_empty() {
            self.partitions(*target, &fresh(*c)?, inherit)?;
            return Ok(());
        }
        for position in self.partitions(*target, &fresh(*c)?, inherit)? {
            let Entry::Sub(sub) = &mut self.members[position].1 else {
                return Err(ResolveError::Internal("initializer path through a leaf"));
            };
            sub.place(rest, entry, consumed, open, fresh, inherit)?;
        }
        Ok(())
    }

    fn finish(mut self, anchor: &Site) -> Result<Value, ResolveError> {
        self.members.sort_by_key(|(target, _)| bounds(*target).0);
        let covered: u64 = self
            .members
            .iter()
            .map(|(target, _)| {
                let (start, end) = bounds(*target);
                end - start + 1
            })
            .sum();
        let (ty, zero_fill) = match &self.shape {
            Shape::Struct(fields) => {
                let flexible = self
                    .members
                    .iter()
                    .filter(|(target, _)| {
                        matches!(target, AggregateTarget::Field(index) if is_flexible(&fields[*index]))
                    })
                    .count() as u64;
                let required = fields
                    .iter()
                    .filter(|field| initializable(field) && !is_flexible(field))
                    .count() as u64;
                (self.ty.clone(), covered - flexible < required)
            }
            Shape::Union(_) => (self.ty.clone(), false),
            Shape::Array {
                element,
                length,
                vector,
            } => {
                let length = match length {
                    Some(length) => *length,
                    None => self
                        .members
                        .last()
                        .map_or(0, |(target, _)| bounds(*target).1 + 1),
                };
                let ty = if *vector {
                    self.ty.clone()
                } else {
                    Type::Array {
                        element: Box::new(element.clone()),
                        length: Some(length),
                    }
                };
                (ty, covered < length)
            }
            Shape::Scalar => (self.ty.clone(), true),
        };
        let mut members = Vec::new();
        for (target, entry) in self.members {
            let value = match entry {
                Entry::Leaf(value) => value,
                Entry::Sub(builder) => builder.finish(anchor)?,
            };
            members.push(AggregateMember { target, value });
        }
        Ok(Value {
            ty,
            node: anchor
                .clone()
                .derive(ValueKind::Aggregate { members, zero_fill }),
        })
    }
}

pub(super) struct ElementError {
    pub(super) at: Option<Span<()>>,
    pub(super) error: ResolveError,
}

impl From<ResolveError> for ElementError {
    fn from(error: ResolveError) -> Self {
        Self { at: None, error }
    }
}

struct Walk {
    c: QualType,
    path: Path,
    shape: Shape,
    next: u64,
    reach: u64,
    written: bool,
}

impl Walk {
    fn full(&self) -> bool {
        shape_full(&self.shape, self.next, usize::from(self.written))
    }

    fn advance(&mut self, target: AggregateTarget) {
        self.next = bounds(target).1 + 1;
        self.reach = self.reach.max(self.next);
        self.written = true;
    }

    fn child(&self, target: AggregateTarget, c: QualType) -> Path {
        let mut path = self.path.clone();
        path.push((target, c));
        path
    }
}

impl TypeResolver {
    pub(super) fn kind(&self, ty: &Type) -> Option<&TypeDefinitionKind> {
        match ty {
            Type::Defined(id) => self.definitions.get(id.0 as usize).map(|d| &d.kind),
            _ => None,
        }
    }

    fn initializes_whole(&self, value: QualType, target: QualType) -> bool {
        self.ctypes.compatible_unqualified(
            self.ctypes.unqualified_view(value),
            self.ctypes.unqualified_view(target),
        )
    }

    fn walk(&self, c: QualType, path: Path) -> Result<Walk, ResolveError> {
        Ok(Walk {
            c,
            path,
            shape: self.shape(&self.ir_type(c))?,
            next: 0,
            reach: 0,
            written: false,
        })
    }

    fn subobject_type(
        &self,
        c: QualType,
        target: AggregateTarget,
    ) -> Result<QualType, ResolveError> {
        match (self.ctypes.canonical_kind(c), target) {
            (CTypeKind::Record { id, .. }, AggregateTarget::Field(index)) => self
                .record_fields
                .get(id)
                .and_then(|fields| fields.get(index))
                .copied()
                .ok_or(ResolveError::Internal("missing initializer field type")),
            (
                CTypeKind::Vector {
                    scalable: Some("svbool_t"),
                    ..
                },
                _,
            ) => Err(ResolveError::Rejected(
                "braced initializer for a fixed-length svbool_t, whose lanes gcc packs one bit per element",
            )),
            (
                CTypeKind::Vector {
                    element,
                    scalable: _,
                    ..
                },
                _,
            ) => Ok(*element),
            (
                CTypeKind::Array { .. },
                AggregateTarget::Index(_) | AggregateTarget::Range { .. },
            ) => self
                .ctypes
                .element(c)
                .map(|(element, _)| element)
                .ok_or(ResolveError::Internal("missing initializer element type")),
            _ => Err(ResolveError::Internal("invalid initializer subobject")),
        }
    }

    pub(super) fn unaliased(&self, ty: &Type) -> Type {
        let mut ty = ty.clone();
        while let Some(TypeDefinitionKind::Alias(inner)) = self.kind(&ty) {
            ty = inner.clone();
        }
        ty
    }

    fn shape(&self, ty: &Type) -> Result<Shape, ResolveError> {
        let ty = self.unaliased(ty);
        if let Type::Array { element, length } = &ty {
            return Ok(Shape::Array {
                element: (**element).clone(),
                length: *length,
                vector: false,
            });
        }
        if let Type::Vector {
            element,
            lanes,
            scalable: _,
            ..
        } = &ty
        {
            return Ok(Shape::Array {
                element: Type::Numeric(*element),
                length: Some(u64::from(*lanes)),
                vector: true,
            });
        }
        match self.kind(&ty) {
            Some(TypeDefinitionKind::Record { kind, fields, .. }) => {
                let fields = fields
                    .as_ref()
                    .ok_or(ResolveError::Rejected("initializer for incomplete record"))?
                    .iter()
                    .map(|field| field.value.clone())
                    .collect();
                Ok(match kind {
                    RecordKind::Struct => Shape::Struct(fields),
                    RecordKind::Union => Shape::Union(fields),
                })
            }
            _ => Ok(Shape::Scalar),
        }
    }
}

impl Elaborator<'_> {
    fn array_index(&mut self, expr: &Expr, length: Option<u64>) -> Result<u64, ResolveError> {
        let index = self
            .constant_integer(expr)
            .ok()
            .and_then(|index| u64::try_from(index).ok())
            .ok_or(ResolveError::Rejected(
                "non-constant or negative array designator",
            ))?;
        if length.is_some_and(|length| index >= length) {
            return Err(ResolveError::Rejected("array designator out of range"));
        }
        Ok(index)
    }

    fn designator_step(
        &mut self,
        shape: &Shape,
        designator: &Designator,
    ) -> Result<Vec<Step>, ResolveError> {
        match (shape, designator) {
            (Shape::Struct(fields) | Shape::Union(fields), Designator::Field(name)) => self
                .field_path(fields, &name.value)
                .ok_or(ResolveError::Rejected("unknown field designator")),
            (
                Shape::Array {
                    element, length, ..
                },
                Designator::Array(index),
            ) => {
                let index = self.array_index(index, *length)?;
                Ok(vec![(AggregateTarget::Index(index), sized(element)?)])
            }
            (
                Shape::Array {
                    element, length, ..
                },
                Designator::ArrayRange { start, end },
            ) => {
                let start = self.array_index(start, *length)?;
                let end = self.array_index(end, *length)?;
                if end < start {
                    return Err(ResolveError::Rejected("empty designated range"));
                }
                Ok(vec![(cover(start, end), sized(element)?)])
            }
            _ => Err(ResolveError::Rejected(
                "designator does not match aggregate type",
            )),
        }
    }

    fn field_path(&self, fields: &[Field], name: &str) -> Option<Vec<Step>> {
        for (index, field) in fields.iter().enumerate() {
            let step = (AggregateTarget::Field(index), field.ty.clone());
            if field.name.as_deref() == Some(name) {
                return Some(vec![step]);
            }
            if field.name.is_none()
                && field.bit_width.is_none()
                && let Ok(Shape::Struct(inner) | Shape::Union(inner)) = self.shape(&field.ty)
                && let Some(path) = self.field_path(&inner, name)
            {
                return Some([vec![step], path].concat());
            }
        }
        None
    }

    fn designator_steps(
        &mut self,
        ty: &Type,
        designators: &[Designator],
    ) -> Result<Vec<Step>, ResolveError> {
        let mut steps: Vec<Step> = Vec::new();
        let mut current = ty.clone();
        for designator in designators {
            let shape = self.shape(&current)?;
            let resolved = self.designator_step(&shape, designator)?;
            current = resolved
                .last()
                .map(|(_, ty)| ty.clone())
                .ok_or(ResolveError::Internal("empty designator path"))?;
            steps.extend(resolved);
        }
        if steps.is_empty() {
            return Err(ResolveError::Internal("empty designator list"));
        }
        Ok(steps)
    }

    pub(super) fn inferred_array_length(
        &mut self,
        element: QualType,
        items: &[InitializerItem],
    ) -> Result<u64, ResolveError> {
        if let [item] = items
            && item.designators.is_empty()
            && let Initializer::Expr(expr) = &item.value
            && let Some(literal) = string_literal(expr)
            && self.ctypes.is_integer(element)
            && let Some((_, Extent::Fixed(length))) = {
                let string = self.string_type(literal);
                self.ctypes.element(string)
            }
        {
            return Ok(length);
        }
        let c = self.ctypes.qual(CTypeKind::Array {
            element,
            extent: Extent::Incomplete,
        });
        let mut planner = Planner {
            writes: Vec::new(),
            check: false,
        };
        let mut walk = self.walk(c, Vec::new())?;
        self.walk_fill(&mut planner, &mut walk, items, &mut 0, true, false)
            .map_err(|error| error.error)?;
        Ok(walk.reach)
    }

    pub(super) fn complete_compound_literal(
        &mut self,
        e: &Expr,
        c: QualType,
        source: InitializerSource<'_>,
        storage: StorageDuration,
        register: bool,
        alignment: Option<u64>,
    ) -> Result<(), ElementError> {
        use super::hir::{CompoundLiteral, ExprKind};

        let missing = ResolveError::Internal("compound literal without a HIR node");
        let id = self.recorded_expr(e.id).ok_or(missing.clone())?;
        let (evaluations, early) = match &mut self.hir[id].kind {
            ExprKind::CompoundLiteral(_) => return Ok(()),
            ExprKind::PendingCompoundLiteral(pending) => (
                std::mem::take(&mut pending.evaluations),
                pending.plan.as_ref().ok().cloned(),
            ),
            _ => return Err(missing.into()),
        };
        let plan = early.map_or_else(|| self.initializer_plan(c, source), Ok);
        let (plan, result) = match plan {
            Ok(plan) => (Ok(plan), Ok(())),
            Err(error) => (Err(error.error.clone()), Err(error)),
        };
        self.hir[id].kind = ExprKind::CompoundLiteral(Box::new(CompoundLiteral {
            evaluations,
            register,
            storage,
            alignment,
            plan,
        }));
        result
    }

    pub(super) fn compound_literal_storage(&self, e: &Expr) -> Option<StorageDuration> {
        match &self.hir[self.recorded_expr(e.id)?].kind {
            super::hir::ExprKind::CompoundLiteral(literal) => Some(literal.storage),
            _ => None,
        }
    }

    pub(super) fn initializer_plan(
        &mut self,
        c: QualType,
        source: InitializerSource<'_>,
    ) -> Result<Rc<InitializerPlan>, ElementError> {
        let mut planner = Planner {
            writes: Vec::new(),
            check: true,
        };
        match source {
            InitializerSource::Initializer(initializer) => {
                self.plan_initializer(&mut planner, &[], c, initializer)?;
            }
            InitializerSource::CompoundLiteral(items) => {
                self.plan_braced(&mut planner, &[], c, items)?;
            }
        }
        Ok(Rc::new(InitializerPlan {
            writes: planner.writes,
        }))
    }

    fn plan_initializer(
        &mut self,
        planner: &mut Planner,
        path: &[(AggregateTarget, QualType)],
        c: QualType,
        initializer: &Initializer,
    ) -> Result<(), ElementError> {
        match initializer {
            Initializer::List(items) => self.plan_braced(planner, path, c, items),
            Initializer::Expr(expr) => {
                if let Some((target, items)) = self.array_compound_literal(c, expr) {
                    return self.plan_braced(planner, path, target, items);
                }
                let ty = self.ir_type(c);
                if matches!(self.shape(&ty)?, Shape::Array { .. })
                    && self.string_array(expr, &ty)?.is_some()
                {
                    self.plan_code_units(planner, path, expr, c)?;
                    return Ok(());
                }
                self.plan_element(planner, path, expr, c)
            }
        }
    }

    fn array_compound_literal<'e>(
        &mut self,
        c: QualType,
        e: &'e Expr,
    ) -> Option<(QualType, &'e [InitializerItem])> {
        let ExprKind::CompoundLiteral { initializer, .. } = &e.value else {
            return None;
        };
        let literal = self.expression_type(e).ok()?;
        let literal = self.ctypes.unqualified(literal);
        let target = self.ctypes.unqualified(c);
        if !self.ctypes.is_array(target) || !self.ctypes.compatible(target, literal) {
            return None;
        }
        let complete = matches!(self.ctypes.element(target), Some((_, Extent::Fixed(_))));
        let target = if complete {
            c
        } else {
            literal.with(self.ctypes.quals(c))
        };
        Some((target, initializer))
    }

    fn plan_braced(
        &mut self,
        planner: &mut Planner,
        path: &[(AggregateTarget, QualType)],
        c: QualType,
        items: &[InitializerItem],
    ) -> Result<(), ElementError> {
        let ty = self.ir_type(c);
        let shape = self.shape(&ty)?;
        if let (Type::Complex(_), [real, imaginary]) = (self.unaliased(&ty), items)
            && real.designators.is_empty()
            && imaginary.designators.is_empty()
        {
            let component = self.ctypes.arithmetic_component(c);
            let parts = [
                self.complex_part(component, &real.value)?,
                self.complex_part(component, &imaginary.value)?,
            ];
            planner.write(path, Planned::Complex { c, parts });
            return Ok(());
        }
        if matches!(shape, Shape::Scalar) {
            return match items {
                [] => {
                    planner.write(path, Planned::Braced(c));
                    Ok(())
                }
                [first, ..] if first.designators.is_empty() => {
                    self.plan_initializer(planner, path, c, &first.value)
                }
                _ => {
                    Err(ResolveError::Rejected("designator in initializer for scalar type").into())
                }
            };
        }
        if let (
            Shape::Array { .. },
            [
                InitializerItem {
                    designators,
                    value: Initializer::Expr(expr),
                },
            ],
        ) = (&shape, items)
            && designators.is_empty()
            && self.string_array(expr, &ty)?.is_some()
        {
            self.plan_code_units(planner, path, expr, c)?;
            return Ok(());
        }
        planner.write(path, Planned::Braced(c));
        let mut walk = self.walk(c, path.to_vec())?;
        self.walk_fill(planner, &mut walk, items, &mut 0, true, false)
    }

    fn complex_part(&mut self, c: QualType, value: &Initializer) -> Result<ExprId, ElementError> {
        match value {
            Initializer::Expr(expr) => self.converted_element(expr, c),
            Initializer::List(items) => match items.as_slice() {
                [first, ..] if first.designators.is_empty() => self.complex_part(c, &first.value),
                [] => Err(ResolveError::Unimplemented("empty braces for complex component").into()),
                _ => {
                    Err(ResolveError::Rejected("designator in initializer for scalar type").into())
                }
            },
        }
    }

    fn plan_code_units(
        &mut self,
        planner: &mut Planner,
        path: &[(AggregateTarget, QualType)],
        expr: &Expr,
        c: QualType,
    ) -> Result<(), ElementError> {
        if planner.check {
            let literal = self.place_id(expr)?;
            planner.write(path, Planned::CodeUnits { literal, c });
        }
        Ok(())
    }

    fn plan_element(
        &mut self,
        planner: &mut Planner,
        path: &[(AggregateTarget, QualType)],
        expr: &Expr,
        to: QualType,
    ) -> Result<(), ElementError> {
        if planner.check {
            let converted = self.converted_element(expr, to)?;
            planner.write(path, Planned::Element(converted));
        }
        Ok(())
    }

    fn converted_element(&mut self, expr: &Expr, to: QualType) -> Result<ExprId, ElementError> {
        let at = |error| ElementError {
            at: Some(expr.derive(())),
            error,
        };
        let from = self.operand_type(expr).map_err(at)?;
        let conversion = self
            .record_conversion(expr, from, to, ConversionContext::Assign)
            .map_err(at)?;
        let step = super::typer::Step {
            kind: super::typer::StepKind::Cast(conversion.kind),
            to: self.ctypes.unqualified(to),
            reason: ConversionReason::Assign,
        };
        self.operand_id(expr, vec![step])
            .map_err(|error| error.at(expr.expansion))
            .map_err(at)
    }

    fn walk_fill(
        &mut self,
        planner: &mut Planner,
        walk: &mut Walk,
        items: &[InitializerItem],
        index: &mut usize,
        braced: bool,
        pending: bool,
    ) -> Result<(), ElementError> {
        let mut pending = pending;
        while *index < items.len() {
            let designators = &items[*index].designators;
            if !designators.is_empty() && !pending {
                if !braced {
                    break;
                }
                let ty = self.ir_type(walk.c);
                let steps = self.designator_steps(&ty, designators)?;
                let designated = walk.path.clone();
                self.walk_place(planner, walk, designated, &steps, items, index)?;
                continue;
            }
            if walk.full() {
                if !braced {
                    break;
                }
                *index += 1;
                pending = false;
                continue;
            }
            let (target, _) = shape_next_target(&walk.shape, walk.next)?;
            let c = self.subobject_type(walk.c, target)?;
            let path = walk.child(target, c);
            *index = self.walk_item(planner, &path, c, items, *index)?;
            pending = false;
            walk.advance(target);
        }
        Ok(())
    }

    fn walk_place(
        &mut self,
        planner: &mut Planner,
        walk: &mut Walk,
        mut designated: Path,
        steps: &[Step],
        items: &[InitializerItem],
        index: &mut usize,
    ) -> Result<(), ElementError> {
        let (target, _) = steps
            .first()
            .cloned()
            .ok_or(ResolveError::Internal("empty designator path"))?;
        let c = self.subobject_type(walk.c, target)?;
        designated.push((target, c));
        if steps.len() == 1 {
            *index = self.walk_item(planner, &designated, c, items, *index)?;
        } else {
            let mut sub = self.walk(c, walk.child(last_position(target), c))?;
            self.walk_place(planner, &mut sub, designated, &steps[1..], items, index)?;
            self.walk_fill(planner, &mut sub, items, index, false, false)?;
        }
        walk.advance(target);
        Ok(())
    }

    fn walk_item(
        &mut self,
        planner: &mut Planner,
        path: &[(AggregateTarget, QualType)],
        c: QualType,
        items: &[InitializerItem],
        index: usize,
    ) -> Result<usize, ElementError> {
        let expr = match &items[index].value {
            Initializer::List(inner) => {
                if planner.check {
                    self.plan_braced(planner, path, c, inner)?;
                }
                return Ok(index + 1);
            }
            Initializer::Expr(expr) => expr,
        };
        let ty = self.ir_type(c);
        let shape = self.shape(&ty)?;
        if matches!(shape, Shape::Array { .. }) && self.string_array(expr, &ty)?.is_some() {
            self.plan_code_units(planner, path, expr, c)?;
            return Ok(index + 1);
        }
        let value = match self.operand_type(expr) {
            Ok(value) => Some(value),
            Err(error) if planner.check => {
                return Err(ElementError {
                    at: Some(expr.derive(())),
                    error,
                });
            }
            Err(_) => None,
        };
        let whole = match shape {
            Shape::Scalar => true,
            Shape::Struct(_) | Shape::Union(_) => {
                value.is_some_and(|value| self.initializes_whole(value, c))
            }
            Shape::Array { vector, .. } => {
                vector && value.is_some_and(|value| self.initializes_whole(value, c))
            }
        };
        if whole {
            self.plan_element(planner, path, expr, c)?;
            return Ok(index + 1);
        }
        let mut sub = self.walk(c, path.to_vec())?;
        let reached = if sub.full() {
            planner.write(path, Planned::Open(c));
            index + 1
        } else {
            index
        };
        let mut next = index;
        self.walk_fill(planner, &mut sub, items, &mut next, false, true)?;
        Ok(reached.max(next))
    }

    fn string_array<'e>(
        &mut self,
        e: &'e Expr,
        ty: &Type,
    ) -> Result<Option<&'e StringLiteral>, ResolveError> {
        let Some(literal) = string_literal(e) else {
            return Ok(None);
        };
        let Type::Array { element, .. } = ty else {
            return Ok(None);
        };
        let Type::Numeric(NumericType::Integer {
            width,
            signed,
            bit_precise: false,
        }) = element.as_ref()
        else {
            return Ok(None);
        };
        let literal_c = self.string_type(literal);
        let Type::Array {
            element: literal_element,
            ..
        } = self.ir_type(literal_c)
        else {
            return Err(ResolveError::Internal("string literal type"));
        };
        let any_signedness = matches!(literal.encoding, Encoding::Plain | Encoding::Utf8);
        let compatible = matches!(
            literal_element.as_ref(),
            Type::Numeric(NumericType::Integer {
                width: literal_width,
                signed: literal_signed,
                ..
            }) if width == literal_width && (any_signedness || signed == literal_signed)
        );
        if !compatible {
            return Err(ResolveError::Rejected(
                "string literal initializer for incompatible array element",
            ));
        }
        Ok(Some(literal))
    }
}

impl TypeResolver {
    pub(super) fn constant_lanes(
        &self,
        vector: &Value,
        anchor: &Site,
    ) -> Result<Vec<Value>, ResolveError> {
        let Type::Vector {
            element,
            lanes,
            scalable: None,
        } = vector.ty
        else {
            return Err(ResolveError::Rejected("nonconstant vector lanes"));
        };
        (0..u64::from(lanes))
            .map(|index| {
                constant_projection(
                    self,
                    vector.clone(),
                    AggregateTarget::Index(index),
                    Type::Numeric(element),
                    anchor,
                )
            })
            .collect()
    }

    pub(super) fn constant_component(
        &mut self,
        site: &Site,
        operand: Operand,
        imaginary: bool,
    ) -> Result<Operand, ResolveError> {
        if self.ctypes.is_complex_domain(operand.c) {
            if !matches!(operand.value.node.value, ValueKind::Aggregate { .. }) {
                return Err(ResolveError::Rejected("nonconstant unary expression"));
            }
            let c = self.ctypes.arithmetic_component(operand.c);
            let value = constant_projection(
                self,
                operand.value,
                AggregateTarget::Index(u64::from(imaginary)),
                self.ir_type(c),
                site,
            )?;
            return Ok(Operand { c, value });
        }
        if !imaginary {
            return Ok(operand);
        }
        let zero = if self.ctypes.is_floating(operand.c) {
            Number::FloatBits(0)
        } else {
            Number::Integer(0u8.into())
        };
        Ok(self.operand(site, operand.c, ValueKind::Constant(zero)))
    }

    pub(super) fn fold_member(
        &self,
        mut value: Value,
        path: &[usize],
        anchor: &Site,
    ) -> Result<Value, ResolveError> {
        for &index in path {
            let (ty, _) = self.fold_field(&value.ty, index)?;
            value = constant_projection(self, value, AggregateTarget::Field(index), ty, anchor)?;
        }
        Ok(value)
    }

    fn initializer_builder(&self, c: QualType) -> Result<Builder, ResolveError> {
        let ty = self.ir_type(c);
        Ok(Builder {
            shape: self.shape(&ty)?,
            ty,
            members: Vec::new(),
            frontier: 0,
            tail_disjoint: false,
        })
    }

    pub(super) fn fold_initializer(
        &mut self,
        context: &super::numeric::Context,
        anchor: &Site,
        c: QualType,
        plan: &InitializerPlan,
    ) -> Result<Value, ResolveError> {
        let mut root = None;
        for write in &plan.writes {
            let entry = match &write.value {
                &Planned::Element(id) => Entry::Leaf(self.fold(context, id)?.value),
                Planned::Braced(c) | Planned::Open(c) => Entry::Sub(self.initializer_builder(*c)?),
                Planned::Complex { c, parts } => {
                    let mut members = Vec::new();
                    for (index, &id) in parts.iter().enumerate() {
                        members.push(AggregateMember {
                            target: AggregateTarget::Index(index as u64),
                            value: self.fold(context, id)?.value,
                        });
                    }
                    Entry::Leaf(Value {
                        ty: self.ir_type(*c),
                        node: anchor.derive(ValueKind::Aggregate {
                            members,
                            zero_fill: false,
                        }),
                    })
                }
                &Planned::CodeUnits { literal, c } => {
                    Entry::Leaf(self.planned_code_units(literal, c)?)
                }
            };
            let mut inherited = Vec::new();
            place_entry(
                &mut root,
                write,
                entry,
                &|c| self.initializer_builder(c),
                &mut |old, fresh| inherited.push((old, fresh)),
            )?;
            for (old, fresh) in inherited {
                self.ir_nodes.inherit(old, fresh);
            }
        }
        let value = finish_entry(root, anchor)?;
        self.constant_zero(value, c, anchor)
    }

    pub(super) fn constant_zero(
        &mut self,
        value: Value,
        c: QualType,
        anchor: &Site,
    ) -> Result<Value, ResolveError> {
        if matches!(&value.node.value, ValueKind::Aggregate { members, zero_fill: true } if members.is_empty())
            && matches!(self.shape(&value.ty)?, Shape::Scalar)
        {
            if self.ctypes.is_pointer(c) {
                return Ok(Value {
                    ty: value.ty,
                    node: anchor.derive(ValueKind::Null),
                });
            }
            let integer = self.ctypes.int();
            let operand = super::operand::Operand {
                value: Value {
                    ty: self.ir_type(integer),
                    node: anchor.derive(ValueKind::Constant(Number::Integer(0u8.into()))),
                },
                c: integer,
            };
            let context = super::numeric::Context::for_dialect(self.dialect());
            return self
                .arithmetic_conversion(&context, operand, c, ConversionReason::Assign)
                .map(|operand| operand.value);
        }
        Ok(value)
    }

    pub(super) fn planned_code_units(
        &mut self,
        literal: ExprId,
        c: QualType,
    ) -> Result<Value, ResolveError> {
        let super::hir::ExprKind::StringLiteral(units) = &self.hir[literal].kind else {
            return Err(ResolveError::Internal("expected string initializer"));
        };
        let units = units.clone();
        let site = self.hir[literal].site.clone();
        self.code_units(&site, c, units)
    }

    fn code_units(
        &mut self,
        e: &Site,
        c: QualType,
        mut units: Vec<u32>,
    ) -> Result<Value, ResolveError> {
        let Type::Array { element, length } = self.ir_type(c) else {
            return Err(ResolveError::Internal("string initializer for non-array"));
        };
        let length = length.unwrap_or(units.len() as u64);
        units.resize(length as usize, 0);
        let value = Value {
            ty: Type::Array {
                element,
                length: Some(length),
            },
            node: e.derive(ValueKind::CodeUnits(units)),
        };
        if let Some((c_element, _)) = self.ctypes.element(c) {
            let sized = self.ctypes.qual(CTypeKind::Array {
                element: c_element,
                extent: Extent::Fixed(length),
            });
            self.record_c_type(&value.node, sized);
        }
        Ok(value)
    }
}

fn constant_projection(
    types: &TypeResolver,
    value: Value,
    target: AggregateTarget,
    ty: Type,
    anchor: &Site,
) -> Result<Value, ResolveError> {
    let zero_kind = match types.shape(&ty)? {
        Shape::Scalar if matches!(ty, Type::Pointer { .. }) => ValueKind::Null,
        Shape::Scalar => ValueKind::Constant(Number::Integer(0u8.into())),
        _ => ValueKind::Aggregate {
            members: Vec::new(),
            zero_fill: true,
        },
    };
    let zero = || Value {
        ty: ty.clone(),
        node: anchor.derive(zero_kind.clone()),
    };
    match value.node.value {
        ValueKind::Aggregate { members, zero_fill } => {
            for member in members.into_iter().rev() {
                let matches = member.target == target
                    || matches!((member.target, target), (AggregateTarget::Range { start, end }, AggregateTarget::Index(index)) if (start..=end).contains(&index));
                if matches {
                    return Ok(member.value);
                }
            }
            if zero_fill {
                Ok(zero())
            } else {
                Err(ResolveError::Rejected("uninitialized constant member"))
            }
        }
        ValueKind::CodeUnits(units) => {
            let AggregateTarget::Index(index) = target else {
                return Err(ResolveError::Internal("field of constant string"));
            };
            let unit = units
                .get(index as usize)
                .copied()
                .ok_or(ResolveError::Rejected("constant array index out of bounds"))?;
            Ok(Value {
                ty,
                node: anchor.derive(ValueKind::Constant(Number::Integer(unit.into()))),
            })
        }
        _ => Err(ResolveError::Rejected("nonconstant aggregate projection")),
    }
}

fn place_entry(
    root: &mut Option<Entry>,
    write: &Write,
    entry: Entry,
    fresh: &impl Fn(QualType) -> Result<Builder, ResolveError>,
    inherit: &mut impl FnMut(crate::ast::NodeId, crate::ast::NodeId),
) -> Result<(), ResolveError> {
    match (root, write.path.as_slice()) {
        (root, []) => *root = Some(entry),
        (Some(Entry::Sub(builder)), path) => {
            let mut consumed = false;
            builder.place(
                path,
                &entry,
                &mut consumed,
                matches!(write.value, Planned::Open(_)),
                fresh,
                inherit,
            )?
        }
        _ => {
            return Err(ResolveError::Internal(
                "initializer path outside the object",
            ));
        }
    }
    Ok(())
}

fn finish_entry(root: Option<Entry>, anchor: &Site) -> Result<Value, ResolveError> {
    match root {
        Some(Entry::Leaf(value)) => Ok(value),
        Some(Entry::Sub(builder)) => builder.finish(anchor),
        None => Err(ResolveError::Internal("empty initializer plan")),
    }
}

impl Lowerer {
    pub(super) fn initializer_value(
        &mut self,
        plan: &InitializerPlan,
        anchor: &Site,
    ) -> Result<Value, ResolveError> {
        let mut root: Option<Entry> = None;
        let mut inherited = Vec::new();
        for write in &plan.writes {
            let entry = self.planned_entry(&write.value)?;
            place_entry(
                &mut root,
                write,
                entry,
                &|c| self.fresh_builder(c),
                &mut |old, fresh| inherited.push((old, fresh)),
            )?;
        }
        for (old, fresh) in inherited {
            self.types.ir_nodes.inherit(old, fresh);
        }
        finish_entry(root, anchor)
    }

    fn fresh_builder(&self, c: QualType) -> Result<Builder, ResolveError> {
        self.types
            .initializer_builder(c)
            .map_err(ResolveError::checked)
    }

    fn planned_entry(&mut self, planned: &Planned) -> Result<Entry, ResolveError> {
        Ok(match *planned {
            Planned::Element(id) => Entry::Leaf(self.element(id)?),
            Planned::CodeUnits { literal, c } => Entry::Leaf(
                self.types
                    .planned_code_units(literal, c)
                    .map_err(ResolveError::checked)?,
            ),
            Planned::Braced(c) | Planned::Open(c) => Entry::Sub(self.fresh_builder(c)?),
            Planned::Complex { c, parts } => {
                let mut members = Vec::new();
                for (index, id) in parts.into_iter().enumerate() {
                    members.push(AggregateMember {
                        target: AggregateTarget::Index(index as u64),
                        value: self.element(id)?,
                    });
                }
                let node = members[0].value.node.clone();
                Entry::Leaf(Value {
                    ty: self.types.ir_type(c),
                    node: node.derive(ValueKind::Aggregate {
                        members,
                        zero_fill: false,
                    }),
                })
            }
        })
    }

    fn element(&mut self, id: ExprId) -> Result<Value, ResolveError> {
        let mut value = self.expr(id)?.value;
        if self.in_constant_initializer && self.types.flavor().is_clang() {
            super::fold::clang_static_initializer(
                &mut value,
                self.types.fold_target(),
                &self.types.entities,
            );
        }
        Ok(value)
    }
}

fn string_literal(e: &Expr) -> Option<&StringLiteral> {
    match &e.value {
        ExprKind::Paren(inner) => string_literal(inner),
        ExprKind::StringLiteral(literal) => Some(literal),
        _ => None,
    }
}
