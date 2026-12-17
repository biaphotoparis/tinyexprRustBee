//! The port: tinyexpr's leaves, one module each, rewritten in safe Rust.
//!
//! This file is the project's own (a candidate cannot change it). A leaf is one file, `src/<leaf>.rs`, and one
//! function, `answer`: the bytes it is given in, the bytes it answers written at the start of `out` (which is
//! zeroed and large enough for every right answer), and their count; or `Err(())`, a refusal. What each leaf
//! answers is said in `port/LEAVES.md`. A leaf may use `std` (the standard library's numbers and collections),
//! never `unsafe`: this crate forbids it, and the project's build refuses a leaf whose text holds the word.
//!
//! One leaf is built at a time (`--cfg unit="<leaf>"`, bee/reference/build-unit): a leaf's binary holds that leaf
//! and nothing of the others.
#![forbid(unsafe_code)]

/// What every leaf is: bytes in, bytes out at the start of `out` and their count, or a refusal.
pub type Leaf = fn(&[u8], &mut [u8]) -> Result<usize, ()>;

#[cfg(unit = "number")]
pub mod number;
#[cfg(unit = "number")]
pub const ANSWER: Leaf = number::answer;

#[cfg(unit = "combin")]
pub mod combin;
#[cfg(unit = "combin")]
pub const ANSWER: Leaf = combin::answer;

#[cfg(unit = "builtins")]
pub mod builtins;
#[cfg(unit = "builtins")]
pub const ANSWER: Leaf = builtins::answer;

#[cfg(unit = "tokens")]
pub mod tokens;
#[cfg(unit = "tokens")]
pub const ANSWER: Leaf = tokens::answer;

#[cfg(unit = "interp")]
pub mod interp;
#[cfg(unit = "interp")]
pub const ANSWER: Leaf = interp::answer;
