#!/usr/bin/env python3
"""Delete superseded cargo build units and incremental sessions.

Cargo adds a new hash directory whenever flags, features, dependencies or the
toolchain change and never removes the old one. The newest unit of each kind is
always kept; older ones go once they are more than --days old.

    python3 tools/prune_target.py                       # dry run
    python3 tools/prune_target.py --delete
    python3 tools/prune_target.py --abi-cafe --delete   # also old target/abi-cafe runs
"""

import argparse
import fcntl
import os
import re
import shutil
import time
from collections import defaultdict
from pathlib import Path

WORKSPACE = Path(__file__).resolve().parent.parent
ABI_CAFE = WORKSPACE / "target/abi-cafe"
CARGO_ROOTS = [
    WORKSPACE / "target" / name
    for name in ("test-cache", "fixture-cache", "build-fixtures-cache", "difftest-generated")
]
SHARED = WORKSPACE / "target/fixture-cache/shared"
VENDORED = WORKSPACE / "target/fixture-cache/vendored"
UNIT = re.compile(r"[0-9a-f]{16}")
SESSION = re.compile(r"(.+)-[0-9a-z]{13}")
LOCKS = (".cargo-lock", ".cargo-build-lock", ".cargo-artifact-lock")


def subdirs(path):
    with os.scandir(path) as entries:
        return [Path(e.path) for e in entries if e.is_dir(follow_symlinks=False)]


def files(path):
    for root, _, names in os.walk(path):
        for name in names:
            yield os.path.join(root, name)


def newest_mtime(path):
    return max((os.lstat(f).st_mtime for f in files(path)), default=path.stat().st_mtime)


def unit_kind(unit):
    """What the unit builds, so a library never supersedes a test or build script."""
    fingerprint = unit / "fingerprint"
    names = os.listdir(fingerprint) if fingerprint.is_dir() else []
    roles = frozenset(n.removesuffix(".json") for n in names if n.endswith(".json"))
    out = unit / "out"
    outputs = os.listdir(out) if out.is_dir() else []
    linked = any(not n.endswith((".d", ".rmeta")) for n in outputs)
    return roles, linked


def superseded(groups, cutoff):
    for paths in groups.values():
        if len(paths) < 2:
            continue
        dated = sorted(((newest_mtime(p), p) for p in paths), reverse=True)
        yield from (path for mtime, path in dated[1:] if mtime < cutoff)


def profile_victims(profile, cutoff):
    units, sessions = defaultdict(list), defaultdict(list)
    build, incremental = profile / "build", profile / "incremental"
    if build.is_dir():
        for package in subdirs(build):
            for unit in subdirs(package):
                if UNIT.fullmatch(unit.name):
                    units[package.name, unit_kind(unit)].append(unit)
    if incremental.is_dir():
        for session in subdirs(incremental):
            if match := SESSION.fullmatch(session.name):
                sessions[match[1]].append(session)
    return [*superseded(units, cutoff), *superseded(sessions, cutoff)]


def shared_victims(cutoff):
    """Shared build dirs are named <target>-<vendored contents hash>."""
    groups = defaultdict(list)
    if SHARED.is_dir():
        for path in subdirs(SHARED):
            groups[path.name.rpartition("-")[0]].append(path)
    # files under VENDORED carry a fixed mtime, so only the directory dates a copy
    copies = subdirs(VENDORED) if VENDORED.is_dir() else []
    copies.sort(key=lambda path: path.stat().st_mtime)
    old = [path for path in copies[:-1] if path.stat().st_mtime < cutoff]
    return [*superseded(groups, cutoff), *old]


def profiles(root):
    for path, names, _ in os.walk(root):
        if "build" in names or "incremental" in names:
            if any((Path(path) / lock).exists() for lock in LOCKS):
                yield Path(path)
                names.clear()


def lock_profile(profile):
    """Hold cargo's own locks, or return None when a build is running."""
    held = []
    for name in LOCKS:
        if (profile / name).exists():
            handle = open(profile / name, "r+")
            held.append(handle)
            try:
                fcntl.flock(handle, fcntl.LOCK_EX | fcntl.LOCK_NB)
            except BlockingIOError:
                for other in held:
                    other.close()
                return None
    return held


def freed_bytes(victims):
    links = defaultdict(int)
    stats = {}
    for victim in victims:
        for file in files(victim):
            stat = os.lstat(file)
            links[stat.st_ino] += 1
            stats[stat.st_ino] = stat
    return sum(s.st_blocks * 512 for ino, s in stats.items() if links[ino] == s.st_nlink)


def report(label, victims, delete):
    size = freed_bytes(victims)
    if delete:
        for victim in victims:
            shutil.rmtree(victim)
    if size >= 2**30 / 10:
        print(f"{size / 2**30:7.2f}G {len(victims):6} dirs  {label}")
    return size


def main():
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    parser.add_argument("--days", type=float, default=2, help="keep anything newer (default 2)")
    parser.add_argument("--delete", action="store_true", help="delete instead of a dry run")
    parser.add_argument("--abi-cafe", action="store_true", help="also drop old abi-cafe run dirs")
    args = parser.parse_args()
    cutoff = time.time() - args.days * 86400

    total = 0
    for victim in shared_victims(cutoff):
        held = [lock_profile(profile) for profile in profiles(victim)]
        if None in held:
            print(f"skipped, build running: {victim.relative_to(WORKSPACE)}")
        else:
            total += report(victim.relative_to(WORKSPACE), [victim], args.delete)
        for handle in (handle for handles in held if handles for handle in handles):
            handle.close()
    for root in CARGO_ROOTS:
        subtotal = 0
        for profile in profiles(root):
            held = lock_profile(profile)
            if held is None:
                print(f"skipped, build running: {profile.relative_to(WORKSPACE)}")
                continue
            victims = profile_victims(profile, cutoff)
            subtotal += report(profile.relative_to(WORKSPACE), victims, args.delete)
            for handle in held:
                handle.close()
        print(f"{subtotal / 2**30:7.2f}G total for {root.relative_to(WORKSPACE)}")
        total += subtotal
    if args.abi_cafe and ABI_CAFE.is_dir():
        runs = [run for run in subdirs(ABI_CAFE) if newest_mtime(run) < cutoff]
        total += report(ABI_CAFE.relative_to(WORKSPACE), runs, args.delete)
    print(f"{total / 2**30:7.2f}G {'deleted' if args.delete else 'reclaimable; pass --delete'}")


if __name__ == "__main__":
    main()
