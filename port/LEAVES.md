# The leaves of the port

A leaf is one file, `port/src/<leaf>.rs`, and one function:

```rust
pub fn answer(input: &[u8], out: &mut [u8]) -> Result<usize, ()>
```

`input` is the case; the answer is written at the start of `out` (zeroed, `12 × input.len() + 64` bytes) and its
length returned; `Err(())` is a **refusal**. The original is the specification, quirks included
(`reference/tinyexpr.c`, which `harness/c/reference_driver.c` includes whole and calls leaf by leaf). The judge draws
cases when it judges and compares every answer with the original's, byte for byte.

## What a leaf's file may hold

- Safe Rust, edition 2021, rustc 1.75 (use nothing newer). **No `unsafe`**: the crate forbids it, and the build
  refuses a file that holds the word.
- `std` is allowed: its numbers (`f64::sin`, `powf`, `%`, …, which call the same C library the original does),
  `Vec`, `String`, `Box`, and the rest of what does not touch the machine.
- The build refuses a file that holds one of these words, comments and strings included: `static` (a lifetime
  `'static` is fine), `unsafe`, `extern`, `macro_rules`, `include`, `include_str`, `include_bytes`, `env`, `option_env`,
  `concat_idents`, `asm`, `global_asm`, `mod`, `fs`, `process`, `net`, `io`, `os`, `thread`, `ffi`, `Instant`,
  `SystemTime`, `compile_error`, `alloc`; the character `#` (no attribute, no raw string); and a type written
  `for<'a> …`. A leaf touches no file, no process, no clock and no network, and reads nothing but its `input`.
- One file, at most 65536 bytes. A leaf does not call another leaf: each is built alone.

## Numbers

A number is given and answered as the 8 bytes of its IEEE 754 double, **little-endian** (`f64::to_le_bytes`,
`from_le_bytes`). Every NaN is answered as the one NaN `0x7ff8000000000000` (`f64::NAN.to_bits()` is that on the
machines of the judge); every other double is answered as it is, bit for bit (`-0.0` is not `0.0`, and an infinity is
one). A number the original computes with the C library (`sin`, `pow`, `fmod`, …) must be that library's answer.

## `number`: the original's `parse_number`

The original reads a number from the text it is given, by hand. **Input**: the text (at most 64 bytes, no zero byte:
a case with one is refused, and so is a longer one). **Answer** (13 bytes): one byte, `0` if the original reads a
number and `1` if it reports an error (a lone `.`, or no digit at all); the 8 bytes of the number read (`0.0` for an
error); then the count of bytes the original read, a `u32` little-endian (`0` for an error). The original's text ends
where the input does.

## `combin`: the original's `fac`, `ncr` and `npr`

**Input** (17 bytes, else refused): one byte, `0` for `fac`, `1` for `ncr`, `2` for `npr` (another is refused); two
doubles, `a` then `b`. `fac` reads `a` alone. **Answer** (8 bytes): the double the original's function gives.

## `builtins`: the original's table of functions, but the combinatorics

The original keeps its functions in a table, in alphabetical order, whose places are:
0 `abs`, 1 `acos`, 2 `asin`, 3 `atan`, 4 `atan2`, 5 `ceil`, 6 `cos`, 7 `cosh`, 8 `e`, 9 `exp`, 10 `fac`, 11 `floor`,
12 `ln`, 13 `log`, 14 `log10`, 15 `ncr`, 16 `npr`, 17 `pi`, 18 `pow`, 19 `sin`, 20 `sinh`, 21 `sqrt`, 22 `tan`,
23 `tanh`. `log` is the logarithm in base 10 (`TE_NAT_LOG` is not defined), `ln` the natural one.
**Input** (17 bytes, else refused): the place of a function (one byte; 10, 15, 16 and anything past 23 are refused:
`fac`, `ncr` and `npr` are `combin`'s), then two doubles, `a` and `b`. A function of no argument reads none, of one
reads `a`. **Answer** (8 bytes): the double the function gives.

## `tokens`: the original's `next_token`

The original cuts a text into tokens, one `next_token` at a time. Here the variables `x`, `y` and `z` are known
(and no other name), and no closure. **Input**: the text (at most 256 bytes, no zero byte). **Answer**: the tokens
`next_token` gives from the start, one after the other, up to and including the first token that ends the text or is
an error (and no more than 300 tokens). Each token is: one byte, its kind; then the count of bytes of the text read
so far (a `u16` little-endian: white space before and after the token's own characters included, as the original
leaves its `next` pointer); then what its kind adds:

| Kind | Token | What follows |
| --- | --- | --- |
| 0 | the end of the text | nothing (the last token) |
| 1 | an error | nothing (the last token) |
| 2 | a comma | nothing |
| 3 | `(` | nothing |
| 4 | `)` | nothing |
| 5 | a number | its 8 bytes |
| 6 | a variable | one byte: 0 for `x`, 1 for `y`, 2 for `z` |
| 7 | an operator | one byte, its precedence (the original's `PREC_…`, in the order of its `enum`: `PREC_NONE` 0 … `PREC_POW` 8); one byte, its place in the list below |
| 8 | a function | one byte, its place in the original's table of functions (see `builtins`) |

The operators' places: 0 `+`, 1 `-`, 2 `*`, 3 `/`, 4 `^`, 5 `%`, 6 `!=`, 7 `!`, 8 `==`, 9 `<=`, 10 `<`, 11 `>=`,
12 `>`, 13 `&&`, 14 `||`.

## `interp`: the original's `te_interp` and `te_compile`, then `te_eval`

**Input** (at least 49 bytes, at most 1199, else refused): one byte, the mode, `0` or `1` (another is refused); six
doubles (48 bytes): `x`, `y`, `z`, then `x`, `y`, `z` again; then the expression (at most 1150 bytes, no zero byte).
In mode 0 the original is asked `te_interp(expression, &error)`: no variable is known, and the doubles are not
read. In mode 1 it is asked `te_compile` with `x`, `y` and `z` known, and, if that gives an expression, `te_eval`
of it with `x`, `y` and `z` as the first three doubles, then `te_eval` again with them changed to the last three.

**Answer**: where the original reports an error (`error` is not 0, or `te_compile` gives nothing), the byte `1` and
the error, an `i32` little-endian (5 bytes); where it does not, the byte `0` and the value `te_eval` (or
`te_interp`) gives (the 8 bytes), and, in mode 1, the second value (8 bytes more: 17 bytes in all). The expression
the original takes is the whole of the input after the doubles, as one text.
