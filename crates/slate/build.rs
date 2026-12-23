use std::fmt::Write as _;
use std::path::{Path, PathBuf};

fn vendored_files(path: &Path, files: &mut Vec<PathBuf>) {
    if !path.is_dir() {
        files.push(path.to_path_buf());
        return;
    }
    for entry in std::fs::read_dir(path).expect("read vendored crate") {
        vendored_files(&entry.expect("read vendored entry").path(), files);
    }
}

fn write_vendored_crate(name: &str, constant: &str, entries: &[&str]) {
    let manifest = PathBuf::from(std::env::var("CARGO_MANIFEST_DIR").expect("manifest dir"));
    let root = manifest.join("vendor").join(name);
    println!("cargo:rerun-if-changed={}", root.display());
    let mut files = Vec::new();
    for entry in entries {
        vendored_files(&root.join(entry), &mut files);
    }
    files.sort();
    let mut table = format!("const {constant}: &[(&str, &str)] = &[\n");
    for file in &files {
        let relative = file
            .strip_prefix(&root)
            .expect("vendored file under root")
            .display()
            .to_string()
            .replace("Cargo.toml.template", "Cargo.toml");
        writeln!(
            table,
            "    ({relative:?}, include_str!({:?})),",
            file.display().to_string()
        )
        .expect("write table");
    }
    table.push_str("];\n");
    let out = PathBuf::from(std::env::var("OUT_DIR").expect("out dir"));
    std::fs::write(out.join(format!("vendored_{name}.rs")), table).expect("write vendored table");
}

fn link_at_fixed_address() {
    println!("cargo:rerun-if-env-changed=SLATE_FIXED_ADDRESS");
    let enabled = std::env::var("SLATE_FIXED_ADDRESS").is_ok_and(|value| value == "1");
    let target = std::env::var("TARGET").expect("Cargo did not set TARGET");
    if enabled && target.ends_with("-linux-gnu") {
        println!("cargo:rustc-link-arg-bin=slate=-no-pie");
    }
}

fn main() {
    println!("cargo:rerun-if-changed=build.rs");
    println!(
        "cargo:rustc-env=SLATE_BUILD_TARGET={}",
        std::env::var("TARGET").expect("Cargo did not set TARGET")
    );
    link_at_fixed_address();
    write_vendored_crate("libc", "VENDORED_LIBC", &["."]);
    write_vendored_crate("mach2", "VENDORED_MACH2", &["."]);
    write_vendored_crate(
        "bitfields",
        "VENDORED_BITFIELDS",
        &["Cargo.toml.template", "build.rs", "src"],
    );
    write_vendored_crate(
        "bitfields-impl",
        "VENDORED_BITFIELDS_IMPL",
        &["Cargo.toml.template", "src"],
    );
    write_vendored_crate(
        "slate-support",
        "VENDORED_SLATE_SUPPORT",
        &["Cargo.toml.template", "src"],
    );
    write_vendored_crate(
        "slate-blocks",
        "VENDORED_SLATE_BLOCKS",
        &["Cargo.toml.template", "build.rs", "src", "c"],
    );
    write_vendored_crate(
        "aligned",
        "VENDORED_ALIGNED",
        &[
            "Cargo.toml.template",
            "LICENSE-MIT",
            "LICENSE-APACHE",
            "src",
        ],
    );
    write_vendored_crate("bitint", "VENDORED_BITINT", &["Cargo.toml.template", "src"]);
    for (name, constant) in [
        ("num-complex", "VENDORED_NUM_COMPLEX"),
        ("num-traits", "VENDORED_NUM_TRAITS"),
    ] {
        write_vendored_crate(
            name,
            constant,
            &[
                "Cargo.toml.template",
                "build.rs",
                "LICENSE-MIT",
                "LICENSE-APACHE",
                "src",
            ],
        );
    }
}
