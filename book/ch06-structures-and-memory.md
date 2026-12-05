# Chapter 6. Structs, Enums, Unions, and Memory

SafeC keeps C's flat data layouts and adds tagged unions, lifetime-tracked strings, borrow-checked arenas, explicit reference counting, and optional garbage collection.

## 6.1 Structs, Tagged Unions, and Type Aliases

- **Structs:** fields are private by default (`pub field: T` to expose). Omitted fields in `S { a: 1 }` are zero-initialized only when `Zeroable`.
- **Tagged unions (`enum`):** variants may carry tuple payloads (`book/examples/ch-06/tagged_union.sc`):

```
enum Token {
    Eof,
    Num(i64),
    Ident(str(static)),
}

fn token_value(t: &Token) -> i64 {
    return match t {
        Token.Eof => { 0 }
        Token.Num(n) => { *n }
        Token.Ident(s) => { s.len as i64 }
    };
}

fn main() -> i32 {
    const tok = Token.Num(42);
    return token_value(&tok) as i32;
}
```

`match s` on an owned tagged union moves non-`Copy` payloads and consumes `s`; `match &s` and `match ^s` borrow payloads as `ref` and `mut`. `type Alias = T;` declares a transparent type alias.

## 6.2 `str(a)`, `String`, and `CStr`

- `str(a)` (sugar `str`) is a borrowed byte view (`{ const uint8_t *ptr; size_t len; }`); it never owns and cannot outlive `a`. String literals have type `str(static)`.
- `String` (`std/str`, imported with `use text = include(std/str.sc);`) is an owned, growable byte buffer that does not check for UTF-8; `s.as_str()` lends a `str(a)`, and while that borrow is live, growing the `String` is **E001**.
- `CStr` (`spec/memory.md` §4a) represents a NUL-terminated C string for FFI: `text.cstr("hello")` (the compile-time `cstr` function of `std/str`, called through the import alias) converts a compile-time string without allocating and rejects an interior NUL at compile time (**E601**), and `c.as_ptr()` yields `ptr const c_char`. Its owned counterpart is `CString`.
- `str.from_bytes(b)` (prelude) views bytes as text without a check, because `str` carries no UTF-8 invariant; UTF-8 validation (`utf8.validate`) and `char` iteration (`utf8.chars`) live in `std/utf8`.

## 6.3 Arenas, `Rc`/`Arc`, and `gc(T)`

SafeC lets each subsystem pick its memory strategy explicitly (`book/examples/ch-06/arena.sc`):

```
use region = include(std/arena.sc);

struct Node {
    val: i32,
}

fn main() -> i32 {
    var arena = region.Arena.new(4096);
    const n1 = arena.alloc(Node { val: 10 });
    const n2 = arena.alloc(Node { val: 32 });
    const total = n1.val + n2.val;
    arena.reset();
    return total;
}
```

- **Arenas (`std/arena`):** `arena.alloc(v)` borrows `arena` as `ref(a, Arena)` and returns `mut(a, T)`; `reset` runs no element drops, so a `T` that needs a drop (`own(T)` or a `Drop` type) is rejected with **E320**, and a `T` containing `gc` with **E013**. Because `arena.reset()` requires `^arena`, calling `reset()` while `n1` or `n2` is still live is a compile error (**E001**) — use-after-reset is impossible in safe code.
- **Reference counting (`Rc(T)`, `Arc(T)`):** deterministic shared ownership in `std/rc`. Neither is `Copy` (`Rc.new(v)` creates one); call `.clone()` explicitly; neither satisfies `Deref`, so access to the shared value is the visible `r.get()`, which yields `ref(_, T)` only. `Weak(T)` and `ArcWeak(T)` (made with `r.downgrade()`, turned back into a strong handle with `upgrade()`) hold the block without keeping `T` alive, so a back-pointer does not form a leaking cycle.
- **Garbage collection (`gc(T)`):** `gc.new(expr)` / `gc.zeroed(T)` allocate in the GC heap (Boehm `libgc` binding, chosen with `--gc-binding`; using `gc` without one is **E214**), and `gc.try_new(expr)` returns `Result(gc(T), T)` instead of aborting. `gc(T)` is `Copy`; safe code allows `&g` (`ref`) only — forming `^g` is **E001** (mutate through `Cell(T)` or `RefCell(T)` of `std/cell`, as in `gc(RefCell(Node))`, or use `unsafe`). `box` of a GC-carrying type lowers to traced uncollected storage so Boehm never frees live reachable `gc` handles.

## 6.4 Unions and Layout Pragmas

C-style untagged `union` and struct layout pragmas (`pragma(packed)`, `pragma(align(N))`) support wire protocols and hardware formats (`book/examples/ch-06/layout_union.sc`):

```
pragma(packed)
struct WireHdr {
    kind: u8,
    len: u32,
}

union FloatBits {
    f: f32,
    u: u32,
}

fn to_bits(x: f32) -> u32 {
    const b = FloatBits { f: x };
    unsafe { return b.u; }
}

fn main() -> i32 {
    const h = WireHdr { kind: 1, len: 16 };
    const u = to_bits(1.0);
    if h.len == 16 && u != 0 { return 0; }
    return 1;
}
```

Reading a field of an untagged `union` requires `unsafe`; taking a safe `&h.len` to a `packed` struct field is a compile error (unaligned reference; copy the field instead).