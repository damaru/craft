# Chapter 3. Control Flow and Pattern Matching

Craft keeps C's `if`, `while`, `for`, `break`, `continue`, and `return`, replaces C's `switch` with exhaustive `match` (`switch` is not a Craft keyword or statement), adds labelled loop control so `goto` is rarely needed, and provides block-scoped `defer` for deterministic cleanup.

## 3.1 `if` Statements and Expressions

The condition of `if` must have type `bool` (integers never convert implicitly to `bool`), and braces are always mandatory — eliminating the dangling-`else` bug by construction.

- **Statement position:** `else` is optional:

```craft
if n == 0 {
    return 0;
} else if n < 0 {
    return -1;
} else {
    return 1;
}
```

- **Expression position:** `else` is required, and every branch must evaluate to the same type (the last expression in each block, without a trailing semicolon, is its value):

```craft
const m = if a > b { a } else { b };
```

### Struct Literals in Conditions

At the top level of an `if`, `while`, or `match` condition, a struct literal (`Point { x: 0, y: 0 }`) is rejected without parentheses (**E105**) so `{` always unambiguously opens the body block:

```craft
if p == (Point { x: 0, y: 0 }) {
    return 0;
}
```

## 3.2 Pattern Matching with `match`

`match` replaces C's `switch`. There is no implicit fall-through, every arm body is a `{ ... }` block, and `match` works in both statement and expression positions (`book/examples/ch-03/match_patterns.craft`):

```craft
struct Point {
    x: i32,
    y: i32,
}

fn classify(p: Point) -> str {
    return match p {
        Point { x: 0, y: 0 } => { "origin" }
        Point { x, y } if x == y => { "diagonal" }
        Point { x: -10..=10, y: -10..=10 } => { "near" }
        _ => { "far" }
    };
}

fn main() -> i32 {
    const label = classify(Point { x: 3, y: 3 });
    if label.len > 0 { return 0; }
    return 1;
}
```

### Pattern Forms

| Pattern | Example | Matches |
|---|---|---|
| Literal | `0`, `-1`, `'a'`, `true` | Exact integer, byte, char, or bool value |
| Inclusive range | `'a'..='z'`, `-10..=10` | Values `lo <= v && v <= hi` |
| OR-pattern | `'a'..='z' \| 'A'..='Z'` | Any alternative (all alternatives must bind the same names and types) |
| Wildcard / catch-all | `_` | Any value without binding |
| Binding | `x` | Binds the matched value (or borrow when matching `&v`/`^v`) |
| Struct / tuple | `Point { x: 0, y }`, `(a, _)` | Destructures fields or tuple elements |
| Enum / tagged union | `Option.Some(v)`, `Token.Eof` | Matches variant and binds payload (Chapter 6) |
| Guard | `Point { x, y } if x == y` | Matches pattern only when `bool` guard evaluates to `true` |

### Exhaustiveness and Non-Exhaustive Enums

- **Exhaustiveness is enforced at compile time (E302):** every possible value of the scrutinee must be covered. For open domains (integers, structs, slices) or matches that rely on `if` guards (guarded arms do not count toward exhaustiveness), a top-level `_` arm is required.
- **No redundant `_` (E303):** on an exhaustive `bool` or `enum` match where every variant is already listed, writing `_` triggers a warning (**E303**), so adding a new enum variant later surfaces every `match` that needs updating.
- **Library evolution (`pragma(non_exhaustive)`):** an `enum` marked `pragma(non_exhaustive)` requires a `_` arm in `match` expressions outside its declaring unit (**E322**), allowing libraries to add variants without breaking callers.
- **C99 lowering:** when all arms of a `match` are integer literals plus `_`, Craft lowers it directly to a C99 `switch` statement.

## 3.3 Loops, Ranges, and Labels

Craft provides four loop forms:

1. **Condition loop:** `while cond { ... }`
2. **Range loop:** `for i in lo..hi { ... }` (half-open: `lo` through `hi - 1`) and `for i in lo..=hi { ... }` (inclusive: `lo` through `hi`)
3. **Collection loop:** `for x in xs { ... }` (copies `Copy` elements or borrows `ref(_, T)`) and `for x in ^xs { ... }` (borrows each element as `mut(_, T)` for in-place mutation). The loop binder is the same irrefutable pattern accepted by `const`/`var`: tuple, struct, and wildcard patterns work, for example `for (k, v) in &scores { ... }`, `for Point { x, y } in points { ... }`, and `for _ in 0..n { ... }`.

