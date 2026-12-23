# Chapter 6. Structs, Enums, Unions, and Memory

Craft preserves C's flat, predictable data layouts — no hidden vtables, no object headers, no implicit boxing — while adding tagged unions, lifetime-tracked strings, borrow-checked arenas, explicit reference counting, and optional garbage collection (`spec/memory.md`).

## 6.1 Structs, Tagged Unions, and Type Aliases

### Structs

Struct fields are private by default; prefix individual fields with `pub` to expose them outside the declaring unit. In a struct literal `S { a: 1 }`, any omitted field is zero-initialized **only** if its type implements `Zeroable` (otherwise **E301**).

### Tagged Unions (`enum`)

A Craft `enum` can be either a plain C-like discriminant enum or a **tagged union** whose variants carry tuple payloads (`book/examples/ch-06/tagged_union.craft`):

```craft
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

Key enum rules:

- **Borrowing vs moving in `match`:** `match t` on an owned `Token` moves non-`Copy` payloads and consumes `t`. `match &t` (as in `token_value`, where `t: &Token`) binds payloads as `ref(_, P)` (so `n: &i64`, dereferenced with `*n`), and `match ^t` binds payloads as `mut(_, P)`.
- **Explicit underlying types:** a plain enum may specify a fixed-width or C-ABI integer underlying type and explicit constant discriminants (invalid underlying types are **E326**, non-constant or out-of-range discriminants are **E327**/**E328**, duplicates are **E329**).
- **Type aliases:** `type Alias = T;` declares a transparent alias (including generic aliases such as `type Map(K: type, V: type) = HashMap(K, V, SipHash13);`).

## 6.2 `str(a)`, `String`, `CStr`, and UTF-8

Craft separates borrowed text, owned buffers, C strings, and UTF-8 validation into four explicit types:

| Type | Module | Ownership & Layout | Notes |
|---|---|---|---|
| `str(a)` (`str`) | Prelude | Borrowed `{ const uint8_t *ptr; size_t len; }` | String literals are `str(static)`; no NUL terminator assumed |
| `String` | `std/str` | Owned, growable heap byte buffer | `s.as_str()` lends `str(a)`; growing while borrowed is **E015**/**E001** |
| `CStr(a)` / `CString` | `std/str` | NUL-terminated borrowed / owned C string | `c.as_ptr()` returns `ptr const c_char` for FFI |
| `utf8` helpers | `std/utf8` | Validation & `char` decoding over `str` | `utf8.validate`, `utf8.is_valid`, `utf8.chars(s)` |

- **Compile-time C strings:** `use text = include(std/str.craft);` provides `text.cstr("hello")`, which produces a `CStr(static)` at compile time with zero allocation and rejects interior NUL bytes at compile time (**E601**).
- **Raw bytes to `str`:** `str.from_bytes(b)` (prelude) views a `[]u8` as a `str` without checking UTF-8, because `str` itself carries no UTF-8 invariant. Call `utf8.validate(b)` when you need verified UTF-8.

## 6.3 Choosing a Memory Strategy: Arenas, `Rc`/`Arc`, and `gc(T)`

Instead of forcing one memory model across an entire program, Craft lets each subsystem choose explicitly:

### Arenas (`std/arena`)

An `Arena` bump-allocates objects in bulk and frees them all at once on `reset()` or drop (`book/examples/ch-06/arena.craft`):

```craft
use region = include(std/arena.craft);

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

How the borrow checker makes arenas memory-safe with zero runtime checks:

- `arena.alloc(v)` borrows `arena` as `ref(a, Arena)` and returns `mut(a, T)` tied to the same lifetime `a`.
- `arena.reset()` takes `^arena` (`mut(_, Arena)`). Calling `arena.reset()` while `n1` or `n2` is still live conflicts with their `Shared` loan on `arena` (**E001**), and letting an arena borrow escape after `arena` is dropped is **E011**. Use-after-reset is impossible in safe code.
- Because `reset()` runs no individual destructors, allocating a type that needs a drop (`own(T)` or `Drop`) in an arena is rejected with **E320**, and allocating a `gc`-carrying type is **E013**.

### Reference Counting (`std/rc`)

