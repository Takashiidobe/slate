# Releasing

Release the six crates together from the workspace root using the pinned Rust
nightly. The GitHub workflow publishes them to crates.io, creates a GitHub
release with binary archives, and deploys the browser demos.

## Prepare a release

1. Run `tools/release.sh patch` (or `minor` or `major`). It updates the six
   package versions, their workspace dependency requirements, and `Cargo.lock`.
2. Verify the packages together, including their unpublished dependencies:

   ```sh
   cargo package -p slate-ir -p slate-parser -p slate-analysis -p slate-sysroots -p slate-cargo-toml -p slate-c2rust --all-features --locked
   ```

3. Run the applicable release nextest profiles in
   [AGENTS.md](AGENTS.md#testing).
4. Review and commit the changes, and push the commit before pushing its tag.

`slate-mutate`, `slate-intrinsic-gen`, and `slate-libc-gen` are development
tools and are not part of the release.

## Release through GitHub

Configure
[crates.io trusted publishing](https://crates.io/docs/trusted-publishing) for
each of the six crates, with `release.yml` as the workflow and `release` as the
environment. The first publication of a new crate must be manual before its
trusted publisher can be configured. `slate-ir` is new in this layout, so its
first publication is manual and must precede `slate-parser`, which depends on it. The workflow uses temporary tokens. The
`release` environment also needs `NETLIFY_AUTH_TOKEN` for the demo deploys.

Tag the release commit with its exact package version and push the tag. For
example, replace the version below with the version produced by the bump script:

```sh
git tag v1.2.3
git push origin v1.2.3
```

The workflow checks every package version against the tag and publishes in this
order: `slate-ir`, `slate-parser`, `slate-analysis`, `slate-sysroots`, `slate-cargo-toml`,
then `slate-c2rust`. Release runs are serialized. Existing crate versions are
skipped, so rerun a failed workflow to continue a partial publication. Check the
Actions run for the publish, release, binary, and Netlify jobs; the GitHub
release is created before the binary and demo jobs finish.

The release includes `slate` and `slate-parser` archives and SHA-256 checksums
for `x86_64-unknown-linux-gnu`, `x86_64-apple-darwin`, `aarch64-apple-darwin`,
and `x86_64-pc-windows-msvc`. Install them with `cargo binstall slate-c2rust`
and `cargo binstall slate-parser`.

## Publish manually

If GitHub publishing is unavailable, authenticate with `cargo login` and publish
in dependency order:

```sh
cargo publish -p slate-ir --all-features --locked
cargo publish -p slate-parser --all-features --locked
cargo publish -p slate-analysis --all-features --locked
cargo publish -p slate-sysroots --all-features --locked
cargo publish -p slate-cargo-toml --all-features --locked
cargo publish -p slate-c2rust --all-features --locked
```

Use `--dry-run` to check an individual package. Its published dependencies must
already be available on crates.io. Manual publication does not create the GitHub
release, upload binaries, or deploy the demos; push the matching tag and run the
workflow to complete those steps.
