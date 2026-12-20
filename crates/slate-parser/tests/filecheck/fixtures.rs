fn configurations(source: &str) -> Vec<(String, Vec<String>)> {
    source
        .lines()
        .filter_map(|line| {
            let rest = line.trim().strip_prefix("// SLATE-FILECHECK-DEFINES ")?;
            let mut fields = rest.split_whitespace();
            let prefix = fields.next()?;
            Some((prefix.to_string(), fields.map(str::to_string).collect()))
        })
        .collect()
}

fn isystem_paths(source: &str) -> Vec<String> {
    source
        .lines()
        .filter_map(|line| line.trim().strip_prefix("// SLATE-FILECHECK-ISYSTEM "))
        .flat_map(str::split_whitespace)
        .map(expand_home)
        .collect()
}

fn expand_home(path: &str) -> String {
    path.strip_prefix("~/").map_or_else(
        || path.to_string(),
        |rest| {
            let home = std::env::var("HOME").expect("HOME must be set to expand ~ in path");
            format!("{home}/{rest}")
        },
    )
}

fn std_for_prefix(source: &str, prefix: &str) -> Option<String> {
    source.lines().find_map(|line| {
        let rest = line.trim().strip_prefix("// SLATE-FILECHECK-STD ")?;
        let mut fields = rest.split_whitespace();
        if fields.next()? != prefix {
            return None;
        }
        fields.next().map(str::to_string)
    })
}

fn show_ids_for_prefix(source: &str, prefix: &str) -> bool {
    source.lines().any(|line| {
        line.trim()
            .strip_prefix("// SLATE-FILECHECK-SHOW-IDS ")
            .is_some_and(|rest| rest.trim() == prefix)
    })
}

fn prefix_args(source: &str, prefix: &str) -> Vec<String> {
    source
        .lines()
        .filter_map(|line| line.trim().strip_prefix("// SLATE-FILECHECK-PREFIX-ARGS "))
        .filter_map(|rest| rest.split_once(char::is_whitespace))
        .filter(|(name, _)| *name == prefix)
        .flat_map(|(_, args)| args.split_whitespace())
        .map(str::to_string)
        .collect()
}

const OS_DIRECTORIES: [(&str, TargetOs); 5] = [
    ("linux", TargetOs::Linux),
    ("windows", TargetOs::Windows),
    ("darwin", TargetOs::Darwin),
    ("android", TargetOs::Android),
    ("freebsd", TargetOs::FreeBsd),
];

const CANONICAL_TRIPLES: [(&str, &str, &str); 12] = [
    ("linux", "x86_64", "x86_64-unknown-linux-gnu"),
    ("linux", "i686", "i686-unknown-linux-gnu"),
    ("linux", "aarch64", "aarch64-unknown-linux-gnu"),
    ("windows", "x86_64", "x86_64-pc-windows-msvc"),
    ("windows", "i686", "i686-pc-windows-msvc"),
    ("windows", "aarch64", "aarch64-pc-windows-msvc"),
    ("darwin", "x86_64", "x86_64-apple-darwin"),
    ("darwin", "aarch64", "aarch64-apple-darwin"),
    ("android", "x86_64", "x86_64-linux-android"),
    ("android", "aarch64", "aarch64-linux-android"),
    ("freebsd", "x86_64", "x86_64-unknown-freebsd"),
    ("freebsd", "aarch64", "aarch64-unknown-freebsd"),
];

struct Placement {
    flavor: String,
    triple: String,
}

