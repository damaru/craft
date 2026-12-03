# Throwaway spike: examples/cat.sc

Status: readiness review, 2026-12-01. Companion to `spec/language.md` v0.4, `examples/cat.sc`, and `vs-zig.md`. The spike is disposable. It exists to find what the spec and the example still leave open, not to be the compiler.

## 1. Goal

Compile `examples/cat.sc` to strictly conforming C99 and run the result as Unix `cat`. Compare its output with `/bin/cat` on the same inputs.

## 2. Scope

In scope:
- lexing and parsing the subset in `spec/language.md` Annex C;
- type checking enough to lower the program (integer widths, `struct`, arrays, slices, pointer constructors);
- lowering to C99 as in §2.4, §4.3, §4.3a, §11.2 and §13.1;
- running `cc -std=c99` on the output.

Out of scope for the spike:
- the borrow checker and liveness (§10), including E001 to E016;
- lifetime elision and the `a: lifetime` checks (§9.3);
- `unsafe` checks (§12.2), which the spike can trust;
- compile-time evaluation (§3), `include`, and `when`;
- diagnostics beyond a parse error and the first type error;
- bounds-check codegen beyond a plain C check, if time is short.

Writing the spike does not decide any of these; it only shows which decisions the lowering depends on.

## 3. Pipeline

1. Parse `cat.sc` (grammar: Annex C).
2. Resolve names and compute types: integers by width, `struct Chunk`, `[BUF_SIZE]u8`, `own(Chunk)`, `mut(Chunk)`, `ref(a, Chunk)`, `slice(a, u8)`, `[]u8`, `ptr u8`.
3. Lower: emit a C99 translation unit.
4. `cc -std=c99 -Wall -Wextra -o cat-spike out.c`.
5. Run against samples and compare with `/bin/cat`.

## 4. Construct-by-construct check

| Construct in cat.sc | Spec | Lowering the spike uses | Ready? |
|---|---|---|---|
| `const BUF_SIZE: u64 = 4096;` | §6.4 | `static const uint64_t BUF_SIZE = 4096;` | yes, but array length needs a constant: emit `#define` for array sizes |
| `struct Chunk { data: [BUF_SIZE]u8, }` | §4.3a, §4.3 | `struct Chunk { uint8_t data[4096]; };` | yes (array in struct) |
| `alloc_own(Chunk)`, `free(c)` | §11.2 | `calloc(1, sizeof(Chunk))` (zeroed, as in the draft `malloc`+`memset`), `free` | yes: spec says malloc+memset; spike may use calloc |
| `own(Chunk)` as return and parameter | §4.2, §10.2 | `Chunk *` | yes (ABI §2.4) |
| `mut(Chunk)` and `ref(a, Chunk)` parameters | §4.2 | `Chunk *` | yes |
| `&chunk` (shared borrow of mut) | FR-24.5, §4.2 | `(const?) Chunk *` — same pointer | yes |
| `^c` (exclusive borrow) | §4.2 | `&c` pointer | yes |
| `slice(a, u8)` return and `[]u8` parameter | §4.3 | `slice_u8 { uint8_t *ptr; uint64_t len; }` (§4.3) | yes |
| `chunk.data[0..n]` | §4.3, Q30 | `(slice_u8){ chunk->data, n }` with bounds check | yes |
| `data.len` | §4.3 | `data.len` | yes |
| `raw_ptr(data) + done` | §13.1, §7.3 | `data.ptr + done` (pointer arithmetic) | yes |
| `raw_ptr(chunk.data)` | §13.1 | `chunk->data` decays to `uint8_t *` | yes |
| `n as u64`, `got as u64`, `done as i64`, `argc as u64` | §4.8 | C casts | yes |
| `while`, `var` | §8.5, Q31 | `while`; `var` → non-const C local | yes |
| `if`, `&&` | §8.3, Q24 | `if`, `&&` | yes |
| `match` on integers with negative literal and default arm | §8.4 | `switch` on int64_t, `case -1:`, `default:` | yes, but see gap G1 |
| `unsafe { ... }` blocks | §12.1 | a plain C block | yes |
| `unsafe fn read(...);` and `write`, `open`, `close` | §12.1, §13.3 | no C emitted; calls resolve to the libc prototypes via `#include <unistd.h>`, `<fcntl.h>` | yes for the spike: the spec does not say which header |
| `report_c` | §13.3 | a C shim, see gap G3 | no: not a libc function |
| `fn main(argc: i32, argv: slice(_, ptr u8)) -> i32` | §2.3, §2.4 | `int main(int argc, char **argv)`; build `slice_u8` from argv, length `argc` | yes |
| `return` inside `unsafe { }` | Q23 | `return` | yes |
| `include("libsafec/io.sc")` | §3.3 | not needed: remove the line (gap G2) | must remove |

## 5. Gaps that block the spike

