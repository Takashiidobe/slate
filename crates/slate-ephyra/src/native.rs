use crate::config::CaseConfig;
use object::{Object, ObjectSection, ObjectSymbol};
use std::collections::{BTreeSet, HashMap};
use std::process::Command;
use std::sync::atomic::{AtomicUsize, Ordering};

static DUMPED: AtomicUsize = AtomicUsize::new(0);

pub struct Compiled {
    pub values: HashMap<String, u64>,
    pub undefined_lines: BTreeSet<usize>,
}

pub struct Failed {
    pub error_lines: BTreeSet<usize>,
    pub stderr: String,
}

pub fn compile(config: &CaseConfig, source: &str) -> Result<Compiled, Failed> {
    let dir = match tempfile::tempdir() {
        Ok(dir) => dir,
        Err(error) => return Err(failed(format!("tempdir: {error}"))),
    };
    let c_path = dir.path().join("case.c");
    let o_path = dir.path().join(if config.is_msvc() {
        "case.obj"
    } else {
        "case.o"
    });
    if let Err(error) = std::fs::write(&c_path, source) {
        return Err(failed(format!("write: {error}")));
    }
    let (command, env) = config.native_command("case.c", &o_path.display().to_string());
    let output = Command::new(&command[0])
        .args(&command[1..])
        .envs(env)
        .current_dir(dir.path())
        .output();
    let output = match output {
        Ok(output) => output,
        Err(error) => return Err(failed(format!("{}: {error}", command[0]))),
    };
    let stderr = format!(
        "{}{}",
        String::from_utf8_lossy(&output.stdout),
        String::from_utf8_lossy(&output.stderr)
    );
    if let Some(dump) = std::env::var_os("SLATE_EPHYRA_DUMP") {
        let dump = std::path::Path::new(&dump);
        let stem = format!(
            "{}-{}",
            std::process::id(),
            DUMPED.fetch_add(1, Ordering::Relaxed)
        );
        let _ = std::fs::create_dir_all(dump);
        let _ = std::fs::write(dump.join(format!("{stem}.c")), source);
        let _ = std::fs::write(dump.join(format!("{stem}.stderr")), &stderr);
    }
    let (undefined_lines, mut error_lines) = diagnostics(&stderr);
    if !output.status.success() {
        if stderr.contains("cannot compile this static initializer") {
            error_lines.extend(&undefined_lines);
        }
        return Err(Failed {
            error_lines,
            stderr,
        });
    }
    let bytes = match std::fs::read(&o_path) {
        Ok(bytes) => bytes,
        Err(error) => return Err(failed(format!("read object: {error}"))),
    };
    let values = match read_values(&bytes) {
        Ok(values) => values,
        Err(error) => return Err(failed(format!("parse object: {error}"))),
    };
    Ok(Compiled {
        values,
        undefined_lines,
    })
}

fn failed(stderr: String) -> Failed {
    Failed {
        error_lines: BTreeSet::new(),
        stderr,
    }
}

fn diagnostics(stderr: &str) -> (BTreeSet<usize>, BTreeSet<usize>) {
    let mut undefined = BTreeSet::new();
    let mut errors = BTreeSet::new();
    for line in stderr.lines() {
        let Some((line_number, rest)) = diagnostic_line(line) else {
            continue;
        };
        if rest.starts_with("error") || rest.starts_with("fatal error") {
            errors.insert(line_number);
        } else if rest.starts_with("warning")
            && UNDEFINED.iter().any(|marker| rest.contains(marker))
        {
            undefined.insert(line_number);
        }
    }
    (undefined, errors)
}

const UNDEFINED: &[&str] = &[
    "-Winteger-overflow",
    "-Woverflow",
    "-Wshift-count-overflow",
    "-Wshift-count-negative",
    "-Wshift-negative-value",
    "-Wshift-overflow",
    "-Wdivision-by-zero",
    "-Wdiv-by-zero",
    "C4307",
    "C4293",
    "C4723",
    "C4724",
];

fn diagnostic_line(line: &str) -> Option<(usize, &str)> {
    let rest = line.strip_prefix("case.c")?;
    let (digits, rest) = if let Some(rest) = rest.strip_prefix(':') {
        rest.split_once(':')?
    } else {
        let rest = rest.strip_prefix('(')?;
        let (inside, rest) = rest.split_once(')')?;
        (inside.split(',').next()?, rest)
    };
    let number = digits.trim().parse().ok()?;
    Some((
        number,
        rest.trim_start_matches(|c: char| c.is_ascii_digit() || c == ':' || c == ' '),
    ))
}

fn read_values(bytes: &[u8]) -> object::Result<HashMap<String, u64>> {
    let file = object::File::parse(bytes)?;
    let little = file.is_little_endian();
    let mut values = HashMap::new();
    for symbol in file.symbols() {
        let Ok(name) = symbol.name() else { continue };
        let name = name.trim_start_matches('_');
        if !(name.starts_with("v_") || name.starts_with("k_")) {
            continue;
        }
        let width = if name.starts_with("v_") { 8 } else { 4 };
        let Some(index) = symbol.section_index() else {
            continue;
        };
        let section = file.section_by_index(index)?;
        if section.kind() == object::SectionKind::UninitializedData {
            values.insert(name.to_owned(), 0);
            continue;
        }
        let data = section.uncompressed_data()?;
        let offset = (symbol.address() - section.address()) as usize;
        let Some(slice) = data.get(offset..offset + width) else {
            continue;
        };
        let mut raw = [0u8; 8];
        if little {
            raw[..width].copy_from_slice(slice);
            values.insert(name.to_owned(), u64::from_le_bytes(raw));
        } else {
            raw[8 - width..].copy_from_slice(slice);
            values.insert(name.to_owned(), u64::from_be_bytes(raw));
        }
    }
    Ok(values)
}
