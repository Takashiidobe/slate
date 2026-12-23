use super::numeric::ResolveError;
use super::types::align_up;

const BYTE: u64 = 8;
const LARGEST_ALIGNMENT: u64 = 128;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(super) enum Mode {
    Integer,
    Other,
    Block,
    Unsized,
}

#[derive(Debug, Clone, Copy)]
pub(super) struct TypeShape {
    pub(super) align: u64,
    pub(super) user_aligned: bool,
    pub(super) mode: Mode,
}

#[derive(Debug, Clone, Copy)]
pub(super) struct Member {
    pub(super) shape: TypeShape,
    pub(super) field_align: u64,
    pub(super) size: u64,
    pub(super) width: Option<u64>,
    pub(super) named: bool,
    pub(super) packed: bool,
    pub(super) aligned: Option<u64>,
}

#[derive(Debug, Clone, Copy)]
pub(super) struct Rules {
    pub(super) union: bool,
    pub(super) ms_struct: bool,
    pub(super) aligned: Option<u64>,
    pub(super) pack: Option<u64>,
    pub(super) initial_pack: Option<u64>,
    pub(super) unnamed_bit_fields_align: bool,
    pub(super) widest_integer_align: u64,
}

#[derive(Debug)]
pub(super) struct Layout {
    pub(super) size: u64,
    pub(super) align: u64,
    pub(super) user_aligned: bool,
    pub(super) positions: Vec<u64>,
    pub(super) alignments: Vec<u64>,
}

#[derive(Clone, Copy)]
struct Run {
    unit: u64,
    width: u64,
}

fn capped(align: u64, cap: Option<u64>) -> u64 {
    align.min(cap.unwrap_or(u64::MAX))
}

fn advance(position: u64, bits: u64) -> Result<u64, ResolveError> {
    position
        .checked_add(bits)
        .ok_or(ResolveError::Rejected("record size overflow"))
}

impl Member {
    fn declared_align(&self, rules: &Rules, known: u64) -> (u64, bool) {
        let zero_width = self.width == Some(0) && !rules.ms_struct;
        let packed = self.packed && !zero_width;
        let mut align = self.aligned.unwrap_or(1);
        let mut user = self.aligned.is_some();
        match self.width {
            Some(width) if !zero_width => {
                if matches!(width, 8 | 16 | 32 | 64 | 128) && self.shape.mode == Mode::Integer {
                    let natural = if width >= 64 {
                        width.min(rules.widest_integer_align)
                    } else {
                        width
                    };
                    if !(natural > BYTE && packed) && (known == 0 || known >= natural) {
                        align = align.max(natural);
                    }
                }
            }
            _ if packed && user => {}
            _ => {
                if self.shape.align > align {
                    user = self.shape.user_aligned;
                    align = if user {
                        self.shape.align
                    } else {
                        align.max(self.field_align)
                    };
                }
            }
        }
        if packed && self.aligned.is_none() {
            align = if self.width.is_some() {
                align.min(BYTE)
            } else {
                BYTE
            };
        }
        let cap = if zero_width {
            rules.initial_pack
        } else {
            rules.pack
        };
        (capped(align, cap), user)
    }

    fn run_align(&self, rules: &Rules, declared: u64) -> u64 {
        let align = if self.packed {
            declared
        } else {
            declared.max(self.shape.align)
        };
        capped(align, rules.pack)
    }
}

// gcc's stor-layout.cc: place_field, place_union_field and update_alignment_for_field
pub(super) fn layout(members: &[Member], rules: &Rules) -> Result<Layout, ResolveError> {
    let mut align = rules.aligned.unwrap_or(BYTE);
    let mut user_aligned = rules.aligned.is_some();
    let mut end = 0u64;
    let mut run: Option<Run> = None;
    let mut unfilled = 0u64;
    let mut positions = Vec::with_capacity(members.len());
    let mut alignments = Vec::with_capacity(members.len());
    for (index, member) in members.iter().enumerate() {
        let bit_field = member.width.is_some();
        let size = member.width.unwrap_or(member.size);
        let known = if rules.union || end == 0 {
            0
        } else {
            1 << end.trailing_zeros()
        };
        let (declared, mut user) = member.declared_align(rules, known);
        alignments.push(declared.div_ceil(BYTE));
        if rules.ms_struct {
            let counts = match member.width {
                None => true,
                Some(0) => run.is_some_and(|run| run.width != 0),
                Some(_) => !member.packed,
            };
            if counts {
                let natural = if member.packed && !bit_field {
                    declared
                } else {
                    declared.max(member.shape.align)
                };
                align = align.max(capped(natural, rules.pack));
            }
        } else if let Some(width) = member.width {
            if member.named || rules.unnamed_bit_fields_align {
                let natural = if width == 0 {
                    capped(member.field_align, rules.initial_pack)
                } else if rules.pack.is_some() {
                    capped(member.field_align, rules.pack)
                } else if member.packed {
                    member.field_align.min(BYTE)
                } else {
                    member.field_align
                };
                align = align.max(declared).max(natural);
                user |= member.shape.user_aligned;
            }
        } else {
            align = align.max(declared);
        }
        user_aligned |= user;
        if rules.union {
            positions.push(0);
            end = end.max(align_up(size, BYTE)?);
            continue;
        }
        if rules.ms_struct {
            let run_align = member.run_align(rules, declared);
            let mut previous = run;
            if let Some(current) = run {
                if bit_field && size != 0 && current.width != 0 && current.unit == member.size {
                    if unfilled < size {
                        end = align_up(advance(end, unfilled)?, run_align)?;
                        unfilled = member.size.saturating_sub(size);
                        run = Some(Run {
                            unit: member.size,
                            width: size,
                        });
                    } else {
                        unfilled -= size;
                    }
                } else {
                    if current.width != 0 {
                        end = advance(end, unfilled)?;
                    } else {
                        previous = None;
                    }
                    if !bit_field || size == 0 {
                        run = None;
                    }
                }
            }
            let starts =
                !bit_field || previous.map_or(size != 0, |previous| previous.unit != member.size);
            if starts {
                unfilled = member.size.saturating_sub(size);
                end = align_up(end, run_align)?;
                run = None;
            }
        } else {
            let known = if known == 0 {
                align.max(LARGEST_ALIGNMENT)
            } else {
                known
            };
            if known < declared {
                end = align_up(end, declared)?;
            }
            if bit_field && size != 0 && !member.packed && rules.pack.is_none() {
                let unit = member.field_align;
                if advance(end % unit, size)?.div_ceil(unit) > member.size / unit {
                    end = align_up(end, unit)?;
                }
            }
        }
        positions.push(end);
        if run.is_none() && bit_field {
            run = Some(Run {
                unit: member.size,
                width: size,
            });
        }
        end = advance(end, size)?;
        if rules.ms_struct && bit_field && size != 0 && index + 1 == members.len() {
            end = advance(end, unfilled)?;
        }
    }
    Ok(Layout {
        size: align_up(align_up(end, BYTE)?, align)? / BYTE,
        align: align / BYTE,
        user_aligned,
        positions,
        alignments,
    })
}
