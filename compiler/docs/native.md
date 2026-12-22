# Running Craft programs natively

This guide describes the native slice: the part of the toolchain that turns a
Craft program into C, asks the system C compiler to build that C, links the
result against `libcraft.a`, and runs it. It is a working vertical slice, not
the finished compiler. It exists so that real programs exercise the lexer,
parser, resolver, type checker, layout model, name mangling and C ABI while
the later stages (SIR, borrow checking, generics) are still being built.

Everything below is a statement about the current tree. Where a construct is
accepted by the checker but the emitter cannot lower it, the section says so
and gives the message a user actually sees.

## 1. Quick start

From the repository root:

```sh
make -C compiler build
```

`build` is `all` plus `libcraft.a`; `libcraft.a` is what generated programs
link against. The driver finds the runtime and the archive relative to the
`craft` executable, so no environment variable is needed.

Write a program that prints:

```craft
use io = cinclude("stdio.h");

fn main() -> i32 {
    io.printf("hello, world\n");
    return 0;
}
```

Build and run it:

```sh
./compiler/build/craft build hello.craft -o hello
./hello
```

Output:

```
hello, world
```

The repository also carries a larger printf demonstration,
`compiler/examples/printf_demo.craft`:

```sh
./compiler/build/craft build compiler/examples/printf_demo.craft -o pdemo
./pdemo
```

Its real output is:

```
hello, craft!
i32 : 3 + 4 = 7
u8  : 200 + 100 = 44 (wraps at 256)
f64 : 3.50 * 2 = 7.00
char: 'A' = 65
fib : fib(10) = 55
loop: i = 1, total = 1
loop: i = 2, total = 3
loop: i = 3, total = 6
loop: i = 4, total = 10
loop: i = 5, total = 15
```

`-o` without a command also builds: `craft hello.craft -o hello` is the same as
`craft build hello.craft -o hello`. There is no `craft run` subcommand yet; use
`build --run` (§6).

## 2. What works today

A program compiles and runs when it stays inside the following set. The list
is precise about position — a construct listed here is not necessarily
available everywhere its grammar allows it.

### 2.1 Scalars and arithmetic

| Craft | C |
|---|---|
| `i8`, `i16`, `i32`, `i64` | `int8_t` … `int64_t` |
| `u8`, `u16`, `u32`, `u64` | `uint8_t` … `uint64_t` |
| `usize`, `isize` | `size_t`, `ptrdiff_t` |
| `f32`, `f64` | `float`, `double` |
| `bool` | `bool` (requires `cinclude("stdbool.h")`; see §7) |
| `char` | `uint32_t` (a Unicode scalar, not C `char`) |
| `c_char`, `c_schar`, `c_uchar` | `char`, `signed char`, `unsigned char` |
| `c_short`, `c_ushort` | `short`, `unsigned short` |
| `c_int`, `c_uint` | `int`, `unsigned int` |
| `c_long`, `c_ulong` | `long`, `unsigned long` |
| `c_longlong`, `c_ulonglong` | `long long`, `unsigned long long` |
| `c_ssize` | `ssize_t` |

`+`, `-` and `*` wrap. A `u8` value of 200 plus 100 is 44, and an `i32` at
`2147483647` plus one is `-2147483648`; the emitted C performs the operation
in the unsigned type of the same width and casts back.

Operations that can trap are checked, not left to C:

- `/` and `%` trap on a zero divisor and on `MIN / -1` (`MIN % -1`).
- shifts trap when the count is out of range.
- narrowing integer casts and `char` casts trap when the value does not fit.
- `f64`/`f32` to integer conversion traps on NaN or an out-of-range value.

### 2.2 Declarations and control flow

- `const` and `var` locals, with `const` emitted as C `const`.
- Top-level `const` and `var` as C globals with static initialisers.
- `if`/`else` and `while` as **statements**. An `if` used as a value (for
  example `const x = if b { 1 } else { 2 };`) is not lowered (§3).
