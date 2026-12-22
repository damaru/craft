# Translating C programs to Craft

This is the C→Craft contract for every area under `ext-tests/`.  The
`c-tests/` area is the reference: every `ok_NNNNN.craft` there is the
translation of `refs/c-testsuite/tests/single-exec/NNNNN.c`, keeping the
original number.  `gcc-torture/`, `clang-c/`, `gcc-dg/` and `zig-tests/`
follow the same rules.  The translation must stay inside the C-equivalent subset of Craft: no
borrow checker, no generics/templates, no requirements or proofs, no
`own`/`gc`, no `Option`/`Result`, no `defer`, no `when`/`quote`, no methods,
no slices or ranges as values. `match` replaces C `switch` (it is the same
construct with no fall-through), `str`/arrays replace C character arrays, and
`ptr` replaces C raw pointers (see "Pointers").

The program keeps the C program's behaviour: exit status 0 means the C test
passed, and the `// run:` lines record the C test's `.expected` stdout.

## Two levels of acceptance

This suite has two gates, and they are not the same:

* **`craft check`** — the mode of every area today. A test passes when the
  checker reports no errors (and no unlisted warnings). Re-measured
  2026-12-16 at master `94d2610`: `gcc-torture` **1741 passed, 185 skipped,
  0 failed** of 1926, and `clang-c` 1423/1424. The older `c-tests`
  translations were 220/220 when measured 2026-12-14 at `9e6464c`, but most
  fail now: the E400/E401 `unsafe` gates landed after that area was
  reviewed, so its bare pointer dereferences and `var` global accesses are
  rejected until wrapped in `unsafe`. Re-measure after any compiler change
  that touches the `unsafe` gate, since that migrates every area at once.
  In check mode an `// xfail:` only makes sense for a file that actually
  fails `craft check`; an emitter-only gap that passes check must not be
  marked (it would be an XPASS failure).
* **`craft build` + run** — the C emitter (native slice). Measured
  2026-12-14 at `a0ace8c`: **136 of 220 `c-tests` build** (62 `E600-slice`,
  22 generated-C errors, the rest succeed). Do not switch an area's mode to
  `run` until that area builds in full.

The rest of this document is written for the first gate; see "Known gaps" for
what blocks the second.

## File layout

A test is one file, `ok_NNNNN.craft`, whose first lines are `//` directive lines:

```
// source: refs/c-testsuite/tests/single-exec/00001.c
// tags: portable c89
// exit: 3
// run: hello
// xfail: foreign calls are not type-checked yet (E399)
// skip: no Craft equivalent for <reason>
// c-note: rewrite: duff's device switch+do-while written as a loop
```

* `source:` — the C file this came from (required, first directive).
* `tags:` — the `.c.tags` of the C file, space separated (required).
* `exit:` — the program's exit status, only when it is not 0.
* `run:` — one expected stdout line, repeatable; write them only when the C
  file has a non-empty `.c.expected`. The runner ignores `exit:`/`run:` in
  `check` mode and honours them when the area's mode becomes `run`.
* `xfail:` — the file is translated but the compiler cannot accept it yet,
  because the checker rejects the form (see "Translation-level gaps").
  In a `check`-mode area an emitter-only gap ("Emitter gaps") is not an
  `xfail:` — the file passes `check`, so marking it would be an XPASS
  failure; emitter gaps matter once the area's mode is `run`. The reason
  names the gap. Drop the directive once the gap closes and the test passes.
* `skip:` — no translation is possible; the reason says why. Prefer
  translating with `unsafe`/`ptr` over skipping.
* `c-note:` — free text recording any place where the Craft code had to be
  restructured instead of translated form-for-form.

Nothing may precede the directive block, and the block ends at the first line
that does not start with `//`.

## Types