`Rc(T)` (single-threaded) and `Arc(T)` (thread-safe, using `Atomic(usize)`) provide deterministic shared ownership:

- Neither is `Copy`; create one with `Rc.new(v)` / `Arc.new(v)` and increment the count explicitly with `.clone()`.
- Neither implements `Deref`, so reading the inner value is always visible as `r.get()` (returning `ref(_, T)`).
- To break reference cycles (such as parent back-pointers in a tree), call `r.downgrade()` to obtain a `Weak(T)` or `ArcWeak(T)`, and `w.upgrade()` (returning `Option(Rc(T))` / `Option(Arc(T))`) when accessing it.

### Garbage Collection (`gc(T)`)

For graph-heavy code, ASTs, or dynamic scripting (`Dyn`, Chapter 12), Craft supports opt-in Boehm `libgc` garbage collection via `--gc-binding` (using `gc` without a GC binding selected is **E214**):

- Allocate with `gc.new(expr)`, `gc.zeroed(T)`, `gc.try_new(expr)` (returns `Result(gc(T), T)`), or `gc.from_box(p)`.
- `gc(T)` is `Copy` and read-only in safe code (`&g` yields `ref(_, T)`; forming `^g` is **E001**). For interior mutability inside GC objects, use `Cell(T)` or `RefCell(T)` from `std/cell` (e.g., `gc(RefCell(Node))`).
- Placing an owner (`own(T)` or `Drop`) inside `gc(T)` is rejected (**E013**), because GC finalizers are not deterministic destructors. Conversely, `box` of a type containing `gc(T)` automatically uses traced uncollected storage so Boehm never collects live `gc` handles reachable from `own`.

### Summary of Memory Strategies

| Strategy | Ownership | Drops | Thread-safe | Best for |
|---|---|---|---|---|
| Stack / `own(T)` | Single owner | Deterministic LIFO | `Send` if `T: Send` | Default for almost all data |
| `Arena` (`std/arena`) | Bulk lifetime | Bulk `reset()` (no per-item drop) | No | Parsers, per-request scratch, ASTs |
| `Rc(T)` / `Arc(T)` | Shared refcount | Deterministic at count 0 | `Arc` only | Shared immutable graphs/configs |
| `gc(T)` (`--gc-binding`) | Traced GC | None (no `Drop` inside) | No | Cyclic graphs, `Dyn` scripts |

## 6.4 Untagged Unions and Layout Pragmas

For wire protocols, bit-level reinterpretation, and C interop, Craft supports C-style untagged `union` and layout pragmas `pragma(packed)` and `pragma(align(N))` (`book/examples/ch-06/layout_union.craft`):

```craft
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

Safety rules for low-level layouts:

- **Untagged `union`:** writing a union field is safe (provided the field is `Copy` — owners are forbidden inside untagged unions), while **reading** any field requires `unsafe` because Craft does not track which variant is active.
- **`pragma(packed)`:** removes inter-field padding. Reading a `Copy` field by value (`h.len`) is safe (the compiler emits an unaligned load), but taking a safe borrow (`&h.len` or `^h.len`) is a compile error because references must be aligned. Copy the field into a local variable first.
- **Pragma placement:** an item pragma (`pragma(packed)`, `pragma(align(N))`, `pragma(non_exhaustive)`) must appear immediately before the item it modifies (**E205**/**E206**/**E207**).

## 6.5 Exercises

1. Extend `Token` in `tagged_union.craft` with a `Str(str(static))` variant and update `token_value`. What error does the compiler report if you forget to add the arm to `match`?
2. In `arena.craft`, move `arena.reset();` above `const total = n1.val + n2.val;`. Explain why the borrow checker rejects it with **E001**.
3. Write a function `from_bits(u: u32) -> f32` using `FloatBits` in `layout_union.craft`, and test round-tripping `1.0` and `-2.5`.
4. Check `sizeof(WireHdr)` with and without `pragma(packed)` using `meta.static_assert` (preview of Chapter 9).

---
[← Chapter 5. Ownership, Borrowing, and Lifetimes](ch05-ownership-and-borrowing.md) | [Index](index.md) | [Next: Chapter 7. Error Handling →](ch07-error-handling.md)
