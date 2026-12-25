# std/derive: generated implementations for Eq, Hash, Format and Dyn conversion

Tier: compile-time (`spec/stdlib.md` §5; runs in Step 3; the generated code is ordinary run-time code)
Depends on: `std/meta` (`fields_of`, `variants_of`, `params_of`, `uses_param`, `type_name`), `std/target` (`HAS_GC`), and, through the code it generates, `std/hash` (`Hash`), `std/fmt` (`Format`, `Formatter`), `std/dyn` (`Dyn`, `IntoDyn`, `FromDyn`, `DynErr`), `std/induct` (the conjunction lemmas of the generated `Eq` proofs); prelude `PartialEq`, `Eq`
Replaces: hand-written `==`, hash and `printf`-style boilerplate; C X-macros over struct fields

## 1. Purpose and scope

Craft has no attributes and no `impl` blocks; a type meets a protocol by an explicit `implement` (`language.md` §9.9). `std/derive` writes the routine `implement` for the structural protocols: each function is a `comptime fn` that reflects on one `struct` or `enum` with `std/meta` and returns the items of a `implement`, built with `quote` and `$name` splices (`language.md` §3.5). It is a syntax macro, not a generics mechanism: the expansion is checked and borrow-checked where it is spliced, like hand-written code, and the compiler never re-expands it at instantiation.

A derive is written as an item-level call, in the unit that declares the type, after the declaration:

```
struct Point { x: i32, y: i32 }
derive.derive_eq(Point);          // grammar.md §2.1: a call to a comptime fn that yields items
derive.derive_hash(Point);
```

It does not: derive `Copy`, `Zeroable`, `Send`, `Sync` or `Drop` (the compiler implements the first four, `rules.md` §G.4.0; `Drop` is hand-written), add run-time reflection (design rule 5; `derive_dyn` produces direct conversion code, not a type table), or provide JSON text conversion (it composes with `std/json`, §10).

## 2. Import

```
use derive = include(std/derive.craft);
```

After the import: `derive.derive_eq`, `derive.derive_partial_eq`, `derive.derive_ord`, `derive.derive_hash`, `derive.derive_format`, `derive.derive_dyn` (the implementation also exports the §5.6 `derive_error`/`derive_errfrom` and the additional derived protocols `derive_clone`/`derive_default`). `FromDyn`, `DynErr` and `DynErrKind` are in `std/dyn`, not here. Generated code names the modules it needs (`std/fmt`, `std/hash`, `std/dyn`, `std/induct`) by the definition-site resolution of quotes (`language.md` §3.5, Hygiene): the user's unit need not import them for the expansion to resolve. To write the resulting names (a `Hash` bound in a `where` clause, `fmt.Formatter` in a hand-written `fmt`), the user imports them as usual.

## 3. Types

This module declares no type. `DynErr { kind: DynErrKind, field: str(static) }` and `DynErrKind` (`pragma(non_exhaustive)`) are declared in `std/dyn` next to `FromDyn` (`dyn.md` §3). The functions of §5 are compile-time functions with results of the syntax category `decl` (`language.md` §3.5).

## 4. Protocols

This module declares no protocol. `IntoDyn` and `FromDyn` are both declared in `std/dyn` (`dyn.md` §4); `FromDyn` is the inverse of `IntoDyn`, `from_dyn` never traps on a malformed `Dyn` (it returns `Err(DynErr)`), and neither has laws.

The implementations *generated* by the derives are listed in §5. A derive never writes an implementation for a protocol other than its own.

## 5. Functions and methods

### 5.0 Common rules of every derive

Every function of §5 takes `T: type`, the argument being the name of a `struct` or `enum` (a concrete type, or a generic declaration written without arguments, §5.5 of `std/meta`).

