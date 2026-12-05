use super::*;

pub(super) type EnumeratorKey = (TypeId, u32);

pub(super) struct NamedEnumerator {
    pub name: String,
    pub ty: ir::Type,
    pub value: i128,
}

fn plain_integer(ty: &ir::Type) -> Option<(u32, bool)> {
    match ty {
        ir::Type::Numeric(ir::NumericType::Integer {
            width,
            signed,
            bit_precise: false,
        }) if *width <= 64 => Some((*width, *signed)),
        _ => None,
    }
}

fn wrap(value: i128, (width, signed): (u32, bool)) -> i128 {
    let modulus = 1i128 << width;
    let value = value.rem_euclid(modulus);
    if signed && value >= modulus >> 1 {
        value - modulus
    } else {
        value
    }
}

fn number_value(number: &Number) -> Option<i128> {
    match number {
        Number::Integer(value) => i128::try_from(value).ok(),
        Number::SignedInteger(value) => i128::try_from(value).ok(),
        _ => None,
    }
}

fn enumerator(module: &ir::Module, (ty, index): EnumeratorKey) -> Option<NamedEnumerator> {
    let definition = module
        .types
        .iter()
        .find(|definition| definition.value.id == ty)?;
    let ir::TypeDefinitionKind::Enum {
        underlying: Some(underlying),
        enumerators: Some(enumerators),
        ..
    } = &definition.value.kind
    else {
        return None;
    };
    let enumerator = &enumerators.get(index as usize)?.value;
    let ValueKind::Constant(number) = &enumerator.value.node.value else {
        return None;
    };
    Some(NamedEnumerator {
        name: rust_binding_name(&enumerator.name),
        ty: underlying.clone(),
        value: wrap(number_value(number)?, plain_integer(underlying)?),
    })
}

pub(super) fn named_enumerators(
    module: &ir::Module,
    taken: &HashSet<String>,
) -> HashMap<EnumeratorKey, NamedEnumerator> {
    const PRELUDE: &[&str] = &["Some", "None", "Ok", "Err", "main"];
    let used: BTreeSet<(u32, u32)> = module
        .literal_spellings
        .values()
        .filter_map(|spelling| match spelling.kind {
            ir::LiteralKind::Enumerator { ty, index } => Some((ty.0, index)),
            _ => None,
        })
        .collect();
    let mut by_name: HashMap<String, Vec<(EnumeratorKey, NamedEnumerator)>> = HashMap::new();
    for (ty, index) in used {
        let key = (TypeId(ty), index);
        if let Some(named) = enumerator(module, key) {
            by_name
                .entry(named.name.clone())
                .or_default()
                .push((key, named));
        }
    }
    by_name
        .into_iter()
        .filter(|(name, entries)| {
            !taken.contains(name)
                && !PRELUDE.contains(&name.as_str())
                && !name.starts_with("r#")
                && !name.to_ascii_lowercase().starts_with("__slate")
                && entries.iter().all(|(_, named)| {
                    named.ty == entries[0].1.ty && named.value == entries[0].1.value
                })
        })
        .flat_map(|(_, entries)| entries)
        .collect()
}

fn enumerator_at<'t>(
    tables: &'t Tables<'_>,
    value: &ir::Value,
) -> Option<(EnumeratorKey, &'t NamedEnumerator)> {
    let spelling = tables.module.literal_spellings.get(&value.node.id)?;
    let ir::LiteralKind::Enumerator { ty, index } = spelling.kind else {
        return None;
    };
    let ValueKind::Constant(number) = &value.node.value else {
        return None;
    };
    let key = (ty, index);
    let named = tables.enumerators.get(&key)?;
    (wrap(named.value, plain_integer(&value.ty)?) == number_value(number)?).then_some((key, named))
}

impl FunctionLowerer<'_, '_> {
    pub(super) fn named_enumerator(&mut self, value: &ir::Value) -> Result<Option<Expr>> {
        let tables = self.tables;
        let Some((key, named)) = enumerator_at(tables, value) else {
            return Ok(None);
        };
        let constant = Expr::var(named.name.as_str().into());
        let declared = self.lower_type(&named.ty)?;
        let used = self.lower_value_type(value)?;
        self.dependencies.enumerators.insert((key.0.0, key.1));
        Ok(Some(if declared == used {
            constant
        } else {
            Expr::Cast {
                expr: Box::new(constant),
                ty: used,
            }
        }))
    }

    pub(super) fn converted_enumerator(
        &mut self,
        operand: &ir::Value,
        value: &ir::Value,
    ) -> Result<Option<Expr>> {
        let tables = self.tables;
        let Some((key, named)) = enumerator_at(tables, operand) else {
            return Ok(None);
        };
        let ValueKind::Constant(number) = &operand.node.value else {
            return Ok(None);
        };
        if number_value(number) != Some(named.value)
            || plain_integer(tables.resolve_type(&value.ty)).is_none()
        {
            return Ok(None);
        }
        let target = self.lower_value_type(value)?;
        if !integer_prim(&target) {
            return Ok(None);
        }
        let declared = self.lower_type(&named.ty)?;
        self.dependencies.enumerators.insert((key.0.0, key.1));
        let constant = Expr::var(named.name.as_str().into());
        Ok(Some(if declared == target {
            constant
        } else {
            Expr::Cast {
                expr: Box::new(constant),
                ty: target,
            }
        }))
    }

    pub(super) fn enumerator_pattern(
        &mut self,
        value: &ir::Value,
    ) -> Result<Option<rust::Pattern>> {
        let Some((key, named)) = enumerator_at(self.tables, value) else {
            return Ok(None);
        };
        if named.ty != value.ty {
            return Ok(None);
        }
        self.dependencies.enumerators.insert((key.0.0, key.1));
        Ok(Some(rust::Pattern::Const(named.name.as_str().into())))
    }
}

impl ModuleLowerer<'_> {
    pub(super) fn enumerator_items(&mut self) -> Vec<Item> {
        let used = std::mem::take(&mut self.dependencies.enumerators);
        let mut items = Vec::new();
        let mut emitted = HashSet::new();
        for (ty, index) in used {
            let Some(named) = self.tables.enumerators.get(&(TypeId(ty), index)) else {
                continue;
            };
            if !emitted.insert(named.name.clone()) {
                continue;
            }
            let (name, declared) = (named.name.clone(), named.ty.clone());
            let number = if named.value < 0 {
                Number::SignedInteger(named.value.into())
            } else {
                Number::Integer(u128::try_from(named.value).unwrap_or_default().into())
            };
            let mut lowerer = self.lowerer();
            let (Ok(ty), Ok(init)) = (
                lowerer.lower_type(&declared),
                lowerer.lower_number(&number, &declared),
            ) else {
                continue;
            };
            items.push(Item::Const {
                attrs: Vec::new(),
                name,
                ty,
                init,
            });
        }
        items
    }
}
