# Proposal: Enum Underlying Types and Explicit Discriminants

Status: **Adopted and applied (Q200), 2026-12-07**
Amends: `spec/language.md` §4.3b (plain enums, storage, lowering, `Zeroable`), §4.8 (`as` from an enum), §13.2/§13.3 (C-ABI-compatible types, `cinclude` of C enums); `spec/grammar.md` §2.2 (`enum_decl`, `variant`); `spec/lib/meta.md` §3 (`Variant`), `spec/lib/derive.md`.
Source: C23 (`enum E : uint8_t`, N3030) and C++11 `enum E : T`. Rust `#[repr(u8)]` and explicit discriminants are the other model.

## Problem

A SafeC plain enum has no chosen representation and no chosen numbers:
- Variants are numbered `0, 1, 2, ...` in declaration order, and nothing else can be written (`grammar.md`: `variant = ident [ "(" type_list ")" ]`).
- The storage is "a tag, `u8` up to 256 variants, then `u16`, then `u32`", and "sizes and alignments are implementation-defined" (§4.3b, §14.3). The C lowering of a *plain* enum is not specified at all; only payload enums have an example.
- So a plain enum is **not C-ABI-compatible** (§13.3): it cannot be a field of an `extern "C"` struct, a parameter of an exported function, or a register field.

The use cases that need a chosen representation are exactly the ones that design rule 4 ("anything possible with C must stay expressible") is about:

| Use | Needs |
|---|---|
| Device registers, bit fields: `enum Mode: u8 { Idle = 0, Run = 1, Sleep = 3 }` | fixed width, chosen values (gaps allowed) |
| Wire and file formats: opcodes, message types, `enum Op: u16` | chosen width and values, stable across builds |
| FFI: C `enum` parameters, `errno`-like codes, `SEEK_SET`-like families | C-compatible integer representation |
| Tagged unions in C-compatible layout: `enum Shape: u8 { Circle(f32), ... }` | specified tag type and layout |
| `repr`-sensitive tables: `[N]u8` indexed by an enum | known size, known values |

Today the only workaround is `const` integers and loose `u8` values, which gives up `match` exhaustiveness and every other check the enum provides.

## Design choices

### Choice A: underlying type and discriminants in the declaration (recommended)

```
enum Mode: u8 { Idle = 0, Run = 1, Sleep = 3 }
enum Op: u16 { Nop, Load = 0x10, Store, Halt = 0xFF }    // Store is 0x11
pub enum Shape: u8 { Circle(f32), Rect(f32, f32), Empty } // payload enum, tag is u8
```

Grammar (replaces `enum_decl` and `variant`):
```
enum_decl = vis "enum" ident [ generic_params ] [ ":" int_type ] [ where_clause ] "{" [ variant_list ] "}" ;
variant   = ident [ "(" type_list ")" ] [ "=" const_expr ] ;
```
- The `: T` clause follows the generic parameters, as in C23 and C++. It reads like a type annotation, which is what it is.
- `= expr` is allowed on **plain** variants and on payload variants when `: T` is written (see §5).

### Choice B: a pragma `pragma(repr(u8))` plus `= expr`
Consistent with `packed` and `align` (§3.1, Q111), and keeps the grammar unchanged for the type. But the representation changes the *type system* (`as`, `from_int`, `Zeroable`, FFI compatibility), not only layout, so a declaration-level clause is the honest place for it. `packed` and `align` change layout only. Not recommended; kept open because it costs no grammar.

### Choice C: no underlying type, only discriminants
Cheaper, but leaves the width unspecified, so none of the FFI and register cases work. Rejected.

## Proposed resolution (Choice A)

