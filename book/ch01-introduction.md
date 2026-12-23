# Chapter 1. A Tutorial Introduction

Craft looks like C, lowers to portable C99, and keeps C's mental model of stack frames, flat structs, value semantics, and explicit memory. Where C leaves behaviour undefined — signed overflow, dangling pointers, uninitialized reads, `printf` format mismatches, data races — Craft either rejects the program at compile time or inserts a deterministic trap.

This chapter introduces the core pieces of Craft through short, complete programs. Each concept is revisited in detail in later chapters.

## 1.1 Getting Started

The first program prints a line and exits with status 0 (`book/examples/ch-01/hello.craft`):

```craft
use io = include(std/io.craft);

fn main() -> i32 {
    io.println("hello, world");
    return 0;
}
```

Compile and run it with the driver:

```sh
craft build book/examples/ch-01/hello.craft
./hello
```

To type-check and borrow-check without producing a binary, run `craft check book/examples/ch-01/hello.craft`. To inspect the generated C99, run `craft compile --emit-c book/examples/ch-01/hello.craft` (Appendix A covers the full CLI).

Five differences from C appear already in these six lines:

- **No preprocessor.** `include` is a compile-time import, not textual `#include`. Binding it with `use io = include(std/io.craft);` compiles `std/io.craft` once as its own unit and exposes its `pub` items under the qualifier `io`. Standard-library imports always use this bare form with the `.craft` extension and no quotes; project files use the quoteless relative form, `use util = include(./util.craft);`, which searches the current file's directory first. Writing `#include` or `#define` is syntax error **E110**.
- **Type-safe `println`.** `io.println(a, b, ...)` is a `macro` (a compile-time function whose call is replaced by its expansion; Chapter 9), not a C varargs function. It accepts any number of arguments whose types implement `fmt.Format`, writes them separated by one space, and ends with a newline; `io.println()` writes just the newline. There is no format string, so `printf` format-string UB cannot occur.
- **Explicit function heads and return types.** Functions begin with `fn` and place the return type after `->`. `main` returns `i32` (or `void`, which lowers to `int main(int argc, char **argv)` returning `0`). Command-line arguments may be taken either via `fn main(argc: i32, argv: slice(_, ptr u8)) -> i32` or through `os.args()` from `std/os`.
- **String literals are typed borrows.** `"hello, world"` has type `str(static)` — a `{ const uint8_t *ptr; size_t len; }` fat pointer, not a NUL-terminated `char *`. Computing `s.len` is O(1) and cannot walk past a missing NUL byte.
- **Semicolons and braces.** Statements end with `;`, and blocks always require `{ ... }` (even for a single-statement `if` or `while`).

## 1.2 Variables, Constants, and Arithmetic

The classic Fahrenheit-to-Celsius table introduces bindings, compile-time constants, and wrapping arithmetic (`book/examples/ch-01/fahr.craft`):

```craft
use io = include(std/io.craft);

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

Key rules illustrated here:

- **`const` vs `var`.** `const` declares an immutable binding; `var` declares a mutable one. Top-level `const` initializers are evaluated at compile time and replace C's `#define` constants with proper types and scope. Top-level `var` globals exist, but reading or writing them requires `unsafe` because mutable globals can race across threads (Chapter 12).
- **Local type inference.** Inside a function body, a binding may omit its type whenever it can be inferred from the initializer or subsequent uses (`const cels = ...` infers `i32`). Top-level `const` bindings and `pub` function signatures always write explicit types.
- **No signed-overflow UB.** In C, signed integer overflow is undefined behaviour that optimizers silently exploit. In Craft, **all** integer types wrap modulo 2^N in two's complement. Division or remainder by zero (and `INT_MIN / -1`) traps deterministically at run time. When you want checked or saturating arithmetic instead of wrapping, use the prelude integer methods (`spec/lib/num.md`):
  - `a.checked_add(b)` returns `Option(i32)` (`None` on overflow);
  - `a.saturating_add(b)` clamps at `i32.min_value()` / `i32.max_value()`;
  - `a.wrapping_add(b)` documents intentional wrap-around.
- **No assignment expressions.** `fahr += STEP;` is a statement, not an expression. Idioms like `if (x = f())` or `while (c = getchar())` are rejected at parse time (**E107**), eliminating accidental `=` for `==`.
- **No shadowing.** Re-declaring a name already in scope in the same or an enclosing block is error **E201**. Pick distinct names (`fahr`, `cels`) rather than rebinding an outer variable.

## 1.3 Arrays and Slices

Fixed-size arrays carry their length in their type: `[4]i32` is four contiguous `i32` values on the stack. A **slice** (`[]i32`, shorthand for `slice(_, i32)`) is a borrowed view pairing a pointer with a `usize` length (`book/examples/ch-01/sum_slice.craft`):

