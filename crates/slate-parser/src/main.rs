#![deny(
    clippy::unwrap_used,
    clippy::expect_used,
    clippy::panic,
    clippy::unreachable,
    clippy::todo,
    clippy::unimplemented,
    clippy::disallowed_macros
)]

use std::env;
use std::io;

#[cfg(not(target_family = "wasm"))]
fn main() -> miette::Result<()> {
    std::thread::Builder::new()
        .stack_size(slate_parser::cli::STACK_SIZE)
        .spawn(run)
        .map_err(|error| miette::miette!(error))?
        .join()
        .map_err(|_| miette::miette!("parser thread panicked"))?
}

#[cfg(target_family = "wasm")]
fn main() -> miette::Result<()> {
    run()
}

fn run() -> miette::Result<()> {
    let args: Vec<String> = env::args().skip(1).collect();
    let stdout = io::stdout();
    let stderr = io::stderr();
    slate_parser::cli::run_with_writers(&args, &mut stdout.lock(), &mut stderr.lock())
}