| C | Craft |
| --- | --- |
| `int` | `i32` |
| `unsigned int` | `c_uint` |
| `short` / `unsigned short` | `c_short` / `c_ushort` |
| `long` / `unsigned long` | `c_long` / `c_ulong` |
| `long long` / `unsigned long long` | `c_longlong` / `c_ulonglong` |
| `char` / `signed char` / `unsigned char` | `c_char` / `c_schar` / `c_uchar` |
| `size_t` | `usize` |
| `ptrdiff_t` | `isize` |
| `float` / `double` | `f32` / `f64` |
| `long double` | `f64` (there is no wider float type) |
| `_Bool`, and `int` used as a predicate | `bool` for the predicate (locals and parameters build fine) |
| `int a[5]` | `var a: [5]i32 = [...]` |
| `int a[5][2]` | `var a: [5][2]i32 = [[..], [..]]` |
| `enum E` | `enum E { A, B = 3 }` |
| `struct S { int x; }` | `struct S { x: i32 }` (named; C anonymous structs get a name) |
| `union U { int a; float b; }` | `union U { a: i32, b: f32 }` |
| `char *p = "hi"` | `var s: str = "hi"` (`s[i]` is a `u8`) |
| `T *p` | `var p: ptr T` (see "Pointers") |
| `int (*f)(int)` | `var f: (i32) -> i32` |

Use the `c_*` type whenever the C source names the C type, so the widths match;
`i32` is only for C `int`.

Integer literals are range-checked against the C99 minimum widths, not the
host widths (`E313`): a literal in a `c_uint` context tops out at 65535.
Enum members are not in scope unqualified: write `E.A` in values and in
`match` patterns alike (`E200`).

**Octal literals (silent difference from C):** Per spec §5 / Q35, a
leading-zero integer literal in Craft is **decimal**, not octal — octal uses
the `0o` prefix. Copying a C octal literal verbatim silently changes its value
(for example, C `053` is octal 43, whereas Craft `053` is decimal 53). Always
rewrite C octal literals as `0oNN` (e.g. `053` → `0o53`, `024` → `0o24`) or as
their explicit decimal values, and record any non-obvious rewrite in a
`// c-note:`.

## Declarations and statements

* `int x;` → `var x: i32 = 0;` (Craft needs a value; C locals are
  uninitialised, so zero is a deliberate choice — say so in a `c-note:` only
  when the test relies on the value being set later).
* `int x = 1;` → `var x: i32 = 1;`; a value never re-assigned → `const`.
* File-scope definitions (`int x = 0;`, `struct S s = {...};`) become item
  level `var` / `const` / `struct` / `enum` items. A `const` rejects float
  fields (`E603`), `null` elements (`E601`) and function-pointer tables
  (`E511`); use a file-scope `var` for those and read it inside `unsafe`.
* `int a, b;` → two `var` lines.
* Designated initialisers `struct S s = { .b = 2, .a = 1 };` → `var s: S =
  S { b: 2, a: 1 };`. Omitted fields stay omitted (they zero-fill); C `{0}`
  becomes `{}` or the first field set to 0.
* Array initialisers: `int a[4] = {1,2};` → `var a: [4]i32 = [1, 2, ..];`
  (`..` zero-fills the rest); `int a[16];` → `var a: [16]i32 = [0, ..];`.
* `i++`, `++i`, `i--`, `--i` → `i += 1` / `i -= 1` as their own statement. When
  the C value of the expression is used, sequence the two steps explicitly and
  note it in a `c-note:`.