### 1. Underlying type
- `T` is a fixed-width integer (`i8..i64`, `u8..u64`) or a `c_*` type (so an FFI enum can say `: c_int`). `bool`, `char`, `usize`, `isize` and floats are errors. `usize`/`isize` are excluded because the width is a target property.
- Without `: T`, nothing changes: the enum keeps the implementation-defined tag of §4.3b and remains **not** C-ABI-compatible. Existing programs keep their meaning.
- With `: T`, `sizeof(E) == sizeof(T)` and `alignof(E) == alignof(T)` for a plain enum. This is the C-ABI promise.

### 2. Discriminants
- `= e` is a compile-time constant of type `T` (a literal, a `const`, or a pure constant expression, §3.2). A variant without `= e` takes the previous value plus one; the first takes `0`. (Same rule as C and Rust.)
- Values must fit `T` and must be **pairwise distinct**. C allows duplicates; SafeC does not, because `match` exhaustiveness, `from_int` and `derive` need `value → variant` to be a function. Error E3xx (new): "discriminant does not fit the underlying type", E3xx (new): "duplicate discriminant `v` for `A` and `B`".
- Order of declaration is not required to match order of value; a derived `Ord` orders by **declaration order**, not by value (state this once: it keeps the existing behaviour of `derive_ord`, and makes the choice explicit; value order is `E as T`).

### 3. Conversions
- `E as I` (§4.8): the discriminant of the variant, as today (no longer "the position"). The existing compile-time check "error when the target type cannot hold every variant's number" now checks the *discriminants*. `E as T` and any wider integer always succeed.
- `E.from_int(n: I) -> Option(E)` (Q127) is unchanged in shape: `Some` for `n` equal to a discriminant, else `None`. For a sparse enum it compiles to a `switch`, not a bounds test. It stays pure and usable in propositions.
- There is still **no** unchecked integer-to-enum conversion in safe code. A value outside the declared set is not an `E` (it would make `match` incomplete); an `unsafe` cast `n as E` is deliberately not added. Hardware and wire values that may be undeclared stay integers, and are converted with `from_int` at the boundary. This is the safety property the underlying type must not weaken.

### 4. Lowering (rule 5)
C99's `enum` is not usable for the type: its underlying type is implementation-defined (C99 6.7.2.2p4) and its constants must fit `int` (6.7.2.2p2). So:
- The enum type lowers to `typedef uint8_t E;` (the C type of `T`; `typedef int E;` for `c_int`).
- Each use of a variant lowers to the **literal value**, cast to `T`: `(uint8_t)3`. The compiler knows every value, so no named C constants are needed.
- For debuggers, the compiler may *also* emit `enum { E_Sleep = 3 };` for each variant whose value fits `int` (anonymous, never used by generated code). Optional, not specified.
- `match` lowers to a `switch` over `T` with literal `case` labels, which C99 allows for integer constant expressions.
- The type is passed and returned by value as plain `T`, so `extern "C"` and `pub extern "C" fn` use it with no conversion (§13.3).

### 5. Payload enums with an underlying type
`enum Shape: u8 { Circle(f32), Rect(f32, f32), Empty }` fixes the **tag** type and the tag values; layout is then specified as the C struct `{ T tag; union { ... } u; }` already shown in §4.3b, with the payload structs in order. Consequences:
- It is C-ABI-compatible exactly when every payload type is (§13.3), so a SafeC tagged union can be handed to C code and read back.
- `= expr` on a payload variant sets its tag value.
- Without `: T` a payload enum keeps the current rules.
This part is independent and may be deferred to a second step without blocking the plain-enum part.