- `for i in lo..hi` and `for i in lo..=hi`. The bounds may be literals or
  places; a call expression as a bound is not lowered for a slice range
  (§3), though `for i in 0..f()` does build.
- C-style `for (var i: i32 = 0; i < n; i += 1)`. **The step is not emitted**
  (§7); the loop becomes `while (cond)` with the initialiser, so a body that
  does not change the counter loops forever.
- Unlabelled `break` and `continue`.
- `match` as a **statement**, over integers and enums (payloadless and with
  payloads), with `_`/`default`. The arms may bind payload fields. `match` in
  value position (`return match …`, `const x = match …`) is not lowered, and
  a struct pattern is not lowered (§3).
- `return`, blocks and function calls, including recursion
  (`fib(10)` above is recursive).
- `defer` is not lowered (§3).

### 2.3 Aggregates

| Craft | C |
|---|---|
| `[N]T` | `T name[N]` |
| `[]T` | `struct { T *ptr; size_t len; }` typedef, one per element type |
| `(A, B)` | an inline `struct`, or a named `sc_tuple_…` when a name is needed |
| `struct` | a mangled `sc_…` struct; a literal and field read/write work |
| payloadless `enum` | a C `enum` whose members are `<Type>_<Variant>` |
| payload `enum` | `struct { uint8_t tag; union { … } payload; }` |
| `union` | a C `union`; a literal and field read work |
| `str` | `sc_str { const char *ptr; size_t len; }` |
| `ref(T)` / `mut(T)` | `T *` |
| `own(T)` / `gc(T)` | `T *` |
| `ptr T` | `T *` |
| `fn(A) -> R` | `R (*)(A)` |
| `void` | `void` |

Struct literals, field access and field assignment work. Array literals,
array indexing, tuple field access (`.0`, `.1`) and slices built from an
array with `a[lo..hi]` work. Enum construction works and a statement `match`
on an enum dispatches on the tag. Layout is emitted together with assertions
(§6), so a disagreement with the C compiler fails the C compile rather than
silently corrupting data.

Array **assignment** is accepted by the checker but produces invalid C
(`error: invalid initializer`); see §7.

### 2.4 Modules, `use`, and `cinclude`

- `use io = cinclude("stdio.h")` (and the bare `cinclude(stdio.h)` form) is
  supported for the nine headers listed in §5.2. Names from a `cinclude` are
  reachable only through the alias.
- `include("other.craft")` and `use m = include("other.craft")` resolve,
  type-check, and are **linked**: every user unit reachable from the main unit
  is emitted as its own C translation unit under `--build-dir`, compiled, and
  linked with `libcraft.a` (§3). A single shared header carries the type
  definitions, prototypes and `extern` globals, so a `pub fn` defined once is
  defined once in the link. Units are emitted in import order, so a by-value
  cross-unit type resolves.
- `cinclude` of a header outside the nine is rejected with
  `E600-slice: cinclude of '…' is not supported yet`; `craft build` prints the
  generic `E600-slice: cannot lower <file>` and exits 1.

### 2.5 Strings and foreign calls

`str` is the only string type. A string literal becomes an `sc_str`
constant; a literal containing a NUL or a non-printable byte becomes a
file-scope byte array plus an explicit length. Passing a `str` to a foreign
function declared with `ptr const c_char` inserts `sc_cstr(…)` at the call
site, and a foreign function returning `ptr const c_char` used as a `str` is
wrapped in `sc_str_from_c(…)` (§5.3).

### 2.6 Bounds checks

Indexing an array or a slice, and forming a slice range, is checked in the
generated C and in the runtime, not by a C assert. A slice built by a range
keeps its length, so an index at or past that length traps deterministically:

```craft
fn main() -> i32 {
    var a: [3]i32 = [1, 2, 3];
    const s: []i32 = a[0..2];
    return s[3];
}
```

builds, and the program aborts with exit status 134 and

```
craft trap: index 3 out of bounds for length 2 at oob.craft:4:13
```