* Comma expressions `a = (b, c)` → separate statements.
* `e ? x : y` → `if (e) { x } else { y }` (an expression in Craft).
* A nested `if` expression as the tail of an `else` block, or as the sole
  statement of an `if` branch, fails `E300` ("block has no tail
expression"): sequence it through a temporary `var`, or flatten to an
  `else if` chain.
* `for (;;)` → `while (true)`. `for (i = 0; i < n; i++)` →
  `for (var i: i32 = 0; i < n; i += 1)`. `for (i in 0..n)` is also fine when the
  loop counter only counts. A second `for (var i: ...)` in the same block
  is a redeclaration (`E201`): give later loops a distinct counter name.
* `do { B } while (c);` → `while (true) { B; if (!c) { break; } }`, with a
  `c-note:`.
* `switch` → `match (v) { 1 => { ... } 2 | 3 => { ... } default => { ... } }`.
  Patterns may be literals, `|` lists and ranges (`'a' ..= 'z'`, `0 ..= 2`).
  The checker accepts `|`, and the emitter lowers a `|` arm whose alternatives
  bind no names (literal and range sets). An arm whose alternatives bind is
  still `E600-slice`: spell it as a range when the values are contiguous, or
  repeat the arm (see "Known gaps").
  Fall-through does not exist: repeat the shared tail in each arm and record it
  in a `c-note:`. `break` inside a C `switch` becomes the end of the arm.
  `true`/`false` are not usable as match patterns — use `if`/`else` on `bool`.
  Enum patterns must be qualified (`E.A`). Negative literal patterns can
  draw spurious `E303` unreachable-arm warnings; match on a shifted value
  (`v + 2`) with nonnegative patterns instead.
* Labeled `break`/`continue` (`outer: while ... { break outer; }`) replace C
  gotos that leave a loop; record the rewrite in a `c-note:`.
* `sizeof` / `alignof` take a **type** (`spec/language.md` §7.1, Q146),
  never an expression, so a C `sizeof(expr)` is spelled
  `sizeof(typeof(expr))` (`alignof(typeof(expr))`); for an array, name the
  type directly: C `sizeof(a)` on `i8 a[16]` is `sizeof([16]i8)`. The result
  is `usize`. Both forms type-check, build and run now (re-checked
  2026-12-16) — do not mark them `xfail:`. An array *length* may be a
  literal, an item-level `const`, or a function-local `const`
  (`const N: usize = 16;` used as `[N]i32` checks and builds).
* `!`, `-`, `~`, `&`, `|`, `^`, `<<`, `>>` keep their C spellings. Mixed
  bitwise operators at one level need parentheses (`a & b == c` in C is
  `(a & b) == c`, written `((a & b)) == c` is not enough — Craft parses `&`
  tighter than `==`, so `x & y == 0` already means `(x & y) == 0`; writing
  `x & (y == 0)` would be the C meaning). Never chain two different bitwise
  operators without parentheses: it is error E108. `^` and `|` are not
  defined on `bool` (`E300`): use `!=`/`||` on predicates, or convert to
  `i32` for xor. Integer `&&`/`||` operands need `!= 0`, with the `bool`
  result cast back with `as i32`/`as c_int` when the C value is used.
* Integer conversions are never implicit: every C conversion needs `as`.
  `x = x + 1` on a `c_short` is `x = (x + 1) as c_short;`, mixing `usize` and
  an `i32` needs `as usize`, comparing a `c_char` with a character literal
  needs `'h' as c_char`. Craft integer arithmetic wraps modulo 2^n for every
  integer type, which is C's unsigned behaviour and differs from C's signed
  overflow UB; that difference never changes the result of these tests.
* Traps: Craft bounds-checks every index, traps on `/ 0`, `% 0`, a bad shift
  count and a trapping `as`. A C test that relies on such UB cannot be given a
  passing `ok_` translation: use `// skip:` naming the UB. Indexing a
  `[0]T` member is `E300` even when the read is dead: widen the member to
  `[1]T` or read the following member instead.
* A label directly before a `var` declaration makes later uses of that
  variable unresolved (`E200`): declare the variable before the label.

## Pointers

C raw pointers become `ptr T`. At current HEAD every raw-pointer operation
except forming and assigning the pointer requires an `unsafe` block:
dereferencing (`*p`, `**pp`, read or write), indexing `p[i]`, pointer
arithmetic (`p = p + 1`), pointer-to-integer and integer-to-pointer casts,
and pointer ordering comparisons fail outside `unsafe` with `E400`.
`return` and `break` inside `unsafe { ... }` are fine. These are safe:
taking an address (`(&x) as ptr T`), assigning a pointer variable, calling
through a pointer, and comparing a pointer with `null`. Differences of two
pointers are not defined (`E300` even inside `unsafe`): cast both to
`usize` inside `unsafe` and subtract. `p[i]` inside `unsafe` is exactly
`*(p + i)` and builds and runs. A field through a pointer is always
explicit: `(*p).f` inside `unsafe`; `p.f` is `E200` everywhere.

Reading, writing or borrowing a file-scope `var` is likewise `unsafe`-only
(`E401`), and an item-level initializer has no `unsafe` context at all: a
global `var p: ptr T = (&x) as ptr T;` does not check. Initialize such
globals in `main` inside `unsafe`, or make a never-written global `const`.

Write the translation in that shape — `(&x) as ptr T` outside `unsafe`,
and `unsafe { ... }` around every dereference, index, pointer arithmetic
and pointer/integer cast:

```c
int x = 5, *p = &x; (*p)++; return x;
```

```sc
fn main() -> i32 {
    var x: i32 = 5;
    var p: ptr i32 = null;
    p = (&x) as ptr i32;
    unsafe {
        *p = *p + 1;
    }
    return x;
}
```

`p++` → inside `unsafe`, `p = p + 1`. `**pp` → `**pp` inside `unsafe` (two
derefs, no nesting of blocks). `T *p = arr;` →
`var p: ptr T = (&arr[0]) as ptr T;` (or keep a local pointer from
`(&x) as ptr T`). `raw_ptr(arr)` type-checks but the emitted C calls an
undefined `sc_F7raw_ptr`, so it still does not build — prefer
`(&arr[0]) as ptr T`; `raw_ptr` of a string literal needs a place (`E306`):
use a named `str` const or a `[N]c_char` array. A pointer compared to
`0`/`NULL` compares to `null`. Keep `ptr` + dereferences; do not swap in
borrows (`&x`, `mut(x)`, `ref`) or `own`, that is the C-level translation.
A `ptr` **parameter** is immutable like any parameter (`E003`): declare it
`var` (`fn f(var p: ptr T)`) when the body steps it or writes through it,
or copy it into a local pointer, and record the shape in a `c-note:`.
Casting a function value itself to an integer or to `ptr void` is `E314`:
take its address first, `((&f) as ptr void) as c_ulong`, inside `unsafe`.

## Foreign code and the preprocessor

Prefer `cinclude` — it is the supported path and it emits the real
`#include`, so the C declaration is authoritative:

```sc
use io = cinclude("stdio.h");
...
    io.printf("%d\n", v);
```

The supported header set is whatever `compiler/prelude/c99.craft` lists, and it
is derived from that file, not duplicated: `stdio.h`, `stdlib.h`,
`string.h`, `math.h`, `ctype.h`, `stdint.h`, `stdbool.h`, `stddef.h`,
`limits.h`. Anything else is `E600-slice` and must be `// skip:`.

An explicit `extern "C"` block also works for a small, hand-written subset:

```sc
extern "C" {
    fn puts(s: ptr const c_char) -> c_int;
}
```

Declare only what the test uses. Use the spellings of the C99 table in
`compiler/prelude/c99.craft` for the parameter types.

Two current-compiler wrinkles: a string literal binds to an `extern "C"`
`ptr const c_char` parameter but not to a Craft-defined `fn`'s (`E300`) —
pass `(&arr[0]) as ptr const c_char` from a local `[N]c_char` array
instead. The `cinclude` `stdlib.h` `free` rejects a `ptr void` argument
(it expects `own(T)`, `E300`), and declaring `fn free` in an `extern "C"`
block is a prelude-name collision (`E209`): drop such `free()` calls with
a `c-note:` (`calloc` works fine).

`#define NAME value` → `const NAME: T = value;`. A function-like macro becomes
a plain `fn`. `#if`/`#ifdef` are resolved by hand: keep the branch that the
C99 configuration takes and drop the rest, with a `c-note:`.

## Known gaps (measured 2026-12-14, re-checked at master `94d2610` on
2026-12-16)

