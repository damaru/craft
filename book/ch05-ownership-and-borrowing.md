# Chapter 5. Ownership, Borrowing, and Lifetimes

SafeC enforces memory safety at compile time with zero runtime drop flags and zero reference counts in the core language (`spec/borrow-checker.md`).

## 5.1 Owners, Moves, and `unbox`

`own(T)` is a non-null, single-owner heap pointer. Any type containing `own(T)` or satisfying `Drop` is an **owner** (non-`Copy`).

- `box(expr)` allocates space for `T`, moves `expr` into it, and returns `own(T)`.
- `box_zeroed(T)` allocates a zeroed `T` (requires `Zeroable(T)`).
- `try_box(expr)` and `try_box_zeroed(T)` do not abort on out-of-memory: `try_box` returns `Result(own(T), T)`, giving the value back in `Err` so no owner is lost, and `try_box_zeroed` returns `Option(own(T))`.
- `free(p)` releases `p` explicitly; otherwise an `Owned` value is dropped automatically when its scope exits (struct fields in reverse declaration order).
- `unbox(p)` moves `T` out of `own(T)` onto the stack and frees the heap shell (`book/examples/ch-05/own_and_unbox.sc`):

```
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

After a move, `free`, or `unbox`, the source binding enters state `Moved` or `Freed`; any further use is error **E002**. Partial moves out of a struct field (`s.f`), array element (`a[i]`), or dereference (`*p`) are forbidden (**E002**); use the prelude `swap(^a, ^b)` to exchange owned values in place, `replace(^dst, v)` to move a new value in and the old one out, or `take(^opt)` to leave `None` behind in an `Option`.

**Deep `const`:** `const p: own(Buf) = ...;` forbids mutating `*p` (`^p` and `p.len = ...` are errors). Declare `var p: own(Buf)` when mutation through the pointer is needed.

## 5.2 Shared and Exclusive Borrows

- `&pi` creates a `Shared` loan (`ref(a, T)` / `&T`). Any number of shared borrows may coexist; writing through `ref` is **E003**.
- `^pi` creates a `Mut` loan (`mut(a, T)` / `^T`). While a `Mut` loan is live, no other read, write, borrow, move, or drop may overlap `pi` (**E001**).
- **Disjoint struct fields:** two paths overlap if and only if one is a prefix of the other (array/slice indices collapse to `[*]`). Distinct concrete fields `p.a` and `p.b` are disjoint and may be borrowed simultaneously (`book/examples/ch-05/disjoint_borrows.sc`):

```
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

- **Non-lexical liveness (NLL):** `ra` and `mb` are last used at `add_to(mb, ra)`, so both loans end immediately after that call, making `swap(^p.a, ^p.b)` legal on the next line.
- **Deref-borrowing and reborrowing:** `&p` / `^p` on `own(T)` borrows `*p`; passing `m: mut(a, T)` directly to a `mut` parameter implicitly reborrows `^*m`, freezing `m` for the call and leaving `m` usable afterward.

## 5.3 Named Lifetimes and Variance

Inside function bodies, lifetimes are inferred. Across function signatures, declare `a: lifetime` when a returned borrow is tied to an input (`book/examples/ch-05/lifetimes.sc`):

```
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

- `ref(a, T)`, `slice(a, T)`, `str(a)`, and `dyn_ref(a, R)` are **covariant** in `a` and `T` (`str(static)` is accepted for any `str(a)`).
- `mut(a, T)`, `slice_mut(a, T)`, and `dyn_mut(a, R)` are **covariant** in `a` and **invariant** in `T` (preventing storing a short borrow into a long-lived `mut` slot).

## 5.4 Control-Flow Joins Without Drop Flags

If an owner `x` is moved or freed on one branch of an `if` or `match` and stays `Owned` on another, SafeC inserts a static drop of `x` on the `Owned` incoming edge right before the join and marks `x` as `Moved` after the join. No runtime boolean drop flag is ever emitted.