### 6. `Zeroable` and zero-initialisation
Today a zeroed enum is "the first variant" (§4.3b). With discriminants the zero bit pattern is a valid value only if some variant has the value `0`. Rule: an enum is `Zeroable` iff it has a variant whose discriminant is `0` (and, for a payload enum, that variant's payload is `Zeroable`); a zeroed value is that variant. For every existing enum this is the first variant, so nothing changes. An omitted struct field (Q29) of an enum type that is not `Zeroable` is an error, as for any type.

### 7. Interaction with the rest
- `pragma(non_exhaustive)` (Q173) is orthogonal and composes: it concerns the *source set* of variants, not the values.
- `std/meta`: `Variant.tag` is documented as "declaration order from 0", and `variants_of` returns declaration order. Keep `tag` as the declaration index and add the discriminant as a new field (representation in Open questions). `meta.underlying_of(E) -> type` returns `T`, or an error for an enum without `: T`.
- `std/derive`: `derive_eq`, `derive_hash` use the discriminant (equal values iff equal variants); `derive_ord` keeps declaration order (§2). A `derive_format` prints the variant name.
- Proofs (rules.md C.5): plain enums remain admissible value data; the `from_int` law and the `as` law reference discriminants instead of positions. Laws about `E as T` that were true by position (`E.A as u8 == 0`) must be restated.
- `cinclude` of C enums (language §13.2): enumeration *constants* already become `const NAME: T`. A C `enum X` could translate to a plain enum with the underlying type the target C compiler chose for it, when every constant fits. C enums are open (any integer in the underlying range is a valid value); that mismatch needs a decision, so **this proposal does not change `cinclude`** and keeps the present mapping.
- Generic enums: `enum Opt(T: type): u8 { None, Some(T) }` is allowed for payload enums only (§5).

### 8. Errors
New codes in the E3xx type range: underlying type not an allowed integer type; discriminant not a compile-time constant of `T` (reuse E511's wording if a closer code exists); discriminant out of range; duplicate discriminant; `: T` on an enum with a payload before step 2 of the rollout. Allocation of numbers is left to the diagnostics table.

## Rollout

1. **Step 1 (this proposal's core):** `: T` and `= expr` on plain enums, with lowering, `as`, `from_int`, `Zeroable`, `meta`, `derive`.
2. **Step 2:** `: T` on payload enums with the specified C layout.
3. **Not now:** open (non-exhaustive-valued) enums, bit-flag sets (`Flags(E)` with `|`/`&` is a library type built on integers and does not need language support), `cinclude` mapping of `enum X`.

## Alternatives considered

- **Newtype integer constants** (`struct Mode(u8)` with `const IDLE: Mode`): works today, but gives up `match` exhaustiveness and `from_int`, and does not help payload enums. It stays the answer for *open* value sets.
- **C23 semantics verbatim** (any duplicate values, no checks): rejected, see §2.

## Open questions

- `Variant` in `std/meta` needs the discriminant. Candidates: `value: i64` (loses `u64` values above `i64::MAX`), `value: u64` as the bit pattern sign-extended for signed `T`, or a separate `meta.discriminant_of(E, variant) -> u64`. Proposed: add `value: u64` (bit pattern at the width of `T`, sign-extended) and document it.
- Should the underlying type be allowed to be a type alias of an integer (`type Byte = u8; enum E: Byte`)? Proposed yes, since aliases are transparent (§6.5).
- Should `c_int` family underlying types be restricted to enums declared in `extern "C"` blocks? Proposed no; a pure-SafeC enum may use them.
- Interaction with `derive_ord` by declaration order versus by value: keep declaration order (stated above); revisit if users expect value order.

## Acceptance

- `enum Mode: u8 { Idle = 0, Run = 1, Sleep = 3 }`: `sizeof(Mode) == 1`, `Mode.Sleep as u32 == 3`, `Mode.from_int(2) == None`, `Mode.from_int(3) == Some(Mode.Sleep)`, a `match` listing the three variants needs no `default`.
- A duplicate or out-of-range discriminant is a compile error.
- The enum can be a field of a `pub extern "C" fn` parameter and of a C-compatible struct; the generated C has `typedef uint8_t Mode;` and uses `(uint8_t)3` for `Mode.Sleep`.
- `Zeroable` holds for `Mode` and does not for `enum E: u8 { A = 1, B = 2 }`.
- Every existing enum (no `: T`, no `= expr`) lowers and behaves exactly as before.