```craft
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

Compare this with C's `int sum(const int *xs, size_t n)`:

- **No silent pointer decay.** Arrays never decay to raw pointers. Passing `a` to `sum_slice` requires forming a slice explicitly: `a[..]` for the whole array, or `a[1..3]` for the half-open sub-range of indices `1` and `2` (`20` and `30`).
- **Bounds checking.** Both element indexing `a[i]` and range slicing `a[lo..hi]` check bounds at run time and trap on out-of-bounds access or `lo > hi`. Slices must be taken from a **place** (a variable, field, or existing slice), not a temporary rvalue (**E306**).
- **`for` iteration.** `for x in xs` iterates over every element of `xs`. When the element type is `Copy` (such as `i32`), `x` receives a copy of each element; for non-`Copy` types, `x` borrows each element as `ref(_, T)`. To mutate elements in place, write `for x in ^xs` (giving `x: mut(_, T)`). The binder may also destructure with an irrefutable pattern, such as `for (k, v) in &map` or `for Point { x, y } in points`.
- **Zero-cost length.** `xs.len` is a `usize` field carried inside the slice value itself, so a function accepting `[]i32` works on arrays of any length and sub-slices of any buffer without a separate `n` parameter.

## 1.4 Bytes, Strings, and Simple Functions

Because `str` is a borrowed view of bytes (`[]u8` semantically, with its own type so text and raw byte buffers do not mix silently), iterating over a `str` yields `u8` bytes. Here is a K&R-style word counter (`book/examples/ch-01/word_count.craft`):

```craft
use io = include(std/io.craft);

fn count_words(text: str) -> usize {
    var words: usize = 0;
    var in_word: bool = false;
    for b in text {
        const is_space = (b == ' ') || (b == '\n') || (b == '\t');
        if is_space {
            in_word = false;
        } else {
            if !in_word {
                words += 1;
                in_word = true;
            }
        }
    }
    return words;
}

fn main() -> i32 {
    const sample = "safe systems programming\twithout UB\n";
    const n = count_words(sample);
    io.println("words:", n);
    return 0;
}
```

Notice two details:

- **Byte vs Unicode scalar.** `str` does not enforce UTF-8 at the type level (Chapter 6 covers `std/utf8` for validated UTF-8 and `char` iteration). ASCII character literals like `' '` adapt cleanly when compared against `u8` bytes.
- **Explicit booleans.** Conditions in `if` and `while` must have type `bool` — writing `if !n` on an integer is a type error (**E300**). Logical operators `&&`, `||`, and `!` operate on `bool` only.

## 1.5 Compilation Pipeline and C99 Lowering

Every `.craft` file is a separate compilation unit processed in eight fixed steps:

1. **Read** the source file (UTF-8).
2. **Lex** into tokens (rejecting C preprocessor directives and invalid escapes).
3. **Interleaved parse and expand:** parse items while evaluating `when` branches and expanding `comptime fn` / `macro` calls under a deterministic fuel budget.
4. **Type check and infer:** resolve names, run Hindley-Milner type inference for locals and private functions, and check `where` bounds.
5. **Borrow check:** track ownership states (`Owned`, `Moved`, `Freed`), non-lexical borrow lifetimes, and static edge-inserted drops (zero drop flags).
6. **Unsafe-boundary check:** verify that raw pointer dereferences, foreign C calls, untagged union reads, `var` globals, and `goto` appear only inside `unsafe`.
7. **Proof and contract check:** discharge `requires`/`ensures` and `theorem` obligations (`by proof`, `by test`, `by assume`), and enforce the `--require` gate.
8. **C99 emission:** lower the unit to portable C99 (`FILE.c`) and write its interface (`FILE.crafti`).

By default, emitted C99 contains `#line N "file.craft"` directives so `gdb`, `lldb`, and C compiler diagnostics point directly at `.craft` lines. Pass `--no-line-directives` to omit them, and pipe stack traces through `craft --demangle` to turn mangled C names back into Craft paths.

## 1.6 Exercises

1. Modify `fahr.craft` to print the table in reverse order (from `300` down to `0`) and to use `f64` arithmetic so fractional Celsius temperatures are preserved.
2. In `sum_slice.craft`, change `sum_slice` to return `Option(i32)` using `acc.checked_add(x)` so overflow returns `None` instead of wrapping.
3. Extend `word_count.craft` to return a tuple `(usize, usize, usize)` containing `(lines, words, bytes)` — like Unix `wc`.
4. Compile `hello.craft` with `craft compile --emit-c` and inspect the generated `.c` file to see how `str`, `main`, and `#line` directives lower to C99.

---
[Index](index.md) | [Next: Chapter 2. Types, Operators, and Expressions →](ch02-types-and-expressions.md)
