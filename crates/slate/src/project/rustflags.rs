use crate::backend::rust_ast;
use std::collections::{BTreeMap, BTreeSet};

fn crate_stack_protector(programs: &[(String, rust_ast::Program)]) -> Option<&'static str> {
    use slate_parser::compiler_options::StackProtector;
    let level = |program: &rust_ast::Program| match program.stack_protector {
        Some(StackProtector::On) => "basic",
        Some(StackProtector::Strong) => "strong",
        Some(StackProtector::All) => "all",
        Some(StackProtector::Off | StackProtector::Explicit) | None => "none",
    };
    let mut counts: BTreeMap<&str, usize> = BTreeMap::new();
    for (_, program) in programs {
        *counts.entry(level(program)).or_default() += 1;
    }
    let [(&level, _)] = counts.iter().collect::<Vec<_>>()[..] else {
        if counts.is_empty() {
            return None;
        }
        let units: Vec<String> = counts
            .iter()
            .map(|(level, count)| format!("{level} in {count}"))
            .collect();
        eprintln!(
            "warning: units disagree on the stack protector ({}); the crate builds without -Zstack-protector",
            units.join(", ")
        );
        return None;
    };
    if level == "none" {
        return None;
    }
    if programs
        .iter()
        .any(|(_, program)| !program.runtime.has_std())
    {
        eprintln!(
            "warning: -fstack-protector in freestanding or -nostdinc units is not carried over: rustc reads the userspace canary"
        );
        return None;
    }
    if programs
        .iter()
        .any(|(_, program)| program.stack_protector_guard)
    {
        eprintln!(
            "warning: -mstack-protector-guard* moves the canary, which rustc cannot express; the crate builds without -Zstack-protector"
        );
        return None;
    }
    Some(level)
}

fn crate_sanitizer(programs: &[(String, rust_ast::Program)]) -> Option<&'static str> {
    use slate_parser::sanitizers::Instrumentation;
    let mut counts: BTreeMap<&str, usize> = BTreeMap::new();
    for (_, program) in programs {
        let name = program.sanitize.map_or("none", Instrumentation::name);
        *counts.entry(name).or_default() += 1;
    }
    let [(&name, _)] = counts.iter().collect::<Vec<_>>()[..] else {
        if counts.is_empty() {
            return None;
        }
        let units: Vec<String> = counts
            .iter()
            .map(|(name, count)| format!("{name} in {count}"))
            .collect();
        eprintln!(
            "warning: units disagree on -fsanitize= ({}); the crate builds without -Zsanitizer",
            units.join(", ")
        );
        return None;
    };
    match name {
        "none" => None,
        "kernel-address" => {
            eprintln!(
                "warning: -fsanitize=kernel-address is not carried over: the kernel provides the KASAN runtime, so the crate builds without -Zsanitizer"
            );
            None
        }
        _ if programs
            .iter()
            .any(|(_, program)| !program.runtime.has_std()) =>
        {
            eprintln!(
                "warning: -fsanitize={name} in freestanding or -nostdinc units is not carried over; the crate builds without -Zsanitizer"
            );
            None
        }
        _ => Some(name),
    }
}

const REG_STRUCT_RETURN: &str = "-Zreg-struct-return";
const REGPARM: &str = "-Zregparm=";

pub fn crate_codegen_rustflags(
    programs: &[(String, rust_ast::Program)],
) -> Result<Vec<String>, String> {
    Ok(crate_stack_protector(programs)
        .map(|level| format!("-Zstack-protector={level}"))
        .into_iter()
        .chain(crate_sanitizer(programs).into_iter().flat_map(|sanitizer| {
            [
                format!("-Zsanitizer={sanitizer}"),
                "-Cunsafe-allow-abi-mismatch=sanitizer".to_string(),
            ]
        }))
        .chain(crate_call_abi_rustflags(programs)?)
        .chain(
            programs
                .iter()
                .any(|(_, program)| program.neon_records)
                .then(|| "-Ctarget-feature=+neon".to_string()),
        )
        .collect())
}

pub fn c_call_abi_flags(rustflags: &[String]) -> Vec<String> {
    rustflags
        .iter()
        .filter_map(|flag| {
            if flag == REG_STRUCT_RETURN {
                return Some("-freg-struct-return".to_string());
            }
            flag.strip_prefix(REGPARM)
                .map(|count| format!("-mregparm={count}"))
        })
        .collect()
}

pub fn long_double_flags(programs: &[(String, rust_ast::Program)]) -> Result<Vec<String>, String> {
    let settings: BTreeSet<Option<&str>> = programs
        .iter()
        .map(|(_, program)| program.long_double_flag)
        .collect();
    if settings.len() > 1 {
        return Err("units disagree on the size of long double, which the C shims share".into());
    }
    Ok(settings.into_iter().flatten().map(str::to_string).collect())
}

fn crate_call_abi_rustflags(
    programs: &[(String, rust_ast::Program)],
) -> Result<Vec<String>, String> {
    let settings: BTreeSet<(bool, u8)> = programs
        .iter()
        .map(|(_, program)| (program.reg_struct_return, program.regparm))
        .collect();
    let [(reg_struct_return, regparm)] = settings.iter().copied().collect::<Vec<_>>()[..] else {
        if settings.is_empty() {
            return Ok(Vec::new());
        }
        let units: Vec<String> = programs
            .iter()
            .map(|(stem, program)| {
                format!(
                    "{stem} ({}struct-return, regparm={})",
                    if program.reg_struct_return {
                        "reg-"
                    } else {
                        "pcc-"
                    },
                    program.regparm
                )
            })
            .collect();
        return Err(format!(
            "units disagree on -freg-struct-return or -mregparm, which rustc sets per crate: {}",
            units.join(", ")
        ));
    };
    let mut flags = Vec::new();
    let mut mismatches = Vec::new();
    if reg_struct_return {
        flags.push(REG_STRUCT_RETURN.to_string());
        mismatches.push("reg-struct-return");
    }
    if regparm > 0 {
        flags.push(format!("{REGPARM}{regparm}"));
        mismatches.push("regparm");
    }
    if !mismatches.is_empty() {
        flags.push(format!(
            "-Cunsafe-allow-abi-mismatch={}",
            mismatches.join(",")
        ));
    }
    Ok(flags)
}