Two kinds of gap. In a `check`-mode area only the first is ever marked
(`// xfail:`/`// skip:`); the second decides whether the area may flip to
`run`.

**Translation-level gaps** (the checker rejects these; mark them):

* inline `asm` dominating the test — no C-subset equivalent: `// skip:`
  it, or keep only the non-asm shape with a `c-note:`. Empty `asm("")`
  barriers may simply be dropped with a `c-note:`.
* a `str` value used where `[]u8` is expected — `E300`; index the `str`
  directly instead of taking a slice.

Not gaps (translate around them, with a `c-note:`): a `ptr` parameter is
immutable (`E003`) — declare it `var` or copy it to a local pointer;
forward function prototypes are rejected (`E116`, then `E201` on the
definition) and a forward struct declaration followed by its definition
is `E201` — order definitions first, using globals for mutual recursion;
`pragma(align(N))` applies to type/struct declarations only (`E206` on a
`var` item, `E114` inside a function) — move it to a type alias or drop
it when layout is unobserved; identifiers colliding with prelude names
or reserved words (`test`, `type`, `fn`, `var`, `start`, `in`, `error`,
`eval`, `lane`, `space`, `line`, `token`, `file`, `u8`/`u32`/`i8`/`f16`
as names or aliases) fail `E114`/`E201`/`E209` — rename.

