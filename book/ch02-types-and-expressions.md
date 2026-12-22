# Chapter 2. Types, Operators, and Expressions

Craft removes C's implicit integer promotions and usual arithmetic conversions, restricts zero-initialization to types whose all-zero bit pattern is valid, and repairs several notorious C operator-precedence traps.

## 2.1 Primitive Types and Literals

Every primitive scalar has a fixed, explicit width (except `isize`/`usize`, which match the target pointer width):

| Group | Types | Representation & Semantics |
|---|---|---|
| Signed integers | `i8`, `i16`, `i32`, `i64`, `isize` | Two's complement; wrap modulo 2^N |
| Unsigned integers | `u8`, `u16`, `u32`, `u64`, `usize` | Unsigned binary; wrap modulo 2^N; `usize` is C `size_t` |
| Floating point | `f32`, `f64` | IEEE-754 binary32 / binary64; no silent contraction |
| Logical & scalar | `bool`, `char`, `void` | `bool` is `true`/`false`; `char` is a Unicode scalar (`u32`) |

### Literals

- **Integer literals** (`42`, `0xff`, `0b1010_0101`, `1_000_000`) are untyped and adapt to their expected integer type. Out-of-range literals are a compile error (**E313**): `const x: u8 = 256;` is rejected. When unconstrained, an integer literal defaults to `i32`. There are **no** C literal suffixes like `42u` or `100ULL` (**E101**); write `42 as u32` or annotate the binding.
- **Floating-point literals** (`3.14`, `1.0e-6`) adapt to `f32` or `f64` and default to `f64`. Floating-point values are forbidden in compile-time evaluation (**E603**) so compile-time results are bit-identical across hosts.
- **Character and string literals:** `'a'`, `'\n'`, `'\x7f'` are character/byte literals; `"hello"` is a `str(static)`; raw strings `r#"no \n escapes"#` omit escape processing (an unterminated raw string is **E115**).
- **Duration literals** (`250ms`, `5s`, `2m`, `1h`) have type `u64` representing milliseconds (overflowing `u64` is **E102**) and are used with structured concurrency timeouts (Chapter 11).

### `void`

`void` marks a function that returns no value. Unlike C's `void *`, `void` may not be used as the type of a variable, parameter, array element, or pointee of `own`/`ref`/`mut`/`gc` (**E319**). For untyped raw memory in FFI, use `ptr u8` or `ptr const u8`.

## 2.2 Explicit Conversions and Tuples

There are **no implicit conversions** in static Craft. Adding a `u8` to an `i32` or passing an `i32` where a `usize` is expected is a type mismatch (**E300**). Convert explicitly with `as` (`book/examples/ch-02/casts.craft`):

```craft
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

How `as` behaves across scalar types:

- **Integer to integer:** widens by sign-extending (signed) or zero-extending (unsigned), or narrows modulo 2^N. To check that a value fits before converting, use `u8.checked_from(i32, x)` (returns `Option(u8)`).
- **Integer and float:** `i as f64` converts to nearest IEEE-754 value. Float-to-integer conversion with `as` is not silent UB; for checked or saturating float-to-integer conversion, use `num.try_float_to_int` or `num.sat_float_to_int` from `std/num`.
- **`bool` conversions:** `b as i32` yields `0` or `1`. Converting an integer to `bool` with `as` is forbidden (**E314**); write `x != 0`.
- **Pointer and trait-object casts:** `as` also widens a borrow to a trait object (`&r as dyn_ref(_, Shape)`, Chapter 8) and converts between raw pointer types inside `unsafe` (Chapter 12).

### Tuples

`(u8, i32)` is an anonymous tuple of two or more elements that lowers to a C99 struct. Access fields by destructuring (`const (w, full) = ...;`) or positional index (`t.0`, `t.1`; an out-of-range index is **E307**). Empty tuples `()` and 1-element tuples `(T,)` do not exist (**E111**); use `void` for no value and `T` for one value.

## 2.3 `Zeroable` and Uninitialized Declarations

In C, `struct Header h;` leaves indeterminate stack bytes, and `memset(&s, 0, sizeof s)` happily produces null function pointers or invalid references. Craft solves both problems with the compiler-checked `Zeroable` requirement (`book/examples/ch-02/zeroable.craft`):

```craft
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

When you write `var h: Header;` without an initializer, Craft **zero-initializes** `h` — and permits the declaration **only** if `Header` satisfies `Zeroable` (otherwise error **E301**). The same rule applies to omitted fields in struct literals (`Header { flags: 6 }`) and zero-filled array literals (`const buf: [64]u8 = [..];`).

