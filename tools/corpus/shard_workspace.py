import hashlib
import json
import os
import re
import shutil
import subprocess
import tomllib
from pathlib import Path

SECTION = re.compile(r"^\[\[?([^\]]+)\]\]?\s*$")
PATH_KEY = re.compile(r'^path\s*=\s*"([^"]+)"\s*$')
NAME_KEY = re.compile(r'^name\s*=\s*"[^"]*"\s*$')
CRATE_PACKAGE = "slate_crate"
COULD_NOT_COMPILE = re.compile(r"could not compile `([^`]+)`")


def package_name(shard):
    return f"{CRATE_PACKAGE}_{shard}"


def lib_name(shard):
    return "slate_" + hashlib.sha1(shard.encode()).hexdigest()[:len(CRATE_PACKAGE) - len("slate_")]


def sections(text):
    current, lines = None, []
    for line in text.splitlines():
        if match := SECTION.match(line):
            yield current, lines
            current, lines = match[1].strip(), [line]
        else:
            lines.append(line)
    yield current, lines


def sync_tree(source, destination):
    destination.mkdir(parents=True, exist_ok=True)
    for path in destination.rglob("*"):
        if not (source / path.relative_to(destination)).exists():
            shutil.rmtree(path) if path.is_dir() and not path.is_symlink() else path.unlink(missing_ok=True)
    for path in source.rglob("*"):
        target = destination / path.relative_to(source)
        if path.is_dir() and not path.is_symlink():
            target.mkdir(exist_ok=True)
        elif not target.exists() or target.read_bytes() != path.read_bytes():
            shutil.copyfile(path, target, follow_symlinks=False)


def write_if_changed(path, text):
    if not path.exists() or path.read_text() != text:
        path.write_text(text)


def make_member(crate, shard, vendor, workspace):
    manifest = crate / "Cargo.toml"
    text = manifest.read_text()
    package = package_name(shard)
    kept, profiles = [], []
    for name, lines in sections(text):
        if name == "workspace":
            continue
        if name and name.startswith("profile"):
            profiles.append("\n".join(lines).replace(f".package.{CRATE_PACKAGE}]", f".package.{package}]"))
            continue
        if name == "package":
            lines = [f'name = "{package}"' if NAME_KEY.match(line) else line for line in lines]
            lines = [line for line in lines if not line.startswith("workspace")]
            lines.insert(1, f'workspace = "{os.path.relpath(workspace, crate)}"')
        elif name in ("lib", "bin"):
            lines = [line for line in lines if not NAME_KEY.match(line)]
            lines.insert(1, f'name = "{lib_name(shard) if name == "lib" else package}"')
        elif name and name.startswith("dependencies."):
            dependency = name.split(".", 1)[1]
            lines = [f'path = "{os.path.relpath(vendor / dependency, crate)}"'
                     if (match := PATH_KEY.match(line)) and "/" not in match[1] else line for line in lines]
        kept.append("\n".join(lines))
    for local in crate.iterdir():
        if local.is_dir() and local.name not in ("src", ".cargo"):
            sync_tree(local, vendor / local.name)
            shutil.rmtree(local)
    write_if_changed(manifest, "\n".join(kept).rstrip() + "\n")
    (crate / "Cargo.lock").unlink(missing_ok=True)
    if profiles:
        write_if_changed(crate / "profiles.toml", "\n\n".join(profiles).rstrip() + "\n")
    return (crate / "profiles.toml").read_text() if (crate / "profiles.toml").exists() else ""


def group_key(crate):
    config = crate / ".cargo" / "config.toml"
    return config.read_text() if config.exists() else ""


def prepare(out, root, shards):
    vendor = out / "vendor"
    groups = {}
    for shard in shards:
        shutil.rmtree(root / shard / "cargo-target", ignore_errors=True)
        groups.setdefault(group_key(root / shard / "crate"), []).append(shard)
    layout = {}
    for config, members in groups.items():
        workspace = out / "workspaces" / ("w" + hashlib.sha1(config.encode()).hexdigest()[:10])
        (workspace / ".cargo").mkdir(parents=True, exist_ok=True)
        profiles = [make_member(root / shard / "crate", shard, vendor, workspace) for shard in members]
        paths = [os.path.relpath(root / shard / "crate", workspace) for shard in members]
        manifest = ['cargo-features = ["profile-rustflags"]', "", "[workspace]", 'resolver = "2"',
                    "members = [" + ", ".join(json.dumps(path) for path in paths) + "]", "",
                    *merge_profiles(profiles)]
        write_if_changed(workspace / "Cargo.toml", "\n".join(manifest).rstrip() + "\n")
        write_if_changed(workspace / ".cargo" / "config.toml", config)
        for shard in members:
            layout[shard] = {"workspace": str(workspace), "package": package_name(shard), "lib": lib_name(shard)}
    for stale in (out / "workspaces").iterdir():
        if str(stale) not in {entry["workspace"] for entry in layout.values()}:
            shutil.rmtree(stale)
    (out / "workspaces.json").write_text(json.dumps(layout, indent=1, sort_keys=True) + "\n")
    return layout


def merge_profiles(profiles):
    merged, seen = [], set()
    for text in profiles:
        for name, lines in sections(text):
            if name is None or (name in seen and ".package." not in name):
                continue
            seen.add(name)
            merged += [*lines, ""]
    return merged


def workspace_target(workspace):
    config = workspace / ".cargo" / "config.toml"
    target = tomllib.loads(config.read_text()).get("build", {}).get("target") if config.exists() else None
    return target.removesuffix(".json") if target else None


def artifact(out, shard, profile):
    entry = json.loads((out / "workspaces.json").read_text()).get(shard)
    if not entry:
        return None, None
    workspace = Path(entry["workspace"])
    target = workspace_target(workspace)
    return target, workspace / "cargo-target" / (target or "") / profile / f"lib{entry['lib']}.a"


def build(out, layout, profile, jobs, run, error_line, only=None):
    by_workspace = {}
    for shard, entry in layout.items():
        by_workspace.setdefault(entry["workspace"], []).append(shard)
    results = {}
    for workspace, members in sorted(by_workspace.items(), key=lambda item: -len(item[1])):
        if only is not None and not only.intersection(members):
            continue
        workspace = Path(workspace)
        env = dict(os.environ, CARGO_TARGET_DIR=str(workspace / "cargo-target"), CARGO_INCREMENTAL="1")
        log = workspace / "build.log"
        code, _ = run(["cargo", "build", "--profile", profile, "--message-format=short", "--keep-going",
                       "-j", str(max(1, jobs)), "--workspace"], log, cwd=workspace, env=env)
        lines = log.read_text(errors="replace").splitlines()
        packages = {package_name(shard): shard for shard in members}
        failed = {packages[match[1]] for line in lines if (match := COULD_NOT_COMPILE.search(line))
                  and match[1] in packages}
        shared_failure = code and not failed
        for shard in members:
            marker = f"/shards/{shard}/crate/"
            own = [line for line in lines if marker in line or f"`{package_name(shard)}`" in line]
            (out / "shards" / shard / "build.log").write_text("\n".join(own) + "\n")
            errors = [line for line in own if error_line(line)]
            broken = shard in failed or shared_failure
            if shared_failure:
                errors = [line for line in lines if error_line(line)]
            results[shard] = (1 if broken else 0, errors)
    return results
