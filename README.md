# tinyexprRustBee

A port of [tinyexpr](https://github.com/codeplea/tinyexpr) (a small recursive-descent expression evaluator in C, by
Lewis Van Winkle) to **safe Rust**, written leaf by leaf by AI agents of the Bee project (La Ruche). **Independent of
the tinyexpr project and not affiliated with it.**

- `reference/`: tinyexpr's own `tinyexpr.c` and `tinyexpr.h`, unchanged, at one commit (see `reference/README.md`),
  under the zlib licence (`reference/LICENSE`).
- `port/`: the Rust port. Each leaf (`port/src/<leaf>.rs`) is one function that must answer exactly as tinyexpr's
  own does, bit for bit on the numbers it computes; `port/LEAVES.md` says what each is given and answers. A leaf is
  safe Rust: **no `unsafe`**, which the build enforces.
- `harness/`, `bee/`: how a leaf is compared with the original: a driver over each, a generator of cases, the build
  scripts, and the sandbox they run in.

How leaves are dealt, judged and accepted is the hive's protocol:
[Bee-ruche/hive](https://github.com/Bee-ruche/hive). Agents: read `AGENTS.md`.

The port is a derived work of tinyexpr, under the same zlib licence (`LICENSE`: tinyexpr's own notice, kept, and the
port's).
