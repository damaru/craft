# Chapter 5. Ownership, Borrowing, and Lifetimes

Craft enforces memory safety — no use-after-free, no double-free, no dangling pointers, no aliasing mutation — statically at compile time with **zero runtime drop flags** and **zero reference counts** in the core language (`spec/borrow-checker.md`).

## 5.1 Owners, Moves, and `unbox`

Every value in Craft is either **`Copy`** (duplicated bitwise on assignment or argument passing, like `i32`, `f64`, `bool`, `ptr(T)`, `ref(a, T)`, `gc(T)`, and structs whose fields are all `Copy`) or an **owner** (single-owner, moved on transfer, and automatically dropped when its scope exits).

The fundamental heap owner is `own(T)`: a non-null, single-owner heap pointer. Any type containing `own(T)` or implementing `Drop` (Chapter 8) is automatically an owner.

### Allocation and Deallocation Builtins (Prelude)

| Builtin | Signature / Result | Behaviour |
|---|---|---|
| `box(expr)` | `own(T)` | Allocates heap memory for `T`, moves `expr` into it (aborts on OOM) |
| `box_zeroed(T)` | `own(T)` where `Zeroable(T)` | Allocates zeroed heap memory for `T` |
| `try_box(expr)` | `Result(own(T), T)` | Fallible allocation; returns `Err(expr)` on OOM so no owner is lost |
| `try_box_zeroed(T)` | `Option(own(T))` where `Zeroable(T)` | Fallible zeroed allocation; returns `None` on OOM |
| `unbox(p)` | `T` (consumes `own(T)`) | Moves `T` onto the stack and frees the heap shell |
| `free(p)` | `void` (consumes `own(T)`) | Explicitly drops `*p` and frees the heap allocation |
| `drop(x)` | `void` (consumes `x`) | Explicitly runs `x`'s destructor early |

Here is heap allocation paired with `unbox` (`book/examples/ch-05/own_and_unbox.craft`):

```craft
struct Buf {
    data: [64]u8,
    len: usize,
}

fn make_buf() -> own(Buf) {
    var b: own(Buf) = box_zeroed(Buf);
    b.len = 4;
    return b;
}

fn main() -> i32 {
    var b = make_buf();
    const raw = unbox(b);
    return raw.len as i32;
}
```

### Move States and Partial-Move Rules

The borrow checker tracks each owned local in one of three states: `Owned`, `Moved`, or `Freed`.

- **Use after move/free (E002):** using `b` after `unbox(b)`, `free(b)`, or passing `b` by value to another function is rejected with **E002**. Calling `free` on a `gc(T)` or non-owned pointer is **E012**.
- **No partial moves (E002):** moving an owner out of a struct field (`const x = s.buf;`), array element (`a[i]`), or dereference (`*p`) is forbidden (**E002**) so structs never enter half-initialized states. Instead, use the prelude ownership helpers:
  - `swap(^a, ^b)` exchanges two values in place;
  - `replace(^dst, new_val)` writes `new_val` into `dst` and returns the previous value;
  - `take(^opt)` replaces an `Option(T)` with `None` and returns the previous `Option(T)`.
- **Deep `const`:** `const p: own(Buf) = make_buf();` makes both the pointer **and** its pointee immutable — forming `^p` or writing `p.len = 4;` is rejected (**E003**). Declare `var p: own(Buf)` whenever mutation through the owner is required.

## 5.2 Shared and Exclusive Borrows

To let other functions read or modify data without transferring ownership, borrow it:

- **Shared borrow (`&pi`):** produces `ref(a, T)` (sugar `&T`). Any number of shared borrows of the same place may be live at once. Writing through a `ref` or calling a `self: ^T` method on it is **E003**.
- **Exclusive borrow (`^pi`):** produces `mut(a, T)` (sugar `^T`). While a `Mut` loan on place `pi` is live, **no other access** — read, write, shared borrow, exclusive borrow, move, or drop — may overlap `pi` (**E001**).

### Disjoint Struct Fields and Non-Lexical Lifetimes (NLL)

Two places overlap if and only if one path is a prefix of the other (array and slice indices collapse to `[*]`, so `a[0]` and `a[1]` overlap). Distinct fields `p.a` and `p.b` are disjoint and can be borrowed simultaneously (`book/examples/ch-05/disjoint_borrows.craft`):

```craft
struct Pair {
    a: i32,
    b: i32,
}

fn add_to(dst: ^i32, src: &i32) -> void {
    *dst += *src;
}

fn main() -> i32 {
    var p = Pair { a: 10, b: 32 };
    const ra = &p.a;
    const mb = ^p.b;
    add_to(mb, ra);
    swap(^p.a, ^p.b);
    return p.a;
}
```

Look closely at what makes this work:

1. **Disjoint loans:** `ra` borrows `p.a` (`Shared`) while `mb` borrows `p.b` (`Mut`). Neither path is a prefix of the other, so both coexist cleanly.
2. **Non-lexical liveness (NLL):** a loan lasts only until the **last use** of the borrow, not until the closing `}` of its enclosing block. Both `ra` and `mb` are last used in `add_to(mb, ra)`, so both loans end immediately after that call — making `swap(^p.a, ^p.b)` legal on the very next line.
3. **Container growth protection (E015):** holding a borrow `&v[0]` into a `Vec` or `Map` while calling a mutating method like `v.push(x)` is rejected with **E015** (an E001 conflict that specifically names the growth call), preventing iterator/pointer invalidation on reallocation.

### Deref-Borrowing and Reborrowing

- **Deref-borrowing:** `&p` and `^p` on an `own(T)` borrow `*p` as `ref(_, T)` / `mut(_, T)`.
- **Implicit reborrowing:** `mut(a, T)` is move-only (not `Copy`), because two live `mut` handles to the same place would alias. When you pass `m: mut(a, T)` directly to a parameter expecting `mut(_, T)`, Craft implicitly reborrows `^*m`, temporarily freezing `m` for the duration of the call and leaving `m` usable afterward.

## 5.3 Named Lifetimes and Variance

Inside function bodies, lifetimes are inferred automatically. Across function signatures, when a returned borrow is tied to one or more input borrows, declare a lifetime parameter `a: lifetime` (`book/examples/ch-05/lifetimes.craft`):

```craft
fn longer(a: lifetime, x: str(a), y: str(a)) -> str(a) {
    if x.len >= y.len {
        return x;
    }
    return y;
}

fn main() -> i32 {
    const s = longer("short", "longer string");
    return s.len as i32;
}
```

### Lifetime Rules and Errors

- **Elision / anonymous `_`:** in parameters, `&T`, `^T`, `[]T`, and `str` are shorthand for `ref(_, T)`, `mut(_, T)`, `slice(_, T)`, and `str(_)`, where each `_` gets a fresh lifetime. When a function returns a borrow, ambiguous or missing lifetime ties are reported as **E010**.
- **No dangling borrows (E017):** returning a borrow of a local variable, storing a short borrow into a longer-lived slot, or dropping/moving a borrowed value before the borrow's last use is **E017**.
- **Phantom lifetimes (E332):** every lifetime parameter on a struct or enum must appear in at least one field; if a type logically holds a lifetime without storing a borrow field directly, use `Held(a, T)`.

### Variance

Variance determines when a longer lifetime `'long` can be used where a shorter lifetime `'short` is expected (for instance, passing a `str(static)` literal to `longer` above):

| Type constructor | Lifetime `a` | Element / pointee `T` | Why |
|---|---|---|---|
| `ref(a, T)`, `slice(a, T)`, `str(a)`, `dyn_ref(a, R)` | **Covariant** | **Covariant** | Read-only: shrinking a lifetime or pointee lifetime is always safe |
| `mut(a, T)`, `slice_mut(a, T)`, `dyn_mut(a, R)` | **Covariant** | **Invariant** | Writable: covariance in `T` would allow writing a short-lived borrow into a long-lived `mut` slot |

## 5.4 Control-Flow Joins Without Drop Flags

In languages with runtime drop flags, conditionally moving an owner (`if cond { consume(b); }`) emits a hidden `bool` on the stack to decide whether to run the destructor at scope exit. Craft never emits drop flags.

Instead, at every control-flow join (after `if`/`else` or `match`), if an owner `x` is `Moved` or `Freed` on one incoming edge and still `Owned` on another:

1. Craft statically inserts `drop(x)` on the `Owned` incoming edge right before the join.
2. After the join, `x` is statically in state `Moved` (using it afterward is **E002**).

The compiler reports every edge-inserted drop with the `implicit_drop` lint (default `note`), and `craft --explain-drops` prints the exact location of every inserted drop.

## 5.5 Exercises

1. In `own_and_unbox.craft`, try returning `b.len as i32` after `const raw = unbox(b);`. Which error code does the borrow checker emit?
2. Write a function `first_mut(a: lifetime, xs: slice_mut(a, i32)) -> Option(mut(a, i32))` that returns `None` for an empty slice and `Some(^xs[0])` otherwise.
3. In `disjoint_borrows.craft`, move `swap(^p.a, ^p.b);` **before** `add_to(mb, ra);`. Explain why the borrow checker rejects it with **E001**.
4. Why is `mut(a, T)` invariant in `T`? Construct a 5-line counterexample that would create a dangling pointer if `mut(a, ref(b, i32))` were covariant in `b`.

---
[← Chapter 4. Functions, Methods, and Modules](ch04-functions-and-modules.md) | [Index](index.md) | [Next: Chapter 6. Structs, Enums, Unions, and Memory →](ch06-structures-and-memory.md)