Any `while` loop may attach a `decreases(e)` clause to prove loop termination to the proof checker (Chapter 10).

### Iterators and Combinators

Any type implementing `Iterator(I, T)`, or `IntoIter(C, I)` where `I` implements `Iterator(I, T)`, can drive a `for` loop. Core containers and readers — `Vec`, slices, `str`/`String`, `HashMap`/`Set`, `BufReader.lines`, and `fs.ReadDir` — provide iterator support. The `std/iter` module adds lazy adapters and eager consumers over any iterator:

```craft
use vec = include(std/vec.craft);
use iter = include(std/iter.craft);

fn twice(x: &i32) -> i32 { return *x * 2; }
fn add(acc: i32, x: i32) -> i32 { return acc + x; }

fn sum_doubled(v: &vec.Vec(i32)) -> i32 {
    return iter.fold(iter.map(v.iter(), twice), 0, add);
}
```

Adapters are `enumerate`, `map`, `filter`, `filter_map`, `take`, `skip`, `chain`, and `zip`; consumers are `count`, `fold`, `any`, `all`, `find`, and `collect_vec`. Because adapters are themselves iterators, they compose and can also appear directly in `for` loops.

### Labelled `break` and `continue`

Instead of reaching for `goto` to exit nested loops, attach a label (`outer:`) to any loop and target it with `break outer;` or `continue outer;` (`book/examples/ch-03/labelled_loop.craft`):

```craft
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
    const g: [3][3]i32 = [
        [1, 2, 3],
        [4, 0, 6],
        [7, 8, 9],
    ];
    const (r, c) = find_zero(g);
    return (r + c) as i32;
}
```

### `goto` and `diverges`

- **`goto` is `unsafe`-only (E403):** C-style `goto` is permitted only inside `unsafe` blocks, and even there it may never jump into the scope of an owned variable or `defer`, nor jump backward over an owner declaration or `defer`.
- **Diverging functions:** a function that never returns (such as an infinite event loop or an abort wrapper) may be annotated `diverges`; if any path can reach the end of its body or execute `return`, the compiler reports **E019**. Unreachable statements or match arms after `return`/`break`/`continue`/diverging calls trigger the `unreachable_code` lint (default `warn`).

## 3.4 Block-Scoped `defer`

`defer { ... }` schedules cleanup to execute whenever its **enclosing lexical block** exits — whether by normal fall-through, `break`, `continue`, `return`, or `?` (`book/examples/ch-03/defer_loop.craft`):

```craft
use io = include(std/io.craft);

fn process_lines(n: usize) -> i32 {
    for i in 0..n {
        defer { io.println(i); }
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

This program prints `0`, `1`, `2` — and stops. Notice the difference from Go:

- **Block-scoped, not function-scoped:** placing `defer` inside a loop runs it at the end of **each iteration**, including the iteration that executes `break`. Resources acquired per iteration do not pile up until the function returns.
- **Strict LIFO order:** multiple `defer` statements and local `own(T)` / `Drop` destructors in the same block execute in exact reverse order of declaration.
- **Borrow checking:** a `defer` body is borrow-checked as if it runs at every exit point of its enclosing block.
- **No non-local exits:** `return`, `break`, `continue`, and `?` are forbidden inside a `defer` body.
- **Error-only cleanup:** `defer (e) { ... }` runs only when the block exits via an `Err` return or `?` (Chapter 7).

## 3.5 Exercises

1. Write a function `is_ascii_ident_start(b: u8) -> bool` using a single `match` with an OR-pattern covering `'a'..='z'`, `'A'..='Z'`, and `'_'`.
2. In `labelled_loop.craft`, change `find_zero` to return `Option((usize, usize))` so a grid with no zero returns `None` instead of `(0, 0)`.
3. Trace what order the following prints and verify your answer: a block with `defer { io.println("first"); }`, an inner `{ defer { io.println("inner"); } }`, and `defer { io.println("second"); }`.
4. Why does Craft require `_` on `match p` in `classify(p: Point)` even if you add a guarded arm `Point { x, y } if x != y => ...`?

---
[← Chapter 2. Types, Operators, and Expressions](ch02-types-and-expressions.md) | [Index](index.md) | [Next: Chapter 4. Functions, Methods, and Modules →](ch04-functions-and-modules.md)