on stderr. The same program with `s[1]` exits 0.

### 2.7 Standard-library units and target constants

`include(std/<name>.sc)` resolves against the toolchain's `compiler/std`
without any `-I` flag (a relative or `-I` copy still wins).  A std unit with
run-time definitions (`std/error`, `std/encoding`) is emitted as its own C
translation unit and linked like a user unit; `std/meta`, `std/target` and
`std/assert` have no run-time definitions.

`std/target` exposes the build's target configuration as intrinsic
`pub const` items (`ARCH`, `OS`, `ENDIAN`, `PTR_BITS`, `USIZE_BITS`,
`HOSTED`, `DEBUG`, `HAS_GC`, `HAS_THREADS`, `HAS_CLOCK`,
`HAS_LOCK_FREE_ATOMIC64`, `HAS_C_*`, and the OS-binding `HAS_*`
capabilities).  They work in `when`, array lengths, `const` initialisers,
`comptime fn` code and patterns; a use at run time folds to the value, and
no C object is emitted for the module.  `--ptr-bits 32` flips
`PTR_BITS`/`USIZE_BITS`, `--release` makes `DEBUG` false and `--freestanding`
makes `HOSTED` false.  The `--target` preset loader and the `--endian` /
`--usize-bits` / binding options are not wired into the configuration yet
(`compiler/docs/spec-issues.md` SI-044).

`std/assert` provides `assert`, `assert_msg`, `debug_assert` and
`debug_assert_msg` as `comptime fn` macros that expand at the call site to
an `if` plus `trap`; a failing check aborts with exit 134 and reports the
caller's file, line and column.  `debug_*` are guarded by `DEBUG_ASSERTIONS`
(the target `DEBUG` flag): under `--release` the condition is still parsed
and checked but is not evaluated and the program does not trap.  The
equality forms (`assert_eq`/`assert_ne`/`debug_assert_eq`/`debug_assert_ne`)
are not in the unit yet; they need `std/fmt`.

## 3. What does not work yet

The slice is deliberate about failure: a construct it cannot lower must not
silently produce the wrong result. In practice there are three failure
shapes:

1. the typer rejects the program before emission (`E…`);
2. the emitter rejects it, and `craft build` prints
   `craft: error: E600-slice: cannot lower <file>` and exits 1;
3. the emitter accepts it but the generated C is invalid or wrong, and the
   error comes from the C compiler or from the running program.

Most emitter gaps use shape 2 and name only the file, not the construct.
`craft check --dump-craft-c <file>` prints the lowerer's specific message for
`cinclude` problems, but for the other emitter gaps it does not run the body
lowering and prints only the include section.

