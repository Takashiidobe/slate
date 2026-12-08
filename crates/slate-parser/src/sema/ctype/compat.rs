use super::{CTypeKind, CTypes, Extent, FloatKind, IntRank, IntegerKind, QualType, Qualifiers};
use crate::ir::PointerSpace;

impl CTypes {
    pub fn compatible(&self, a: QualType, b: QualType) -> bool {
        let a = self.canonical(a);
        let b = self.canonical(b);
        if a.quals != b.quals {
            return false;
        }
        self.compatible_unqualified(a.local_unqualified(), b.local_unqualified())
    }

    pub fn compatible_unqualified(&self, a: QualType, b: QualType) -> bool {
        let a = self.canonical(a);
        let b = self.canonical(b);
        if a == b {
            return true;
        }
        if self.enum_matches(a, b) || self.enum_matches(b, a) {
            return true;
        }
        match (self.kind(a.ty), self.kind(b.ty)) {
            (CTypeKind::Pointer(a, a_space), CTypeKind::Pointer(b, b_space)) => {
                self.same_pointer_space(*a_space, *b_space) && self.compatible(*a, *b)
            }
            (CTypeKind::BlockPointer(a), CTypeKind::BlockPointer(b)) => self.compatible(*a, *b),
            (
                CTypeKind::Array {
                    element: a,
                    extent: ae,
                },
                CTypeKind::Array {
                    element: b,
                    extent: be,
                },
            ) => self.compatible(*a, *b) && compatible_extents(*ae, *be),
            (CTypeKind::Function { .. }, CTypeKind::Function { .. }) => {
                self.compatible_functions(a, b)
            }
            (
                CTypeKind::Record {
                    id: a,
                    union: a_union,
                },
                CTypeKind::Record {
                    id: b,
                    union: b_union,
                },
            ) => a_union == b_union && self.tag_class(*a) == self.tag_class(*b),
            (CTypeKind::Enum(a), CTypeKind::Enum(b)) => self.tag_class(*a) == self.tag_class(*b),
            #[expect(
                slate::sensitive_wildcard,
                reason = "every kind with a child type or a tag is listed; any other pair is compatible only when canonically equal, checked above"
            )]
            _ => false,
        }
    }

    pub fn same_or_enum_underlying(&self, a: QualType, b: QualType) -> bool {
        let a = self.canonical(a);
        let b = self.canonical(b);
        if a == b {
            return true;
        }
        if a.quals != b.quals {
            return false;
        }
        let (a, b) = (a.local_unqualified(), b.local_unqualified());
        if self.enum_matches(a, b) || self.enum_matches(b, a) {
            return true;
        }
        match (self.kind(a.ty), self.kind(b.ty)) {
            (CTypeKind::Pointer(a, a_space), CTypeKind::Pointer(b, b_space)) => {
                self.same_pointer_space(*a_space, *b_space) && self.same_or_enum_underlying(*a, *b)
            }
            (CTypeKind::BlockPointer(a), CTypeKind::BlockPointer(b)) => {
                self.same_or_enum_underlying(*a, *b)
            }
            (
                CTypeKind::Array {
                    element: a,
                    extent: ae,
                },
                CTypeKind::Array {
                    element: b,
                    extent: be,
                },
            ) => ae == be && self.same_or_enum_underlying(*a, *b),
            (CTypeKind::Function { .. }, CTypeKind::Function { .. }) => {
                let (Some((ar, ap, av, aproto)), Some((br, bp, bv, bproto))) =
                    (self.function_parts(a), self.function_parts(b))
                else {
                    return false;
                };
                av == bv
                    && aproto == bproto
                    && self.function_convention(a) == self.function_convention(b)
                    && ap.len() == bp.len()
                    && self.same_or_enum_underlying(ar, br)
                    && ap
                        .iter()
                        .zip(bp)
                        .all(|(a, b)| self.same_or_enum_underlying(*a, *b))
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "every kind whose child type can be an enum is listed; any other pair matches only when canonically equal, checked above"
            )]
            _ => false,
        }
    }

    fn compatible_functions(&self, a: QualType, b: QualType) -> bool {
        let Some((ar, ap, av, aproto)) = self.function_parts(a) else {
            return false;
        };
        let Some((br, bp, bv, bproto)) = self.function_parts(b) else {
            return false;
        };
        if !self.compatible(ar, br) || self.function_convention(a) != self.function_convention(b) {
            return false;
        }
        match (aproto, bproto) {
            (true, true) => {
                av == bv
                    && ap.len() == bp.len()
                    && ap.iter().zip(bp).all(|(a, b)| {
                        self.compatible(*a, *b)
                            || self.transparent_member(*a, *b).is_some()
                            || self.transparent_member(*b, *a).is_some()
                    })
            }
            (false, false) => true,
            _ => {
                let (params, variadic, identifiers) =
                    if aproto { (ap, av, bp) } else { (bp, bv, ap) };
                if variadic {
                    false
                } else if identifiers.is_empty() {
                    params.iter().all(|param| self.promotes_to_itself(*param))
                } else {
                    params.len() == identifiers.len()
                        && params
                            .iter()
                            .zip(identifiers)
                            .all(|(param, promoted)| self.compatible_unqualified(*param, *promoted))
                }
            }
        }
    }

    fn transparent_member(&self, union: QualType, other: QualType) -> Option<QualType> {
        let CTypeKind::Record { id, union: true } = self.canonical_kind(union) else {
            return None;
        };
        self.transparent_members
            .get(id)?
            .iter()
            .copied()
            .find(|member| self.compatible_unqualified(*member, other))
    }

    fn composite_param(&mut self, a: QualType, b: QualType) -> Option<QualType> {
        if self.transparent_member(a, b).is_some() || self.transparent_member(b, a).is_some() {
            return Some(a);
        }
        self.composite(a, b)
    }

    fn promotes_to_itself(&self, param: QualType) -> bool {
        let kind = self.canonical_kind(param);
        match kind.integer() {
            Some(
                IntegerKind::Bool
                | IntegerKind::Char
                | IntegerKind::SChar
                | IntegerKind::UChar
                | IntegerKind::Int {
                    rank: IntRank::Short,
                    ..
                },
            ) => false,
            Some(IntegerKind::Int { .. } | IntegerKind::BitInt { .. }) => true,
            None => *kind != CTypeKind::Float(FloatKind::Float),
        }
    }

    fn enum_matches(&self, tag: QualType, other: QualType) -> bool {
        self.enum_underlying(tag)
            .is_some_and(|underlying| self.same(underlying, other))
    }

    pub fn composite(&mut self, a: QualType, b: QualType) -> Option<QualType> {
        if !self.compatible_unqualified(a, b) {
            return None;
        }
        let quals = self.quals(a).union(self.quals(b));
        let canonical_a = self.canonical(a).local_unqualified();
        let canonical_b = self.canonical(b).local_unqualified();
        if canonical_a == canonical_b {
            return Some(a.local_unqualified().with(quals));
        }
        let composite = match (self.kind(canonical_a.ty), self.kind(canonical_b.ty)) {
            (CTypeKind::Pointer(a, a_space), CTypeKind::Pointer(b, b_space)) => {
                let (a, b) = (*a, *b);
                let space = if self.same_pointer_space(*a_space, *b_space) {
                    *a_space
                } else {
                    PointerSpace::Default
                };
                let pointee = self.composite(a, b)?;
                self.qual(CTypeKind::Pointer(pointee, space))
            }
            (
                CTypeKind::Array {
                    element: a,
                    extent: ae,
                },
                CTypeKind::Array {
                    element: b,
                    extent: be,
                },
            ) => {
                let (a, b, ae, be) = (*a, *b, *ae, *be);
                let element = self.composite(a, b)?;
                self.qual(CTypeKind::Array {
                    element,
                    extent: composite_extent(ae, be),
                })
            }
            (CTypeKind::BlockPointer(a), CTypeKind::BlockPointer(b)) => {
                let (a, b) = (*a, *b);
                let pointee = self.composite(a, b)?;
                self.qual(CTypeKind::BlockPointer(pointee))
            }
            (CTypeKind::Function { .. }, CTypeKind::Function { .. }) => {
                self.composite_function(canonical_a, canonical_b)?
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "every kind with a child type is listed; a compatible pair of any other kind has nothing to merge, so the left type is the composite"
            )]
            _ => canonical_a,
        };
        Some(composite.with(quals))
    }

    fn composite_function(&mut self, a: QualType, b: QualType) -> Option<QualType> {
        let (ar, ap, av, aproto) = self.function_parts(a)?;
        let (br, bp, bv, bproto) = self.function_parts(b)?;
        let (ap, bp) = (ap.to_vec(), bp.to_vec());
        let ret = self.composite(ar, br)?;
        let (params, variadic, prototyped) = match (aproto, bproto) {
            (true, true) => {
                let params = ap
                    .iter()
                    .zip(&bp)
                    .map(|(a, b)| self.composite_param(*a, *b))
                    .collect::<Option<Vec<_>>>()?;
                (params, av, true)
            }
            (true, false) => (ap, av, true),
            (false, true) => (bp, bv, true),
            (false, false) => (if ap.is_empty() { bp } else { ap }, false, false),
        };
        let convention = self.function_convention(a);
        Some(self.qual(CTypeKind::Function {
            ret,
            params,
            variadic,
            prototyped,
            convention,
        }))
    }

    pub fn merge_pointer(
        &mut self,
        a: QualType,
        b: QualType,
        rules: PointerMerge,
    ) -> Option<QualType> {
        let a_pointee = self.pointee(a)?;
        let b_pointee = self.pointee(b)?;
        let quals = self.quals(a_pointee).union(self.quals(b_pointee));
        let pointee = if self.is_void(a_pointee) || self.is_void(b_pointee) {
            let mut quals = self
                .merged_quals(a_pointee, rules)
                .union(self.merged_quals(b_pointee, rules));
            if !rules.atomic {
                quals = quals.without(Qualifiers::ATOMIC);
            }
            let void = self.qual(CTypeKind::Void);
            void.with(quals)
        } else {
            let unqualified_a = self.unqualified(a_pointee);
            let unqualified_b = self.unqualified(b_pointee);
            self.composite(unqualified_a, unqualified_b)?.with(quals)
        };
        Some(self.pointer(pointee))
    }

    fn merged_quals(&self, pointee: QualType, rules: PointerMerge) -> Qualifiers {
        if !rules.array_element_quals && self.is_array(pointee) {
            Qualifiers::NONE
        } else {
            self.quals(pointee)
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct PointerMerge {
    pub array_element_quals: bool,
    pub atomic: bool,
}

impl PointerMerge {
    pub const EXACT: Self = Self {
        array_element_quals: true,
        atomic: true,
    };
}

fn compatible_extents(a: Extent, b: Extent) -> bool {
    match (a, b) {
        (Extent::Fixed(a), Extent::Fixed(b)) => a == b,
        _ => true,
    }
}

fn composite_extent(a: Extent, b: Extent) -> Extent {
    match (a, b) {
        (Extent::Fixed(_), _) => a,
        (_, Extent::Fixed(_)) => b,
        (Extent::Variable(_), _) => a,
        _ => b,
    }
}
