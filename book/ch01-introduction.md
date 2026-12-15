# Chapter 1. A Tutorial Introduction

SafeC looks like C, lowers to C99, and keeps C's mental model of stack frames, flat structs, and explicit memory. Where C leaves behaviour undefined, SafeC either rejects the program at compile time or inserts a deterministic trap.

## 1.1 Getting Started

The first program prints a line and exits with status 0 (`book/examples/ch-01/hello.sc`):

```
use io = include(std/io.sc);

fn main() -> i32 {
    io.println("hello, world");
    return 0;
}
```

Differences from C that appear already in five lines:

- **No preprocessor.** `include` is a compile-time function, not textual `#include`. Binding it with `use io = include(...)` puts the `pub` items of `std/io.sc` under the qualifier `io` and prevents name collisions. Standard-library imports use this bare form with the extension (`include(std/io.sc)`, never a quoted path).
- **`println` is written with the `macro` head, not a C varargs function.** `io.println(a, b, ...)` takes any number of arguments of any type that can be formatted, writes them separated by one space and ends the line; `io.println()` writes just the newline. There is no format string, so there is no `printf` format mismatch. A `macro` is a compile-time function whose call is replaced by its result (Chapter 9).
- **Explicit return type.** Functions start with `fn` and place the return type after `->`. `main` returns `i32` (or `void`, which lowers to `int main(int argc, char **argv)` returning `0`). Command-line arguments take the signature `fn main(argc: i32, argv: slice(_, ptr u8)) -> i32`; the same strings are also available as `os.args()` from `std/os`.
- **String literals are typed borrows.** `"hello, world"` has type `str(static)` — a pointer and a byte length (`usize`), not a NUL-terminated `char *`.

## 1.2 Variables and Arithmetic

A Fahrenheit-to-Celsius loop (`book/examples/ch-01/fahr.sc`):

```
use io = include(std/io.sc);

const LOWER: i32 = 0;
const UPPER: i32 = 300;
const STEP: i32 = 20;

fn main() -> i32 {
    var fahr: i32 = LOWER;
    while fahr <= UPPER {
        const cels = 5 * (fahr - 32) / 9;
        io.println(fahr, cels);
        fahr += STEP;
    }
    return 0;
}
```

- `const` binds an immutable value; `var` binds a mutable one. Top-level `const` initializers are evaluated at compile time and replace `#define` constants.
- Local bindings omit their type when it can be inferred (`const cels = ...` infers `i32`).
- Unlike C, signed integer overflow is **not undefined behaviour**: all integer types wrap modulo 2^N (two's complement). Division by zero traps at run time instead of invoking UB. When wrapping is not what you want, the prelude integer methods say so explicitly: `a.checked_add(b)` returns `Option(i32)` (`None` on overflow), `a.saturating_add(b)` clamps, and `a.wrapping_add(b)` documents the wrap (`spec/lib/num.md`).
- Assignment (`fahr += STEP;`) is a statement, not an expression; `while (c = getchar())` is a syntax error (E107).

## 1.3 Arrays and Slices

Arrays carry their length in their type (`[4]i32`). A slice (`[]i32`, shorthand for `slice(_, i32)`) is a borrowed view carrying a pointer and a `usize` length (`book/examples/ch-01/sum_slice.sc`):

```
fn sum_slice(xs: []i32) -> i32 {
    var acc: i32 = 0;
    for x in xs {
        acc += x;
    }
    return acc;
}

fn main() -> i32 {
    const a: [4]i32 = [10, 20, 30, 40];
    const s = a[1..3];
    return sum_slice(s);
}
```

- `a[1..3]` creates a half-open slice of elements `1` and `2` (`20` and `30`). Both `a[i]` and `a[lo..hi]` are bounds-checked at run time (trapping on out-of-bounds).
- Unlike C, arrays never silently decay to raw pointers. Passing `a` to `sum_slice` requires forming a slice (`a[..]`).
- `for x in xs` copies each element when `T` is `Copy` (`i32` is `Copy`) and binds `ref(_, T)` otherwise.

## 1.4 Pipeline and C99 Output

A SafeC unit is processed in eight fixed steps: read, lex, interleaved parse/expand (evaluating `when` and `comptime fn`), type check and infer, borrow check, unsafe-boundary check, proof/contract check, and C99 emission. By default the emitted C99 carries `#line` directives so standard debuggers (`gdb`, `lldb`) step directly through `.sc` source lines.