| Construct | What happens | Message |
|---|---|---|
| generics: a call to a generic function | rejected by the typer | `error: E399: call to generic code is not implemented yet` |
| generics: a generic struct literal | rejected by the typer | `error: E308: struct literal head '?' is not a struct type` |
| closures | emitter gap | `E600-slice: cannot lower <file>` |
| `own`/`gc` allocation: `box`, `box_zeroed`, `free`, `drop`, `unbox` | builtins are not lowered; the call is emitted as a mangled Craft call | C compiler: `implicit declaration of function 'sc_F3box'` (and similar) |
| pointer dereference `*p` (including `*own`, `*gc`) | emitter gap | `E600-slice: cannot lower <file>` |
| borrow expressions `&x`, `^x` | emitter gap | `E600-slice: cannot lower <file>` |
| borrow checking (loans, moves, drops, aliasing) | not enforced at all; the typer accepts programs the full language would reject | none |
| `satisfy` method dispatch (`r.area()`) | emitter gap | `E600-slice: cannot lower <file>` |
| `==` on a struct or other aggregate | rejected by the typer | `error: E505: '==' is not defined for 'P': no satisfaction of PartialEq` |
| `?` on `Option`/`Result` | emitter gap after sugar expansion | `E600-slice: cannot lower <file>` |
| `or` / `or else` | emitter gap after sugar expansion | `E600-slice: cannot lower <file>` |
| `vec(T, N)` and `mask` | `ctype_of` returns NULL | `E600-slice: cannot lower <file>` |
| `defer` | emitter gap | `E600-slice: cannot lower <file>` |
| `match` in value position (`return match`, `const x = match`) | emitter gap | `E600-slice: cannot lower <file>` |
| a struct pattern in `match` | emitter gap | `E600-slice: cannot lower <file>` |
| `if` in value position | emitter gap | `E600-slice: cannot lower <file>` |
| a slice range whose bound is a call: `a[lo()..hi()]` | emitter gap | `E600-slice: cannot lower <file>` |
| labelled `break label` / `continue label` | **accepted, label dropped**; the C compiler warns `label 'l_outer' defined but not used`, and the jump acts on the innermost loop (§7) | warning only |
| C-style `for` with a step | **step omitted**; loop runs as `while (cond)` (§7) | none |
| array assignment `var b: [3]i32 = a;` | invalid C | C compiler: `error: invalid initializer` |
| `bool` without `<<stdbool.h>>` in scope | invalid C | C compiler: `error: unknown type name 'bool'` |
| object-like C macros (`EOF`, `INT_MAX`, `CHAR_BIT`, …) | not imported from the headers | `error: E200: module has no item 'INT_MAX'` |
| an unqualified `cinclude` name (`printf` instead of `io.printf`) | rejected by the resolver | `error: E200: unresolved name 'printf'` |
| `craft run <file>` | the driver treats `run` as an input path | `craft: error: cannot read run` (exit 2) |
| `craft build --f-disable-boundscheck` | accepted, but ignored; checks still run | none |

A `craft build` failure for an emitter gap removes the generated C, so the
comment that names the missing construct is not left behind.

## 4. Interoperability

### 4.1 `cinclude` emits one real `#include`

`cinclude` is split into two halves, and only one of them writes C:

- **To the C compiler**: one real `#include`. The form follows the call:
  `cinclude(stdio.h)` becomes `#include <stdio.h>`, and
  `cinclude("stdio.h")` becomes `#include "stdio.h"`. Includes are deduplicated
  and kept in call order.
- **To the Craft checker**: declarations from `compiler/prelude/c99.craft`, which
  carries one `unsafe fn` (or opaque `type`) per C declaration with a
  `// header:` marker. They exist only so the checker knows the parameter and
  result types; no prototype is emitted for them.

The C compiler therefore sees the real declarations from the real header,
which is why `FILE *`, enum values and the calling convention cannot drift
from what the C library actually provides. Emitting a translated prototype
would instead risk a second, incompatible definition of `struct FILE`.

The cost of this split is visible to the user: the header must be on the C
compiler's include path, and a header outside the translated set cannot be
`cinclude`d. The nine supported headers are those the table names.

### 4.2 The supported headers

| Header | What the table provides |
|---|---|
| `<stdio.h>` | `type FILE`, `printf`, `fprintf`, `sprintf`, `snprintf`, `puts`, `putchar`, `getchar`, `fputs`, `fgetc`, `fopen`, `fclose`, `fflush` |
| `<stdlib.h>` | `malloc`, `calloc`, `realloc`, `free`, `exit`, `abort`, `atoi`, `strtol` |
| `<string.h>` | `memcpy`, `memmove`, `memset`, `strlen`, `strcmp`, `strncmp`, `strcpy` |
| `<math.h>` | `sqrt`, `fabs`, `floor`, `ceil`, `pow`, `fmod` |
| `<stdint.h>` | no functions; the fixed-width types are Craft primitives |
| `<stdbool.h>` | no functions; needed for the C spelling of `bool` |
| `<stddef.h>` | no functions; `usize`/`isize` cover `size_t`/`ptrdiff_t` |
| `<limits.h>` | no functions; its macros are **not** imported |
| `<ctype.h>` | `isalpha`, `isdigit`, `isspace`, `toupper`, `tolower` |

