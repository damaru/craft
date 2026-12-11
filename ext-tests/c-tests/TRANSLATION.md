# Translating `refs/c-testsuite` C programs to SafeC

Every `ok_NNNNN.sc` in this directory is the SafeC translation of
`refs/c-testsuite/tests/single-exec/NNNNN.c`, keeping the original number.
The translation must stay inside the C-equivalent subset of SafeC: no borrow
checker, no generics/templates, no requirements or proofs, no `own`/`gc`, no
`Option`/`Result`, no `defer`, no `when`/`quote`, no methods, no slices or
ranges as values. `match` replaces C `switch` (it is the same construct with
no fall-through), `str`/arrays replace C character arrays, and `unsafe` +
`ptr` replace C raw pointers.

The program keeps the C program's behaviour: exit status 0 means the C test
passed, and the `// run:` lines record the C test's `.expected` stdout.

## File layout

A test is one file, `ok_NNNNN.sc`, whose first lines are `//` directive lines:

```
// source: refs/c-testsuite/tests/single-exec/00001.c
// tags: portable c89
// exit: 3
// run: hello
// xfail: foreign calls are not type-checked yet (E399)
// skip: no SafeC equivalent for <reason>
// c-note: rewrite: duff's device switch+do-while written as a loop
```

* `source:` — the C file this came from (required, first directive).
* `tags:` — the `.c.tags` of the C file, space separated (required).
* `exit:` — the program's exit status, only when it is not 0.
* `run:` — one expected stdout line, repeatable; write them only when the C
  file has a non-empty `.c.expected`. The runner ignores `exit:`/`run:` in
  `check` mode and honours them when the area's mode becomes `run`.
* `xfail:` — the file is translated but the compiler cannot check it yet; the
  reason names the gap (see "Known gaps"). Drop the directive once the gap
  closes and the test passes.
* `skip:` — no translation is possible; the reason says why. Prefer
  translating with `unsafe`/`ptr` over skipping.
* `c-note:` — free text recording any place where the SafeC code had to be
  restructured instead of translated form-for-form.

Nothing may precede the directive block, and the block ends at the first line
that does not start with `//`.

## Types

| C | SafeC |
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
| `_Bool`, and `int` used as a predicate | `bool` |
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

## Declarations and statements

* `int x;` → `var x: i32 = 0;` (SafeC needs a value; C locals are
  uninitialised, so zero is a deliberate choice — say so in a `c-note:` only
  when the test relies on the value being set later).
* `int x = 1;` → `var x: i32 = 1;`; a value never re-assigned → `const`.
* File-scope definitions (`int x = 0;`, `struct S s = {...};`) become item
  level `var` / `const` / `struct` / `enum` items.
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
* `e ? x : y` → `if (e) { x } else { y }` (an expression in SafeC).
* `for (;;)` → `while (true)`. `for (i = 0; i < n; i++)` →
  `for (var i: i32 = 0; i < n; i += 1)`. `for (i in 0..n)` is also fine when the
  loop counter only counts.
* `do { B } while (c);` → `while (true) { B; if (!c) { break; } }`, with a
  `c-note:`.
* `switch` → `match (v) { 1 => { ... } 2 | 3 => { ... } default => { ... } }`.
  Patterns may be literals, `|` lists and ranges (`'a' ..= 'z'`, `0 ..= 2`).
  Fall-through does not exist: repeat the shared tail in each arm and record it
  in a `c-note:`. `break` inside a C `switch` becomes the end of the arm.
  `true`/`false` are not usable as match patterns — use `if`/`else` on `bool`.
* Labeled `break`/`continue` (`outer: while ... { break outer; }`) replace C
  gotos that leave a loop; record the rewrite in a `c-note:`.
* `sizeof(T)` / `alignof(T)` take a **type**: C `sizeof(a)` on an array `a`
  becomes `sizeof([16]i8)`, and the result is `usize`.
* `!`, `-`, `~`, `&`, `|`, `^`, `<<`, `>>` keep their C spellings. Mixed
  bitwise operators at one level need parentheses (`a & b == c` in C is
  `(a & b) == c`, written `((a & b)) == c` is not enough — SafeC parses `&`
  tighter than `==`, so `x & y == 0` already means `(x & y) == 0`; writing
  `x & (y == 0)` would be the C meaning). Never chain two different bitwise
  operators without parentheses: it is error E108.
* Integer conversions are never implicit: every C conversion needs `as`.
  `x = x + 1` on a `c_short` is `x = (x + 1) as c_short;`, mixing `usize` and
  an `i32` needs `as usize`, comparing a `c_char` with a character literal
  needs `'h' as c_char`. SafeC integer arithmetic wraps modulo 2^n for every
  integer type, which is C's unsigned behaviour and differs from C's signed
  overflow UB; that difference never changes the result of these tests.
* Traps: SafeC bounds-checks every index, traps on `/ 0`, `% 0`, a bad shift
  count and a trapping `as`. A C test that relies on such UB cannot be given a
  passing `ok_` translation: use `// skip:` naming the UB.

## Pointers

C raw pointers become `ptr T`, and every dereference, assignment through,
pointer arithmetic and address-of-to-pointer cast lives inside an `unsafe`
block, because SafeC checks those only in `unsafe`:

```c
int x = 5, *p = &x; (*p)++; return x;
```

```sc
fn main() -> i32 {
    var x: i32 = 5;
    var p: ptr i32 = null;
    unsafe {
        p = &x as ptr i32;
        *p = *p + 1;
    }
    return x;
}
```

`p[i]` → `unsafe { p[i] }`. `p++` → `p = p + 1`. `**pp` → two nested `unsafe`
reads. `T *p = arr;` → `var p: ptr T = raw_ptr(arr);` (safe: `raw_ptr` takes
the address of an array's first element). A pointer compared to `0`/`NULL`
compares to `null`. Keep the `unsafe` blocks — do not swap in borrows
(`&x`, `mut(x)`, `ref`) or `own`, that is the C-level translation.

## Foreign code and the preprocessor

`#include <stdio.h>` + `printf` become a hand-written foreign block:

```sc
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
...
    unsafe { printf("%d\n", v); }
```

Declare only what the test uses (`puts`, `putchar`, `fputs`, `malloc`, `free`,
`strlen`, `strcmp`, `memcpy`, `memset`, `exit`, `abort`, `sqrt`, ...). Use the
spellings of the C99 table in `compiler/prelude/c99.sc` for the parameter
types.

`#define NAME value` → `const NAME: T = value;`. A function-like macro becomes
a plain `fn`. `#if`/`#ifdef` are resolved by hand: keep the branch that the
C99 configuration takes and drop the rest, with a `c-note:`.

## Known gaps (as of the current compiler)

The area mode is `check`, so a test passes when `safec check` reports no
errors. These forms are not implemented yet and each needs `// xfail:` naming
the gap:

* `unsafe` blocks — `E399 AST form 0 is not registered for HX_OTHER`. This
  covers every pointer dereference, address-of cast and foreign call.
* foreign (`extern "C"`) calls — same E399.
* `goto` and labels — same E399.

Mark `// xfail:` only for a gap in this list. Anything else the checker
rejects is a translation bug: fix the translation. If you find a new gap,
report it in your summary instead of inventing a directive.

## Running

```
sh ext-tests/c-tests/run.sh            # whole area
sh ext-tests/c-tests/run.sh -v         # with captured output
sh ext-tests/c-tests/run.sh c-tests/ok_00017   # one test
```

It drives the repo's conformance runner (`compiler/tests/run.sh`) with this
directory as the area, so the directives are its usual ones.