| `Zeroable` (all-zero bits valid) | Not `Zeroable` (initializer always required) |
|---|---|
| Integers, floats, `bool` (`false`), `char` (`'\0'`) | `own(T)` (non-null owner) |
| `ptr(T)`, `ptr const T` (`null`) | `ref(a, T)`, `mut(a, T)` (non-null borrows) |
| Slices (`[]T`, `^[]T`), `str` (empty, len 0) | `gc(T)` (non-null GC handle) |
| Plain enums (if 0 is a valid discriminant), `Option(T)` (`None`) | Function values `(A) -> R`, closures, `dyn_*` trait objects |
| Structs and arrays whose fields/elements are all `Zeroable` | Any `Drop` type, or any aggregate containing a non-`Zeroable` field |

Because borrows and function pointers are not `Zeroable`, safe code can never manufacture a null reference or a null function pointer via default initialization.

## 2.4 Operator Precedence and C Traps Fixed

From tightest (1) to loosest (11):

1. **Postfix:** `f(x)`, `a[i]`, `a[lo..hi]`, `x.f`, `t.0`, `T{...}`, `e?`
2. **Prefix:** `-x`, `!b`, `~x`, `&x`, `^x`, `*p`
3. **Cast:** `x as T` — binds looser than prefix, so `&x as dyn_ref(a, R)` parses as `(&x) as ...` and `-x as i64` parses as `(-x) as i64`
4. **Multiplicative:** `*`, `/`, `%`
5. **Additive:** `+`, `-`
6. **Shifts:** `<<`, `>>` — shift counts `< 0` or `>= bit_width` trap deterministically (no C shift UB)
7. **Bitwise:** `&`, `^`, `|` — **all at the same precedence level, tighter than `==`**
8. **Comparison:** `==`, `!=`, `<`, `<=`, `>`, `>=` — **non-associative**
9. **Logical AND:** `&&` (short-circuit, `bool` only)
10. **Logical OR:** `||` (short-circuit, `bool` only)
11. **Fallback:** `e or fallback`, `e or else (x) { ... }` — **non-associative** (Chapter 7)

Three classic C bugs are prevented at parse time:

- **Bitwise vs comparison:** In C, `x & MASK == 0` parses as `x & (MASK == 0)`. In Craft, bitwise operators bind tighter than `==`, so `x & MASK == 0` means `(x & MASK) == 0`.
- **Mixing bitwise operators without parentheses:** `a | b & c` is error **E108**. Parenthesize mixed bitwise expressions explicitly (`book/examples/ch-02/bitflags.craft`):

```craft
fn pack_flags(read: bool, write: bool, exec: bool) -> u8 {
    const r: u8 = if read { 0x04 } else { 0 };
    const w: u8 = if write { 0x02 } else { 0 };
    const x: u8 = if exec { 0x01 } else { 0 };
    return (r | w) | x;
}

fn has_all(mode: u8, mask: u8) -> bool {
    return (mode & mask) == mask;
}

fn main() -> i32 {
    const mode = pack_flags(true, false, true);
    const masked = (mode & 0x05) | 0x00;
    if has_all(masked, 0x05) && !has_all(masked, 0x02) {
        return 0;
    }
    return 1;
}
```

- **Chained comparisons:** `0 <= x < 10` is error **E106** (in C it silently compares `(0 <= x)` — which is `0` or `1` — against `10`). Write `0 <= x && x < 10`.

Bitwise operators (`&`, `|`, `^`, `~`, `<<`, `>>`) apply to integer types only, never `bool`.

## 2.5 `sizeof`, `alignof`, and `typeof`

- `sizeof(T)` and `alignof(T)` are built-in compile-time expressions returning `usize` for any concrete runtime type `T`. Applying them to a compile-time-only type (`type`, `token`, `prop`) is **E608**, and applying them to an uninstantiated type parameter in a compile-time position is **E609**. For every compile-time `sizeof`/`alignof`, the emitted C99 includes a static layout assertion (`sc_layout_chk`) so any disagreement with the target C compiler fails loudly (**E408**).
- `typeof(expr)` yields the static type of a value expression `expr` (applying `typeof` to a type is **E323**).

## 2.6 Exercises

1. Write a function `swap_nibbles(x: u8) -> u8` that swaps the high 4 bits and low 4 bits of a `u8` using shifts and bitwise `|`.
2. Add a field `owner: own(i32)` to `Header` in `zeroable.craft` and verify that `var h: Header;` is rejected with **E301**. How must `h` be initialized instead?
3. Write a function `checked_mul_add(a: i32, b: i32, c: i32) -> Option(i32)` using `checked_mul` and `checked_add`.
4. What is the difference between `-(x as i64)` and `-x as i64` when `x: i32` equals `i32.min_value()`?

---
[← Chapter 1. A Tutorial Introduction](ch01-introduction.md) | [Index](index.md) | [Next: Chapter 3. Control Flow and Pattern Matching →](ch03-control-flow.md)