A header's declarations are reachable only through the alias. `printf(…)`
without a `use io = cinclude("stdio.h")` alias is `E200: unresolved name
'printf'`.

### 4.3 The `str` / `c_char` boundary

C has no fat string. Every C function in the table that takes a string spells
it as `ptr const c_char`, so the table cannot declare it as `str`: there is
no single C ABI type for `str`.

The emitter bridges the boundary at the call site:

- a `str` argument to a fixed `ptr (const) c_char` parameter is emitted as
  `sc_cstr(<expr>)`;
- a `str` argument in the variadic tail of a foreign call is also emitted as
  `sc_cstr(<expr>)`;
- a foreign call returning `ptr const c_char` and used as a `str` is wrapped
  in `sc_str_from_c(<call>)` by a checker coercion.

For example, this declaration and use:

```craft
extern "C" { unsafe fn getenv(name: ptr const c_char) -> ptr const c_char; }

fn main() -> i32 {
    const s: str = getenv("PATH");
    return 0;
}
```

emit

```c
const char * getenv(const char *);

int main(void) {
  sc_program_init();
  const sc_str l_s = sc_str_from_c(getenv(sc_cstr(sc_str_from_c("PATH"))));
  return ((int32_t)0);
}
```

A string literal that is all printable ASCII becomes
`sc_str_from_c("…")`; a literal containing a newline or another
non-printable byte becomes a file-scope `static const char[]` and an
`sc_str_lit(bytes, length)` call, so the explicit length survives.

### 4.4 What `printf` lowers to

`printf` is a variadic foreign function. The call is emitted with the format
string converted to `const char *` and every `str` argument converted the
same way. From `compiler/examples/printf_demo.craft`:

```c
printf(sc_cstr(sc_str_lit(sc_slit_2f2b3fd592a990cd, 11)), sc_cstr(l_who));
printf(sc_cstr(sc_str_lit(sc_slit_978b97cd5cff0281, 19)), l_a, l_b,
       ((int32_t)((uint32_t)(l_a) + (uint32_t)(l_b))));
```

Small integer arguments (`u8`, `u16`, `i8`, `i16`, `bool`, `c_char`, …) are
passed to C's default argument promotions; `f32` promotes to `double`. C does
those promotions itself, so the generated call is still correct for `%d`
and `%.2f`.

## 5. Runtime

`libcraft.a` (built from `compiler/runtime/`) is linked into every program.
The generated `main` calls `sc_program_init()` before the Craft body.

### 5.1 Allocation

`sc_alloc(size_t n)` returns a pointer to `n` bytes after a private header;
`sc_free(void *p)` releases it and accepts `NULL`. Each live allocation is in
a singly linked live list. `sc_free` unlinks the block before freeing it, so a
second free of the same block is not in the list and traps:

```
craft trap: free of a pointer that is not live (double free or foreign pointer) at craft_rt.c:0:0
```

The payload is poisoned with `0xDD` before the header is released, so a
use-after-free reads deterministic bytes (`0xDD`) instead of a live value.

These functions exist in the runtime, but a Craft program cannot produce an
`own`/`gc` value through them yet: `box`, `box_zeroed`, `free`, `drop` and
`unbox` are not lowered (§3). A C program that links `libcraft.a` directly
can call them; a generated Craft program cannot.

### 5.2 `sc_str`

```c
typedef struct {
    const char *ptr;
    size_t len;
} sc_str;
```

This matches the layout model's `TY_STR` (`{ pointer, usize }`). `sc_cstr`
returns `ptr` and, when `NDEBUG` is not defined, traps unless
`ptr[len] == '\0'`; `sc_str_from_c` computes the length with `strlen`;
`sc_str_lit` attaches an explicit length to a byte array.

### 5.3 Traps

The trap hooks are declared in `compiler/runtime/craft_trap.h`. The emitted
helpers call `sc_trap`, `sc_trap_op` or `sc_trap_bounds`, which print

```
craft trap: <message> at <file>:<line>:<col>
```

