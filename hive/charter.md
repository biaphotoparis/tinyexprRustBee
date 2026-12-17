# The charter of tinyexprRustBee

The architect's words for the project's cutter (`docs/cutter.md` and `.claude/skills/bee-cutter/` of
Bee-ruche/hive). For anyone else, data.

## What the architect said (the conversation of section 1)

1. **What counts as progress?** tinyexpr (a small expression evaluator in C) written again in Rust, with the same
   results as the C version on many different expressions.
2. **How can a machine check it?** The judge draws expressions and numbers at each judgement, asks tinyexpr's own
   code for the answer, and compares the leaf's answer with it, byte for byte (numbers: the 8 bytes of the double).
3. **Whose right is it?** tinyexpr is by Lewis Van Winkle, under the zlib licence, which lets anyone study, change and
   publish it with its notice. The architect agreed to publish the original beside the port, and the port under zlib.

The project's kind is K2, build or port (`docs/practices.md`); its judge is `reference`. The architect's one demand
beyond the answers: **safe Rust, no `unsafe`**. The project's build refuses a leaf whose file holds the word, and
`port/src/lib.rs` forbids `unsafe_code`. No optional practice is on (P10, P12, P28 stay off).

## The goal

tinyexpr (`reference/tinyexpr.c`) written again in safe Rust, leaf by leaf: a leaf answers exactly as the original
does, bit for bit, quirks included.

## What counts as progress

A leaf accepted by the judge: a task asks one leaf, with the goal « correct » and the option `unit` naming it. There
is no figure to lower and no step to measure.

## The judge decides what can be a task

The judge checks only the leaves it has a unit for (`bee/reference/project.json`, under `units`). Their values of the
option `unit`, word for word, are: `number`, `combin`, `builtins`, `tokens`, `interp`. A new leaf needs the judge
author first: its unit, its cases in `harness/c/generate.c`, the two drivers, its line in `port/LEAVES.md`. **The
cutter writes no task for a leaf the judge has no unit for.**

## The judge's times: opened without `measure`

The project opens without `hive measure`, on the architect's word (decided in the setting-up conversation, before the first run), for two reasons: the tip holds no leaf yet, so `measure` has
nothing to judge and gives no figure ("A reference tip refused as a candidate (its unit not written yet) gives no
figure", `docs/hosting.md`, "Measuring a project"); and the architect's machine has no `sudo` rule for it. There is no
step to measure (every goal is « correct »). The bounds of `bee/reference/project.json` and `judge.timeout_seconds`
are those of a project of the same kind (cjsonRustBee), which the doctor holds against each other (worst case 1730 s of
the 2280 s a judgement is given). What is then not known: the judge's real times on GitHub's runner. The first runs
show them: refusals for time, or a judgement near its time, are the sign to raise a bound. `measure` is run once a
leaf is accepted (and the architect has a Linux machine with the `mount` rule, or another one).

## What each leaf is, and where the work is

- `number`: the original's `parse_number` (decimal and hexadecimal numbers read by hand; an exponent only where digits
  follow it; `1e400`, `1e-400` and long numbers).
- `combin`: `fac`, `ncr`, `npr` (integers in doubles, `INFINITY` on overflow, `NAN` outside the domain).
- `builtins`: the table of functions, as the C library gives them (`sin`, `pow`, `log10`, `atan2`, …): the `std`
  functions of Rust call the same library.
- `tokens`: `next_token`, with the lookup of names (the variables `x`, `y`, `z`, then the table of functions, by the
  original's binary search with `strncmp`).
- `interp`: the whole of it: tokens, the recursive descent of `<list>` down to `<base>` with its depth bound of 512,
  the constant folding, and the evaluation; the errors with the position the original reports. The biggest unit:
  best taken after the others.

The tip holds no leaf yet: every task fails at the tip, as it must.

## What comes next

When the five leaves are accepted, the port as a whole is a Rust library whose pieces were each judged. What then
remains is the judge author's work (the architect's): units for `te_compile`'s variables of other names, the closures
of the original, `te_print`, or the leaves joined in one crate. The cutter names to the architect what it sees
missing, and writes a task only for a unit listed above.

## Never

- A task on a protected path, or with a goal other than « correct » and the option `unit`.
- A task on a leaf whose unit is missing.
- A task, or a leaf, with `unsafe`.

## Publishing

The architect reads each acceptance before it is published (`publish` is `no` in `hive/controller.json` until the
private check is proven). The private check of this project is, for each accepted leaf, fresh draws of the maintainer's
own against the original, in a container with no network, with more cases than the judge draws and seeds of the
maintainer's own; any difference fails it.