fn fixture_placement(fixture: &Path) -> Placement {
    let relative = fixture
        .strip_prefix(fixtures_dir())
        .unwrap_or_else(|_| panic!("{} is outside tests/fixtures", fixture.display()));
    let mut dirs: Vec<&str> = relative
        .parent()
        .into_iter()
        .flat_map(Path::iter)
        .map(|part| part.to_str().expect("fixture path is UTF-8"))
        .collect();
    match dirs.as_slice() {
        ["error", ..] => {
            dirs.remove(0);
        }
        ["suites", _, ..] => {
            dirs.drain(..2);
        }
        _ => {}
    }
    let placement_error = |reason: &str| -> ! {
        panic!(
            "{}: {reason}; expected [error/ | suites/<name>/]<gcc|clang|msvc>/[<os>/[<arch> | <triple>]]/",
            fixture.display()
        )
    };
    let (flavor, rest) = dirs
        .split_first()
        .unwrap_or_else(|| placement_error("no compiler directory"));
    let compiler: CompilerFlavor = flavor
        .parse()
        .unwrap_or_else(|_| placement_error(&format!("`{flavor}` is not a compiler")));
    let os = rest.first().copied().unwrap_or(match compiler {
        CompilerFlavor::Msvc => "windows",
        CompilerFlavor::Gcc | CompilerFlavor::Clang => "linux",
    });
    let target_os = OS_DIRECTORIES
        .iter()
        .find(|(name, _)| *name == os)
        .map(|(_, target_os)| *target_os)
        .unwrap_or_else(|| placement_error(&format!("`{os}` is not an OS directory")));
    let canonical = |arch: &str| {
        CANONICAL_TRIPLES
            .iter()
            .find(|(name, candidate, _)| *name == os && *candidate == arch)
            .map(|(_, _, triple)| triple.to_string())
    };
    let triple = match rest {
        [] | [_] => canonical("x86_64")
            .unwrap_or_else(|| placement_error(&format!("`{os}` has no default arch"))),
        [_, leaf] => canonical(leaf)
            .or_else(|| {
                TargetInfo::for_triple(leaf)
                    .is_ok_and(|target| target.os == target_os)
                    .then(|| leaf.to_string())
            })
            .unwrap_or_else(|| placement_error(&format!("`{leaf}` is not an arch or {os} triple"))),
        _ => placement_error("too many directories"),
    };
    Placement {
        flavor: flavor.to_string(),
        triple,
    }
}

// invalid values stay allowed so option-parsing errors remain testable
fn check_directive_placement(fixture: &Path, source: &str, placement: &Placement) {
    let args: Vec<&str> = source
        .lines()
        .filter_map(|line| {
            let line = line.trim();
            line.strip_prefix("// SLATE-FILECHECK-ARGS ").or_else(|| {
                line.strip_prefix("// SLATE-FILECHECK-PREFIX-ARGS ")
                    .and_then(|rest| rest.split_once(char::is_whitespace))
                    .map(|(_, args)| args)
            })
        })
        .flat_map(str::split_whitespace)
        .collect();
    for (index, arg) in args.iter().enumerate() {
        let option = arg.trim_start_matches('-');
        let (name, value) = match option.split_once('=') {
            Some((name, value)) => (name, Some(value)),
            None => (option, args.get(index + 1).copied()),
        };
        let Some(value) = value else { continue };
        let conflicts = match name {
            "target" => {
                TargetInfo::for_triple(value).is_ok_and(|target| target.triple != placement.triple)
            }
            "flavor" => value.parse::<CompilerFlavor>().is_ok() && value != placement.flavor,
            _ => false,
        };
        assert!(
            !conflicts,
            "{}: directive `{arg}` disagrees with the directory placement ({} {})",
            fixture.display(),
            placement.flavor,
            placement.triple
        );
    }
}

fn fixture_args(fixture: &Path, source: &str, prefix: &str, default_ir: bool) -> Vec<String> {
    let placement = fixture_placement(fixture);
    let mut args = vec![
        format!("--flavor={}", placement.flavor),
        format!("--target={}", placement.triple),
    ];
    args.extend(
        source
            .lines()
            .filter_map(|line| line.trim().strip_prefix("// SLATE-FILECHECK-ARGS "))
            .flat_map(str::split_whitespace)
            .map(str::to_string),
    );
    args.extend(prefix_args(source, prefix));
    if default_ir
        && !source.lines().any(|line| line == "// SLATE-FILECHECK-AST")
        && !args
            .iter()
            .any(|arg| arg == "--dump-hir" || arg.starts_with("--dump-ir"))
    {
        args.push("--dump-ir".into());
    }
    if args.iter().any(|arg| arg == "--dump-ir") {
        args.push("--check-ir-roundtrip".into());
    }
    args
}

fn warning_configurations(source: &str) -> Vec<String> {
    source
        .lines()
        .filter_map(|line| {
            line.trim()
                .strip_prefix("// SLATE-FILECHECK-WARNING ")
                .map(str::to_string)
        })
        .collect()
}