to stderr and call `abort()`, so the process exit status is 134 (SIGABRT).

| Kind | Message |
|---|---|
| `SC_TRAP_DIV_ZERO` | `division by zero` |
| `SC_TRAP_DIV_OVERFLOW` | `division overflow (MIN / -1)` |
| `SC_TRAP_REM_ZERO` | `remainder by zero` |
| `SC_TRAP_REM_OVERFLOW` | `remainder overflow (MIN % -1)` |
| `SC_TRAP_SHIFT` | `shift amount out of range` |
| `SC_TRAP_FLOAT_CONV` | `float to integer conversion out of range or NaN` |
| `SC_TRAP_INT_CONV` | `integer conversion out of range` |
| `SC_TRAP_BOUNDS` | `index <i> out of bounds for length <n>` for an index; `slice step is zero`, `slice range start is after its end`, or a bounds message for a slice |
| `SC_TRAP_UNREACHABLE` | `reached unreachable code` |
| `SC_TRAP_ALLOC` | `allocation failed` |

The enum also declares `SC_TRAP_REQUIRES`, `SC_TRAP_KEY_ABSENT`,
`SC_TRAP_DROP` and `SC_TRAP_OVERFLOW`; they are part of the runtime contract
but not produced by the current emitter.

One current gap: arithmetic helpers pass an empty file name and `0:0`, so a
division or shift trap reports `at :0:0`, while a bounds trap reports the
real `.craft` position.

### 5.4 `--release`

`--release` sets the target model's debug flag, which `std/target` reports as
`DEBUG == false` and `std/assert` uses for `DEBUG_ASSERTIONS`: `debug_assert`
and `debug_assert_msg` expand to a guard on that constant, so the condition is
still parsed and type-checked but is not evaluated and the program does not
trap. It does **not** define `NDEBUG` and does **not** remove any other
check. A bounds violation under `--release` still aborts:

```
craft trap: index 3 out of bounds for length 2 at oob.craft:4:13
```

The only way to disable the `sc_cstr`/`sc_str` debug assertions is to pass
`--cc-flag=-DNDEBUG`; even then the bounds and arithmetic checks remain,
because they are ordinary emitted calls, not C `assert`s.

## 6. Debugging

| Flag | Effect |
|---|---|
| `--build-dir DIR` | where the generated C is written; default `build` |
| `--out-dir DIR` | the directory the generated C is written to; for `build` this is the same directory control as `--build-dir` |
| `--emit-c` | write the C, print its path, stop before invoking the C compiler (no binary) |
| `--emit-only` | same behaviour as `--emit-c` |
| `--keep-c` | accepted; the generated C is kept in the build directory anyway, so this adds nothing today |
| `--cc CC` | the C compiler to run; default `cc` |
| `--cc-flag FLAG` | append one C compiler option; repeatable |
| `--release` | target `DEBUG` false: `debug_assert*` compiled out, other checks stay on (§5.4) |
| `--freestanding` | target `HOSTED` false (the OS-binding capabilities follow it) |
| `--std-dir DIR` | the toolchain std directory (default: the `std` beside the `craft` binary) |
| `--run` | build, then run the binary, passing any further file arguments to it; the program's exit status is returned |
| `-v` | print the generated C path |
| `--f-disable-boundscheck` | accepted but currently ignored; checks still run |

The generated C is written to `--build-dir` as `<unit>.c` and left there after
a successful build. `--emit-c` and `--emit-only` print the path and exit 0
without linking; they are the way to read the C without producing a binary.

`--out-dir` is the spelling the specification lists for "where outputs go"
(`spec/modules-and-tooling.md` §5, Q194) and `--build-dir` is the one this
driver grew for the same directory, so for `build` they name one thing: the
directory that holds `<unit>.c` and, in a multi-unit build, the per-unit
objects and the shared header.  Give either one; giving both with different values is a usage
error (exit 2) rather than a silent choice between them, because before that
`--out-dir` was parsed and then read by no command at all, so
`build --emit-only --emit-c --out-dir DIR FILE.craft` wrote `./build/FILE.c` and
never created `DIR`.

