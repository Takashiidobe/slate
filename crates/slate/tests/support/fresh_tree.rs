use std::path::{Path, PathBuf};

pub fn set_aside(dir: &Path) -> PathBuf {
    let mut previous = dir.as_os_str().to_owned();
    previous.push(".previous");
    let previous = PathBuf::from(previous);
    let _ = std::fs::remove_dir_all(&previous);
    let _ = std::fs::rename(dir, &previous);
    previous
}

pub fn keep_unchanged_mtimes(previous: &Path, dir: &Path) {
    restore(previous, dir);
    let _ = std::fs::remove_dir_all(previous);
}

fn restore(previous: &Path, dir: &Path) {
    let Ok(entries) = std::fs::read_dir(dir) else {
        return;
    };
    for entry in entries.flatten() {
        let path = entry.path();
        let old = previous.join(entry.file_name());
        let Ok(kind) = entry.file_type() else {
            continue;
        };
        if kind.is_dir() {
            restore(&old, &path);
            continue;
        }
        let Ok(modified) = std::fs::metadata(&old).and_then(|meta| meta.modified()) else {
            continue;
        };
        let same = match (std::fs::read(&old), std::fs::read(&path)) {
            (Ok(before), Ok(after)) => before == after,
            _ => false,
        };
        if same && let Ok(file) = std::fs::File::options().write(true).open(&path) {
            let _ = file.set_modified(modified);
        }
    }
}

pub fn collect_files(dir: &Path, out: &mut Vec<PathBuf>) {
    let Ok(entries) = std::fs::read_dir(dir) else {
        return;
    };
    for entry in entries.flatten() {
        if entry.path().is_dir() {
            collect_files(&entry.path(), out);
        } else {
            out.push(entry.path());
        }
    }
}

fn set_mtime(path: &Path, time: std::time::SystemTime) -> Result<(), String> {
    std::fs::File::open(path)
        .and_then(|file| file.set_modified(time))
        .map_err(|e| format!("set mtime of {}: {e}", path.display()))
}

pub fn set_fixed_mtimes(files: &[PathBuf]) -> Result<(), String> {
    let fixed = std::time::UNIX_EPOCH + std::time::Duration::from_secs(1_000_000_000);
    let dirs: std::collections::BTreeSet<&Path> =
        files.iter().filter_map(|file| file.parent()).collect();
    for path in files.iter().map(PathBuf::as_path).chain(dirs) {
        set_mtime(path, fixed)?;
    }
    Ok(())
}
