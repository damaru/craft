# Chapter 2. Types, Operators, and Expressions

SafeC removes C's implicit integer promotions, narrows zero-initialization to types for which all-zero bits are valid, and fixes several well-known C precedence traps.

## 2.1 Primitive Types

| Group | Types | Notes |
|---|---|---|
| Signed integers | `i8`, `i16`, `i32`, `i64`, `isize` | Two's complement; wrap modulo 2^N |
| Unsigned integers | `u8`, `u16`, `u32`, `u64`, `usize` | Wrap modulo 2^N; `usize` is C `size_t` |
| Floating point | `f32`, `f64` | IEEE-754; untyped float literals default to `f64` |
| Logical & scalar | `bool`, `char`, `void` | `char` is a Unicode scalar (`u32`) |

Untyped integer literals adapt to their target type (checked for range) and default to `i32` when unconstrained.

## 2.2 Explicit Conversions and Tuples

There are **no implicit conversions** in static SafeC. Mixing `u8` and `i32` requires `as` (`book/examples/ch-02/casts.sc`):

```
fn widen_and_wrap(a: u8, b: u8) -> (u8, i32) {
    const wrapped: u8 = a + b;
    const wide: i32 = (a as i32) + (b as i32);
    return (wrapped, wide);
}

fn main() -> i32 {
    const (w, full) = widen_and_wrap(200, 100);
    return full - (w as i32);
}
```

- `200 + 100` in `u8` wraps to `44` deterministically; in `i32` it produces `300`.
- `as` between integer types wraps modulo 2^N; to detect that a conversion would lose information, use the prelude method `u8.checked_from(i32, x)`, which returns `Option(u8)`.
- `bool as T` yields `0` or `1`; converting an integer to `bool` with `as` is an error (write `x != 0`).
- `(u8, i32)` is an anonymous tuple lowering to a C99 struct; fields are accessed by destructuring (`const (w, full) = ...`) or positional index (`t.0`, `t.1`).

## 2.3 `Zeroable` and Uninitialized Declarations

In C, `struct S x;` leaves stack garbage and `calloc` silently produces null function pointers. In SafeC, `var h: Header;` zero-initializes `h`, but **only** when `Header` satisfies the compiler-checked `Zeroable` requirement (`book/examples/ch-02/zeroable.sc`):

```
struct Header {
    magic: u32,
    flags: u16,
    len: usize,
}

fn has_flag(h: ref(Header), mask: u16) -> bool {
    return (h.flags & mask) != 0;
}

fn main() -> i32 {
    var h: Header;
    h.flags = 0x06;
    if has_flag(&h, 0x02) {
        return 0;
    }
    return 1;
}
```

Types that are `Zeroable`: integers, floats, `bool`, `char`, `ptr(T)`, slices, `str`, plain enums, `Option(T)` (zero is `None`), and aggregates of `Zeroable` types. Types that are **not** `Zeroable` (and always require an explicit initializer): `own(T)`, `ref(a, T)`, `mut(a, T)`, `gc(T)`, function values, closures, trait objects, and `Drop` types. This guarantees safe code can never manufacture a null borrow or null function pointer.

## 2.4 Operator Precedence

From tightest (1) to loosest (11):

1. Postfix: `f(x)`, `a[i]`, `a[lo..hi]`, `x.f`, `t.0`, `T{...}`, `e?`
2. Prefix: `-x`, `!b`, `~x`, `&x`, `^x`, `*p`
3. Cast: `x as T` (binds looser than prefix, so `&x as dyn_ref(a, R)` is `(&x) as ...` and `-x as T` is `(-x) as T`)
4. Multiplicative: `*`, `/`, `%`
5. Additive: `+`, `-`
6. Shifts: `<<`, `>>` (shift count `< 0` or `>= width` traps)
7. Bitwise: `&`, `^`, `|` — **same level, no mixing without parentheses** (`a | b & c` is error E108; tighter than `==`, so `x & MASK == 0` works without the classic C trap)
8. Comparison: `==`, `!=`, `<`, `<=`, `>`, `>=` (non-associative: `a < b < c` is E106)
9. Logical AND: `&&` (short-circuit, `bool` only)
10. Logical OR: `||` (short-circuit, `bool` only)
11. Fallback: `e or fallback`, `e or else (x) { ... }` (non-associative, Chapter 7)

Bitwise operators apply to integer types only, never `bool`.