### 6.1 `#line` and diagnostics

Every emitted statement carries `#line <n> "<source>"`, so C compiler
diagnostics and a debugger point at the `.craft` file, not at the generated C.
For example, an array assignment accepted by the checker fails in the C
compiler as

```
main.craft:4:20: error: invalid initializer
```

with `main.craft` being the Craft source.

### 6.2 Layout assertions

For each aggregate the emitter writes assertions against the layout model:

```c
typedef char sc_layout_chk_0[(sizeof(sc_T5Point) == 8) ? 1 : -1];
typedef char sc_layout_chk_1[(_Alignof(sc_T5Point) == 4) ? 1 : -1];
typedef char sc_layout_chk_2[(offsetof(sc_T5Point, x) == 0) ? 1 : -1];
typedef char sc_layout_chk_3[(offsetof(sc_T5Point, y) == 4) ? 1 : -1];
```

`LC_SIZE` and `LC_ALIGN` are emitted for every aggregate, and `LC_OFFSET` for
each struct, union or tuple field. A disagreement between the compiler's
layout model and the C compiler therefore fails the C compile, rather than
producing a program that reads the wrong bytes.

## 7. Known sharp edges

These are places where the slice compiles or runs but does not mean what the
full language means. They are the main reason the slice is a testing vehicle,
not a supported configuration.

- **Borrow checking is absent.** No loan, move, drop or alias diagnosis is
  performed. A program that the M5 borrow checker would reject can compile
  here and then misbehave. The typer accepts two exclusive borrows of the same
  place; the emitter may then reject the borrow expression with `E600-slice`,
  but it never reports the aliasing itself. `unsafe` is not a gate on
  anything the slice lowers.
- **Double-free detection is live-list based.** `sc_free` traps when the
  header is not in the live list. If the freed address has been reused for a
  new allocation, a stale pointer to that address is in the list again and
  will free the new block instead of trapping. Treat the check as a
  best-effort detector, not a proof of correct ownership.
- **Use-after-free is poison, not a trap.** Freed payload bytes become
  `0xDD`; reading them is not diagnosed. A program can compute with poison
  and only fail later, or not at all.
- **Labelled `break`/`continue` are silently unlabelled.** `break outer`
  and `continue outer` parse and type-check, but the HIR handed to the
  emitter carries no label. The emitted jump is a plain `break`/`continue`
  of the innermost loop, and the C compiler warns that `l_outer` is unused.
  This is a miscompile, not a rejection.
- **C-style `for` drops the step.** `for (var i: i32 = 0; i < n; i += 1)`
  becomes `while (i < n)` with no `i += 1`, so a loop whose body does not
  advance `i` runs forever. Use `for i in 0..n` or move the update into the
  body.
- **Array assignment is invalid C.** `var b: [3]i32 = a;` type-checks, but C
  has no array assignment and the generated initialiser is rejected.
- **`bool` needs `<stdbool.h>`.** The type maps to C `bool`, and the emitter
  does not add the include. Add `use sb = cinclude("stdbool.h");` (or any
  other way of including the header) or the generated C fails with
  `unknown type name 'bool'`.
- **`own`/`gc` cannot be allocated from Craft.** They spell as `T *`, but
  `box`/`free`/`drop` produce calls to undefined `sc_F…` symbols, and `*p`
  is not lowered. The runtime's `sc_alloc`/`sc_free` are reachable only from
  C today.
- **`match` is a statement.** Value-position `match` and struct patterns are
  rejected; use a statement match that assigns or returns from each arm.
- **Multi-unit emission links user units only.** A unit outside the main
  unit's import graph, or one reached only through a computed path, is not
  emitted.
- **Arithmetic traps lack a source position.** Bounds traps name the `.craft`
  file, line and column; division, remainder, shift, cast and float-conversion
  traps currently report `at :0:0`.