**Emitter gaps** (the checker accepts these, `craft build` fails; in a
`run`-mode area mark them `// xfail: cannot lower yet` and keep the
translation):

* `raw_ptr(arr)` — the emitted C calls an undefined `sc_F7raw_ptr`, so this
  fails at the C compiler rather than with `E600-slice` (re-checked
  2026-12-16). Prefer `(&arr[0]) as ptr T`.
* `goto` inside `unsafe` — checks, but the emitter gives `E600-slice`
  (re-checked 2026-12-16). Rewrite with loops or labeled `break`/`continue`
  where possible, with a `c-note:`.
* file-scope `const` initializers built from chunk multiplication
  mis-evaluate in the emitter (wrong low bytes at run time); a `const`
  `[N]c_char` array whose elements are `'x' as c_char` fails the C compile
  ("initializer element is not constant"); a file-scope pointer-array
  initializer holding `(&arr[0]) as ptr const c_char` does not lower. Use
  `var` globals filled in `main`, or integer codes, instead.
* `s[f()..g()]` — `E600-slice`; bounds must be places or literals
* a `match` arm whose `|` alternatives bind a name — `E600-slice`; spell
  it as a range when the values are contiguous, or repeat the arm

Closed since the 2026-12-14 measurement (do not mark these any more),
re-checked at master `94d2610` on 2026-12-16: `unsafe` blocks (required
for pointer dereference/index/arithmetic/casts, `var` globals, union
reads); `return`/`break` inside `unsafe`; `goto` and labeled
`break`/`continue` **in check mode** (build still `E600`, see above);
`p[i]` on a raw pointer inside `unsafe`; `x as c_char`; `match` with
literal and range arms, and or-patterns whose alternatives bind no names;
a struct value; an **array of structs**, including `[P { .. }, ..]`;
a **`bool` local or parameter** (the emitted C includes `<stdbool.h>`);
`sizeof`/`alignof` of a type and of `typeof(expr)` (check, build and run);
a function-local `const` as an array length; `var` parameters for
stepping or writing through a `ptr` parameter; file-scope aggregate
initializers (subject to the `const` limits in "Declarations").

Anything else the checker rejects is a translation bug: fix the translation.
If you find a new gap, report it in your summary instead of inventing a
directive.

## Running

```
sh ext-tests/c-tests/run.sh            # whole area
sh ext-tests/c-tests/run.sh -v         # with captured output
sh ext-tests/c-tests/run.sh c-tests/ok_00017   # one test
```

It drives the repo's conformance runner (`compiler/tests/run.sh`) with this
directory as the area, so the directives are its usual ones.