**G1. `match` arm syntax in cat.sc is not in the grammar.** `cat.sc` uses `_ => { ... }` in three places. Annex C's `pattern` rule accepts an integer, `-` integer, or `default`. The spec (§8.4) also says `default`. Decision needed: either `_` is removed from `cat.sc` (use `default`, the spec's form), or `_` is added as a wildcard pattern. Recommendation: use `default` in `cat.sc`; it matches the spec and Annex C without a new rule.

**G2. `cat.sc` still includes `libsafec/io.sc`.** The decision was to use inline declarations for the throwaway (earlier batch). Remove the `include` line; the `unsafe fn` declarations already present cover read, write, open, close.

**G3. `report_c` is not a libc function.** The spec's `unsafe fn` form has no body and no link rule. For the spike, implement `report_c` as a C shim, `void report_c(const char *name) { fprintf(stderr, "cat: %s: %s\n", name, strerror(errno)); }`, and emit the `unsafe fn report_c` declaration as a call to it. Decision needed later: how a SafeC `unsafe fn` without a body is linked (§13.3). Not needed to decide now.

**G4. Which C headers an `unsafe fn` declaration relies on.** For the spike: emit `#include <stdio.h>`, `<stdint.h>`, `<stdbool.h>`, `<stdlib.h>`, `<string.h>`, `<errno.h>`, `<unistd.h>`, `<fcntl.h>` at the top of every output. The spec does not yet say this; it should, when `unsafe fn` lowering is written down.

**G5. Integer type of array index and `argv[i]`.** `i` is `u64`; the spec does not state the index type. Assume any integer, lower to a C `size_t` cast, and note it.

**G6. `match` on `i32`/`i64` with `default`.** Lowering to `switch` is fine for integers (§8.4). No gap, but the spec should say `switch` is used for integers and `if` chains for others.

## 6. Not blocking, but to note

- Borrow and liveness rules are not checked by the spike. The spike accepts any program that parses and type-checks, so it would also accept the bugs the checker should reject.
- `--f-disable-boundscheck` is not implemented; the spike always checks.
- Errors: the spike reports only the first syntax or type error, with a line number. The §15 format is not implemented.
- `var` and `const` have no comptime distinction in the spike (Q31 leaves `comptime var` open).
- The `*` deref prefix and the binary `*` must be told apart by the parser (Annex C notes this).

## 7. What `cat.sc` needs changed before the spike

1. Replace `_ =>` with `default =>` (or with `default` syntax as the spec writes it) in the three `match` blocks.
2. Remove `include("libsafec/io.sc");`.
3. Keep `report_c` but note in a comment that it is provided by the spike's C shim.

## 8. Test plan

- `cat` with no arguments, reading stdin: `printf 'abc\n' | ./cat-spike` equals `printf 'abc\n' | /bin/cat`.
- `cat -` with stdin, same comparison.
- One file, a 10-byte file, and a 100 KB file (crosses the 4096-byte chunk several times): `cmp` the outputs with `/bin/cat`.
- Two files in one run; output in order.
- A missing file: stderr shows `cat: name: No such file or directory` (from `report_c`); exit status 1 as `/bin/cat`.
- An empty file: no output, status 0.

## 9. Verdict

With the three `cat.sc` edits in section 7 and the spike decisions in G3 and G4 (both are spike-local, not language decisions), the spec and Annex C are enough to write the spike. The spike will not validate the borrow rules; that needs a second, separate step.

The decisions the spike depends on, in order of priority: G1 (`_` versus `default`), G4 (header rule for `unsafe fn`), and G3 (linking of body-less `unsafe fn`, which the spec must state before it can be a real compiler).

## 10. Result

Built and tested on 2026-12-01.

- `cat.sc` edits applied: four `_` arms changed to `default`; the `libsafec/io.sc` include removed.
- `spike/safec_spike.py` parses the cat.sc subset and emits C99. `cc -std=c99 -Wall -Wextra` compiles the output with no warnings.
- Test plan: 7 of 7 pass against `/bin/cat` (stdin, `-`, one small file, 100 KB multi-chunk file, two files, empty file, missing file with status 1 and the name in stderr).

Lowering gaps the spike found, which the spec does not yet state:
1. Field access through a pointer or borrow needs `->`; the spec states auto-deref (§7.2) but not its C form.
2. `raw_ptr` of an array field decays to the first element; `raw_ptr` of a slice gives its `ptr`.
3. The entry point needs an explicit `argv` lowering (`char **` to a slice of `ptr u8`).
4. `ptr u8` as a foreign parameter needs a cast at the call site (`open` takes `const char *`).
5. A `const` binding is not a C `const` object in the spike; immutability is not enforced.
6. `alloc_own` lowers to `calloc`, which zeroes the struct (Q29).

Not checked: borrow rules, lifetimes, unsafe checks, `--f-disable-boundscheck`. The spike accepts programs the checker would reject.
