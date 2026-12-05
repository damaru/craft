# Chapter 3. Control Flow and Pattern Matching

SafeC keeps C's `if`, `while`, `for`, `break`, `continue`, and `return`, drops `switch` in favour of exhaustive `match`, adds labelled loop control, and provides block-scoped `defer`.

## 3.1 `if` Statements and Expressions

The condition of `if` must have type `bool` (integers do not convert to `bool`), and braces are mandatory.

- In **statement position**, `else` is optional: `if n == 0 { return 0; }`.
- In **expression position**, `else` is required and both branches must produce the same type: `const m = if a > b { a } else { b };`.

At the top level of an `if`, `while`, or `match` condition, struct literals (`Point { ... }`) are disallowed without parentheses so `{` always unambiguously opens the body block.

## 3.2 `match`

`match` replaces C's `switch`. There is no fall-through, arms always use blocks, and `match` may be used as a statement or an expression (`book/examples/ch-03/match_patterns.sc`):

```
struct Point {
    x: i32,
    y: i32,
}

fn classify(p: Point) -> str {
    return match p {
        Point { x: 0, y: 0 } => { "origin" }
        Point { x, y } if x == y => { "diagonal" }
        Point { x: -10..=10, y: -10..=10 } => { "near" }
        default => { "far" }
    };
}

fn main() -> i32 {
    const label = classify(Point { x: 3, y: 3 });
    if label.len > 0 { return 0; }
    return 1;
}
```

- **Patterns:** integer/byte/char literals (including negatives), inclusive ranges (`lo..=hi`), `bool`, wildcard `_`, OR-patterns (`'a'..='z' | 'A'..='Z'`), enum and tagged-union variants, struct and tuple destructuring, and `if` guards.
- **Exhaustiveness:** `default` (or top-level `_`) is required on non-exhaustive matches (integers, structs, guarded matches) and **omitted** on exhaustive `enum` or `bool` matches (a redundant `default` warns). Guarded arms do not count toward exhaustiveness.
- When all arms are integer literals plus `default`, `match` lowers to a C99 `switch`.

## 3.3 Loops and Labels

SafeC provides four loop forms:
- `while cond { ... }`
- `for i in lo..hi { ... }` (half-open; `lo..=hi` for inclusive)
- `for x in xs { ... }` and `for x in ^xs { ... }` (borrows elements as `mut(_, T)`)
- `for (var i: usize = 0; i < n; i += 1) { ... }` (C-style)

Any `while` or C-`for` may carry `decreases(e)` to prove termination (Chapter 10). Loops may be labelled to exit or continue outer loops without `goto` (`book/examples/ch-03/labelled_loop.sc`):

```
fn find_zero(grid: [3][3]i32) -> (usize, usize) {
    var row: usize = 0;
    var col: usize = 0;
    outer: for r in 0..3 {
        for c in 0..3 {
            if grid[r][c] == 0 {
                row = r;
                col = c;
                break outer;
            }
        }
    }
    return (row, col);
}

fn main() -> i32 {
    const g: [3][3]i32 = [3][3]i32{
        [3]i32{1, 2, 3},
        [3]i32{4, 0, 6},
        [3]i32{7, 8, 9},
    };
    const (r, c) = find_zero(g);
    return (r + c) as i32;
}
```

`goto` is restricted to `unsafe` blocks and may never jump into the scope of an owned variable.

## 3.4 Block-Scoped `defer`

`defer { ... }` schedules cleanup when its **enclosing lexical block** exits — whether by fall-through, `break`, `continue`, `return`, or `?` (`book/examples/ch-03/defer_loop.sc`):

```
use io = include("std/io.sc");

fn process_lines(n: usize) -> i32 {
    for i in 0..n {
        defer { io.println_i64(i as i64); }
        if i == 2 {
            break;
        }
    }
    return 0;
}

fn main() -> i32 {
    return process_lines(5);
}
```

Unlike Go's function-scoped `defer`, putting `defer` inside a loop runs it at the end of **each iteration** (including the iteration that executes `break`), interleaved in strict LIFO order with `own(T)` and `Drop` destructors. Non-local jumps (`return`, `break`, `continue`, `?`) are forbidden inside a `defer` body. The error-only form `defer (e) { ... }` is covered in Chapter 7.