fn preprocess_configurations(source: &str) -> Vec<String> {
    source
        .lines()
        .filter_map(|line| {
            line.trim()
                .strip_prefix("// SLATE-FILECHECK-PP ")
                .map(str::to_string)
        })
        .collect()
}

fn error_configurations(source: &str) -> Vec<String> {
    source
        .lines()
        .filter_map(|line| {
            line.trim()
                .strip_prefix("// SLATE-FILECHECK-ERROR ")
                .map(str::to_string)
        })
        .collect()
}

fn ir_error_configurations(source: &str) -> Vec<String> {
    source
        .lines()
        .filter_map(|line| {
            line.trim()
                .strip_prefix("// SLATE-FILECHECK-IR-ERROR ")
                .map(str::to_string)
        })
        .collect()
}

struct FixtureJob {
    fixture: PathBuf,
    prefix: String,
    defines: Vec<String>,
    isystem: Vec<String>,
    standard: Option<String>,
    show_ids: bool,
    error: bool,
    ir_error: bool,
    warnings: bool,
    preprocess: bool,
}

fn fixture_source(fixture: &Path) -> String {
    let source = decode_source_bytes(&std::fs::read(fixture).expect("read fixture"));
    let mut result = String::new();
    let mut in_checks = false;
    for line in source.lines() {
        if line.starts_with("// SLATE-FILECHECK-BEGIN ") {
            in_checks = true;
        }
        if !in_checks && !line.starts_with("// SLATE-FILECHECK-") {
            result.push_str(line);
            result.push('\n');
        }
        if line.starts_with("// SLATE-FILECHECK-END ") {
            in_checks = false;
        }
    }
    result
}

fn collect_c_fixtures(dir: &Path, out: &mut Vec<PathBuf>) {
    for entry in std::fs::read_dir(dir).expect("read fixture directory") {
        let path = entry.expect("read fixture entry").path();
        if path.is_dir() {
            collect_c_fixtures(&path, out);
        } else if path.extension().and_then(|extension| extension.to_str()) == Some("c")
            && !path.file_name().unwrap().to_string_lossy().starts_with('.')
        {
            out.push(path);
        }
    }
}

fn fixture_jobs(fixture: &Path, jobs: &mut Vec<FixtureJob>) {
    let source = decode_source_bytes(&std::fs::read(fixture).expect("read fixture"));
    let configs = configurations(&source);
    let errors = error_configurations(&source);
    let ir_errors = ir_error_configurations(&source);
    let warnings = warning_configurations(&source);
    let preprocess = preprocess_configurations(&source);
    check_directive_placement(fixture, &source, &fixture_placement(fixture));
    let isystem = isystem_paths(&source);
    let config_names = configs
        .iter()
        .map(|(prefix, _)| prefix.as_str())
        .collect::<std::collections::HashSet<_>>();
    if !errors.is_empty()
        && errors
            .iter()
            .any(|prefix| !config_names.contains(prefix.as_str()))
    {
        for prefix in &errors {
            let defines = configs
                .iter()
                .find(|(name, _)| name == prefix)
                .map_or(&[][..], |(_, defines)| defines.as_slice());
            jobs.push(FixtureJob {
                fixture: fixture.to_path_buf(),
                prefix: prefix.clone(),
                defines: defines.to_vec(),
                isystem: isystem.clone(),
                standard: std_for_prefix(&source, prefix),
                show_ids: show_ids_for_prefix(&source, prefix),
                error: true,
                ir_error: false,
                warnings: false,
                preprocess: false,
            });
        }
        return;
    }
    assert!(
        !configs.is_empty(),
        "fixture has no FileCheck configurations: {}",
        fixture.display()
    );
    for (prefix, defines) in &configs {
        jobs.push(FixtureJob {
            fixture: fixture.to_path_buf(),
            prefix: prefix.clone(),
            defines: defines.clone(),
            isystem: isystem.clone(),
            standard: std_for_prefix(&source, prefix),
            show_ids: show_ids_for_prefix(&source, prefix),
            error: errors.contains(prefix),
            ir_error: ir_errors.contains(prefix),
            warnings: warnings.contains(prefix),
            preprocess: preprocess.contains(prefix),
        });
    }
}