- **Where.** The call is legal only in the unit that declares `T`: the implementations it writes are for protocols that `std/derive` or the prelude, `std/hash`, `std/fmt`, `std/dyn` declare, so the only legal place is the unit of the head type of the first argument (`rules.md` §H.3). A call in any other unit is E507. It must come after the declaration (items expand in source order; before it, `T` is E200).
- **Which types.** `T` is a `struct` or an `enum` (plain or tagged). A `union`, a tuple, a primitive, a type alias to a foreign or primitive type, an opaque `extern "C"` type, or an abstract type parameter is an error (E601 naming the derive and the kind, from `std/meta`'s `kind_of`).
- **Once only.** A derive writes one family of implementations (several items: `derive_eq` writes `PartialEq` and `Eq`, `derive_ord` writes `PartialOrd` and `Ord`, §5.2a). If any implementation it would write already exists, hand-written or derived, the call is E506 (`rules.md` §H.2). In particular `derive_eq` and `derive_partial_eq` on a plain enum are E506: the compiler already provides `PartialEq` and `Eq` for plain enums. A derive may also require an implementation to exist first (`derive_ord` requires `Eq(T)`, E505 otherwise, §5.2a).
- **Field and payload protocols.** The expansion is ordinary code. A field or payload whose type does not implement the protocols of the family (for `derive_ord`, both `PartialOrd` and `Ord`) fails the expansion with E505 reported at the field, naming the quote and the call site (`language.md` §3.5, Checking). Nothing is silently skipped.
- **Generic declarations.** For a generic `struct` or `enum` named without arguments, `Pair`, the derive writes one generic implementation (per protocol of its family) over the declaration's parameters (`rules.md` §B.5): `implement(A: type, B: type) R(Pair(A, B)) where R(A), R(B) {... }`, with the lifetime and `const` parameters passed through unchanged. Only a `type` parameter that some field or payload type mentions, at any depth, is constrained by the derived protocol: `meta.uses_param(F, P)` (`meta.md` §5.2) is asked for every field type `F` and parameter `P`, so a phantom parameter, or one used only behind `ptr`, gets no bound. The implementation also carries the declaration's own `where` clause (the implied bounds are narrow, so they are restated). With arguments (`Pair(i32, bool)`) it writes a concrete implementation. Overlap with another implementation of the same protocol is E506.
- **Laws.** A derived implementation states a mode for every law of the protocol, never `by assume` (the one exception is `lt_equals` of `derive_ord`, which is `by proof` for value types and may be `by assume("derived")` for a type that needs a drop, §5.2a), because the default gate rejects `assumed` obligations (`rules.md` §G.4.5). The modes: **`by proof`** for the three `Eq` laws of `derive_eq` when the type qualifies (§5.2: generated concrete proof defs, no new trusted mode and no parametric lemma); **`by test(sample(256))`** (`rules.md` §B.2) for everything else: the `Eq` laws of a type that does not qualify, the laws of `derive_ord` (generated `Ord` proofs are) and the `consistent` law of `derive_hash`. If a law's parameters cannot be generated by `sample` (a field of type `own`, `gc`, `ptr`, a float or a function value; `rules.md` §B.2, §C.5) the derive stops with E601 saying to write the implementation by hand with an explicit mode.
- **Safe code only.** Derived code contains no `unsafe`; the spliced tokens carry the safety context of the quote or of the call site, and no `unsafe` block is written (`language.md` §3.5).
- **Discriminants.** For an enum with written discriminants, `derive_eq` and `derive_hash` compare and hash the discriminant (equal values iff equal variants), `derive_ord` keeps declaration order (value order is `E as T`), and `derive_format` prints the variant name.
- **Determinism.** The expansion depends only on the declaration of `T`: fields and variants in declaration order. The same declaration gives the same code on every target.

### 5.1 The functions

All are `pub comptime fn derive_*(T: type) -> decl`. At item level the returned `decl` quote holds the items of the expansion, several items allowed. Each runs when the call is expanded (Step 3, on demand), reads `T` with `std/meta`, and returns syntax; it has no run-time effect. The expansions below are normative in effect; the exact tokens are not (the shown form is for `struct Point { x: i32, y: i32 }`).

### 5.2 `derive_eq`, `derive_partial_eq`

```
pub comptime fn derive_eq(T: type) -> decl;
pub comptime fn derive_partial_eq(T: type) -> decl;
```

`derive_partial_eq` writes `PartialEq(T)`; `derive_eq` writes `PartialEq(T)` and `Eq(T)` (`derive_partial_eq` is, for types with float fields, which implement `PartialEq` but never `Eq`, `spec/generics.md` §4). Field protocol: `PartialEq(F)` for every field type (`Eq(F)` for `derive_eq`: a float field makes `derive_eq` E505).

```
implement PartialEq(Point) {
    const equals = (a: ref(Point), b: ref(Point)) -> bool => { return PartialEq.equals(&a.x, &b.x) && PartialEq.equals(&a.y, &b.y); };
}
implement Eq(Point) {
 theorem reflexive by proof(Point_eq_reflexive); // generated proof defs, below
    theorem symmetric by proof(Point_eq_symmetric);
    theorem transitive by proof(Point_eq_transitive);
}
comptime fn Point_eq_reflexive(a: ref(Point)) -> holds(PartialEq.equals(a, a)) {
    return induct.and_intro(PartialEq.equals(&a.x, &a.x), PartialEq.equals(&a.y, &a.y),
                            Eq.reflexive(i32, &a.x), Eq.reflexive(i32, &a.y));     // concrete law citation, rules.md B.3
}
```

- Struct: the conjunction of `equals(&a.f, &b.f)` over the fields in declaration order (`true` for no fields), short-circuiting as `&&` does. Tagged enum: `match (a, b)` over the borrowed operands with one arm per variant `(E.V(x0, ..), E.V(y0, ..)) => equals(x0, y0) && ...` (the bindings are `ref` to the payload) and a final `_ => false`; an enum with no payload variants never reaches here (plain enum, E506). Two values compare equal exactly when they have the same variant and equal payloads.
- `equals` takes both operands by borrow, `ref(T)` (`spec/generics.md` §4), so the expansion never moves a field and works for types with `own` and `Drop` fields. A derive never emits implementations for wrapped types (`ref(T)`, `[]T`,...): the prelude and library already give those.
- Laws are the three of `Eq` (`spec/generics.md` §4). The shown proof def is the first of three; `symmetric` and `transitive` are generated the same way.
- **Generated proofs.** For each law, `derive_eq` emits one **concrete proof def per type** (in the unit of `T`, named by the derive and bound with `by proof(other)`, `rules.md` §B.2), composed from the laws of the field types: C.3 unfolds `equals` field by field into the conjunction `equals(&a.f1, &b.f1) &&...`, and the proof cites each field's law at the field's concrete type (`Eq.reflexive` at `i32`: a law of `R` for `X` with an implementation `R(X)` is usable as a lemma, `rules.md` §B.3) and glues the cases with the conjunction lemmas `and_intro`, `and_elim_l` and `and_elim_r` of `std/induct` (§5.1 there). The proof of `symmetric` takes its hypothesis apart with `and_elim_l/r`, applies each field's `symmetric` and puts the result back with `and_intro`; `transitive` does the same with two hypotheses. A tagged enum adds a `match` on the operands, one case per variant, and an `absurd` for each pair of different variants. There is no new trusted mode and no parametric lemma over the fields (that would need higher-order quantification over field types, beyond). What the report says follows the assumption tracking of `rules.md` §C.6, not a rule of the derive:
  - **every field is a value type (C.5) whose law is proved:** the derived law is `proved` (a primitive field contributes its prelude entry, named in the assumption set, `rules.md` §B.9);
  - **a field whose law is only tested** (for example a hand-written implementation with `by test`): the derived law is `proved assuming: ... (tested)`, and `--require=proved` rejects it, which is correct;
  - **a field that needs a drop or is an owner** (`String`, `Vec(T)`, `own(T)`): C.5 excludes the proof, so the three laws stay `by test(sample(256))`;
  - **a generic declaration:** an abstract parameter counts as needing a drop (`language.md` §9.8), so the generic implementation states `by test(sample(256))`, run per instantiation (`rules.md` §B.5); a generic proof under `where Copy(A)` comes later;
  - `derive_partial_eq` has no laws and generates nothing.

### 5.2a `derive_ord`

```
pub comptime fn derive_ord(T: type) -> decl;
```

One call per protocol family (there is no attribute syntax): `derive_ord` writes `PartialOrd(T)` and `Ord(T)`, the way `derive_eq` writes `PartialEq(T)` and `Eq(T)`. `Eq(T)` must already be implemented (hand-written or by `derive_eq`), because `Ord` requires it (`protocol Ord(T: type) where PartialOrd(T), Eq(T)`): otherwise the derive fails with E505, with a hint to call `derive_eq` first. Field protocol: `PartialOrd(F)` and `Ord(F)` for every field type. The order is that of `spec/generics.md` §4: structs compare lexicographically, the first field pair with `!equals` deciding; enums by variant declaration order, then by payload; `le` is not defined through `lt` for floats (a type with float fields implements only `PartialOrd`, so `derive_ord` is E505 on it). The expansion also emits the law line `theorem lt_equals by...` of: `by proof` for value types (integers, `bool`, `char`, enums and structs of them, `rules.md` §C.5), and, for a type that needs a drop (which a proof cannot unfold, §C.5), `by test(sample(256))` or `by assume("derived")`, the latter with the reason recorded in the assumption set (`rules.md` §B.9, §C.6). The other laws of `Ord` (`irreflexive`, `transitive`, `le_total`) stay `by test(sample(256))` in v1: generated `Ord` proofs are.

### 5.3 `derive_hash`

```
pub comptime fn derive_hash(T: type) -> decl;
```

Writes `Hash(T)` (`std/hash`, streaming form of: `protocol Hash(T: type) where Eq(T) { fn hash(H: type, x: ref(T), h: mut(H)) where Hasher(H); theorem consistent(a: ref(T), b: ref(T)) ->...; }`). `Eq(T)` must already be implemented: the prerequisite is checked at the implementation (E505 otherwise). Field protocol: `Hash(F)` for every field type.

The operation has its own type parameter `H`, which a closure literal cannot declare (`rules.md` B.3), so the derive emits the implementation and one generated generic function that it binds (splices):

```
fn Point.derived_hash(H: type, x: ref(Point), h: mut(H)) where hashmod.Hasher(H) {
    hashmod.Hash.hash(H, &x.x, h);               // hashmod: std/hash, resolved at the definition site
    hashmod.Hash.hash(H, &x.y, h);
}
implement Hash(Point) {
    const hash = Point.derived_hash;
    theorem consistent by test(sample(256));
}
```

The writing order is normative and is the prefix-free encoding of `std/hash` (`hash.md` §Protocols, Encodings): the fields are written in declaration order, each by its own `Hash`, and nothing else is written for a struct (a struct with no fields writes no bytes). For a tagged or plain enum the **variant index** is written first, as a `u32` little-endian (declaration order from 0), then the payload elements of that variant in order. There is no `combine` and no per-type seed: the bytes go to whatever hasher the caller passes, and the key lives in that hasher (`Hasher.keyed`), so a derived `Hash` is as DoS-resistant as the hasher of the table (`SipHash13` for `Map`; `std/hash` and `std/map` own seeding). The one law of `Hash`, `consistent` (equal values write equal byte logs), holds by construction when every field's `Hash` is consistent with its `Eq` and the `Eq` is the derived one, and is `by test(sample(256))`: the Eq/Hash consistency property that `HashMap` relies on, `equals(a, b)` implies equal `ByteLog`s (`hash.md`), is not proved in v1, because the proof would need an induction over the byte-log encodings of every field type.

### 5.4 `derive_format`

```
pub comptime fn derive_format(T: type) -> decl;
```

Writes `Format(T)` (`std/fmt`: `fn fmt(self: &T, f: ^Formatter(_)) -> Result(void, FmtErr)`), no laws. Field protocol: `Format(F)` for every field type. The text is one fixed, debug-style layout, independent of `FmtKind`; each field is written with `f.put(&field)`, so the current spec (width, precision, `Debug` quoting of `str` and `char`) applies to the leaves.

```
implement Format(Point) {
    const fmt = (self: &Point, f: ^Formatter(_)) -> Result(void, FmtErr) => {
        f.write_str("Point { ")?;
        f.write_str("x: ")?; f.put(&self.x)?;  f.write_str(", ")?;
        f.write_str("y: ")?; f.put(&self.y)?;
        f.write_str(" }")?;
        return Ok();
    };
}
```

- Struct: `Name { f1: v1, f2: v2 }`; no fields: `Name {}`. `Name` is the declared name without arguments (`type_name` drops arguments for a generic declaration).
- Enum: a variant without payload prints `Enum.Variant`; with payload `Enum.Variant(v0, v1)`; the scrutinee is matched as a borrow, so payloads bind as `ref(_, T)` and are passed to `put` directly (`language.md` §4.3b).
- The first error from the sink is returned unchanged by `?` (`FmtErr`); nothing is written after it.

### 5.5 `derive_dyn`

```
pub comptime fn derive_dyn(T: type) -> decl;
```

Writes `IntoDyn(T)` and `FromDyn(T)`, both declared in `std/dyn` (`spec/dyn.md` §2.3, `dyn.md` §4), in the unit of `T` (place 2 of the orphan rule, `rules.md` §H.3), which is how a user type meets them (any other type is E505 at `Dyn.from`). It is E601 when `std/target.HAS_GC` is false, because `Dyn` is GC-backed (`language.md` §11.4, `spec/dyn.md` §2.2). Neither protocol has laws.

Encoding, normative (so that `into_dyn` and `from_dyn` are inverse and JSON text is predictable):
- A struct encodes as a `Map` with one entry per field, key `Str` = the field name, value = the encoded field.
- A variant without payload (of any enum) encodes as `Str` = the variant name.
- A variant with payload encodes as a `Map` with the entry `"tag"` = `Str` of the variant name and one entry per payload element with key `"0"`, `"1"`, ... = the encoded element.
- Field leaf encodings (by `kind_of` of the field type): `bool` as `Bool`; every integer type as `Int` through `as i64`, except that `u64`, `usize` and the unsigned `c_*` types of 64 bits use a **checked conversion**, `i64.checked_from(U, v)` (`language.md` §13.1), never a bare `as`: on `None` the generated `into_dyn` traps with a message that names the type, the field and the value, for example `derive_dyn: Point.n: value 18446744073709551615 exceeds i64`, formatted with `std/fmt` into a 256-byte stack buffer as `assert.fail_eq` does. There is no fallible `try_into_dyn` (`IntoDyn` has one operation): the docs tell users to convert untrusted `u64` values explicitly before `into_dyn`; `f32`/`f64` as `Float` through `as f64`; `str(a)` as `Str` through `Dyn.str_copy`; `Dyn` itself unchanged. Any other field type `F` uses `IntoDyn(F)` / `FromDyn(F)` (E505 when missing, for example `String`, `Option(T)`, `Vec(T)` until `std/dyn`, `std/str` and `std/vec` declare them).

```
implement IntoDyn(Point) {
    const into_dyn = (x: Point) -> Dyn => {
        var m = Dyn.map();
        m[Dyn.from("x")] = Dyn.from(x.x as i64);
        m[Dyn.from("y")] = Dyn.from(x.y as i64);
        return m;
    };
}
```

`from_dyn` is written with the checked accessors of `std/dyn` (`Dyn.at`, `try_as_i64`, `try_as_str`, ...), so it never traps: a `Dyn` of the wrong tag is `Err(DynErr { kind: WrongTag, field: name })`, a missing key `Err(DynErr { kind: MissingField, field: name })`, an `Int` outside the field's range (including a negative `Int` for a `u64`, as `FromDyn(u64)` of `std/dyn` does) `Err(DynErr { kind: OutOfRange, field: name })`, an unknown variant name `Err(DynErr { kind: UnknownVariant, field: enum_name })` (`DynErr` and `DynErrKind` are in `std/dyn`, `dyn.md` §3). Extra keys in a map are ignored. Both functions allocate (GC heap); `into_dyn` consumes `x` (by value, as the protocol says).

### 5.6 `derive_error`, `derive_errfrom`

```
pub comptime fn derive_error(T: type) -> decl;
pub comptime fn derive_errfrom(T: type) -> decl;
```

The attribute aliases are `derive.Error` and `derive.ErrFrom`. Both accept an
enum. `derive_error` writes `implement error.Error(T)` whose `message` returns a
payload's own `Error.message` for every single-payload variant whose payload
implements `error.Error`, and the string `T.Variant` otherwise. For every
single-payload variant `V(P)` whose payload type `P` is unique among the
single-payload variants and implements `error.Error(P)`, both derives also
write `implement ErrFrom(T, P)` converting `P` into `T.V(P)`. Two variants with
the same payload type skip the automatic `ErrFrom` (avoiding ambiguous
conversion) while still forwarding their `message`. Generic enums get a
generic implementation with `error.Error` bounds on the type parameters used by
forwarded payloads. Payloads that mention a type parameter are assumed to
implement `error.Error` through that bound; concrete payloads are checked with
`meta.implements(P, "error.Error")`. `derive_errfrom` writes only the conversion
implementations.
## 6. Errors

This module declares no error type; `DynErr` of `std/dyn` implements `Error` there. The derive functions report these diagnostics from `language.md` §15.2, always naming the derive, the type and the call site, and for generated code also the quote:

| Code | Raised when |
|---|---|
| E601 | `T` is not a struct or enum; a type whose laws cannot be sampled (§5.0); `derive_dyn` without a GC binding; any other failed compile-time call |
| E505 | a field type has no implementation of the derived protocol; `Eq`, `Hash` prerequisite not met |
| E506 | the implementation already exists (hand-written or derived), including a plain enum for `derive_eq` |
| E507 | the call is not in the unit that declares `T` |
| E200 | `T` is not declared before the call |
| E002 | the expansion of `derive_dyn` moves a non-`Copy` field out of its by-value operand (`derive_eq` no longer does: its operands are borrowed) |
| E500 | a derived law fails its `by test` run: the report carries the counterexample and input index (`rules.md` §B.2) |
| E604, E605 | a defect of this library (splice or quote of the wrong category); not caused by user code |
| E606 | the declaration of `T` depends on the output of the derive that reflects on it |

## 7. Safety

No `unsafe` and no `unsafe implement`. The expansions are safe code and are checked as such; the unsafe-hygiene rule means a derive cannot grant `unsafe` to, or require it of, the call site (`language.md` §3.5). A derived implementation is subject to the orphan rule and to coherence like any other (`rules.md` §H.2, §H.3), and is listed in the proof report with its law modes: the `Eq` laws of a qualifying type appear as `proved` or `proved assuming:...` with the assumption set of `rules.md` §C.6, every other derived law as `tested over sample(256)`. The generated proof defs are ordinary proof defs, checked by the same checker and re-checked by `judge`; they add nothing to the trusted base.

## 8. C lowering and platform

`std/derive` emits no run-time code of its own. The generated function literals lower as capture-free functions (static C functions with mangled names, `language.md` §6.8) bound by `const` to the protocol operations, so every call is a static, direct call (`rules.md` §H.4); there is no run-time type information, vtable or table of field names, except the `Str` keys that `derive_dyn` writes as string literals, and `Dyn` itself, which is already in the libcraft platform-binding tier (`language.md` §0.3, `spec/dyn.md` §5). `derive_hash` is pure 64-bit integer arithmetic and `derive_eq` is integer and bool logic, available on freestanding targets. `derive_format` needs only `std/fmt` (Tier 1). `derive_dyn` needs the GC binding.

## 9. Examples

```
use derive = include(std/derive.craft);
use dyn    = include(std/dyn.craft);
use json   = include(std/json.craft);
use map    = include(std/map.craft);

struct Point { x: i32, y: i32 }
derive.derive_eq(Point);        // PartialEq + Eq
derive.derive_hash(Point);      // Hash(Point): Eq(Point) is already implemented
derive.derive_format(Point);    // Format(Point)
derive.derive_dyn(Point);       // IntoDyn + FromDyn

enum Shape { Circle(f32), Rect(f32, f32), Empty }
derive.derive_partial_eq(Shape);   // f32 fields: PartialEq only

struct Pair(A: type, B: type) { first: A, second: B }
derive.derive_eq(Pair);         // implement(A, B) PartialEq(Pair(A, B)) where PartialEq(A), PartialEq(B), then Eq

fn main() -> i32 {
    var seen: map.Map(Point, bool) = map.Map(Point, bool).new();     // Point: Hash and Eq
    const d = dyn.Dyn.from(Point, Point { x: 1, y: 2 });              // Map {"x": 1, "y": 2}
    const text = json.stringify(d);                                   // {"x":1,"y":2}
    const back: Result(Point, dyn.DynErr) = dyn.FromDyn.from_dyn(d);          // Ok(Point { x: 1, y: 2 })
    return 0;
}
```

JSON is the composition of `std/json` with the derived conversion (there is no `derive_json`): `json.stringify(IntoDyn.into_dyn(p))` and `FromDyn.from_dyn(json.parse(bytes)?)`; a struct's JSON field order is the map order of `std/dyn`; `into_dyn` inserts the fields in declaration order.
