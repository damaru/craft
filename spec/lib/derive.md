# std/derive: generated satisfactions for Eq, Hash, Format and Dyn conversion

Date: 2026-12-05
Status: Candidate (proposal until the user approves it)
Tier: compile-time (`spec/stdlib.md` §5; runs in Step 3; the generated code is ordinary run-time code)
Anchor: none. Constrained by `language.md` §3.5 (quote, splice, hygiene, Q58), §9.9 and `rules.md` §B.5, §H.2, §H.3 (satisfactions, coherence, orphan rule), Q97 (generic satisfactions), Q99 (no templates), Q136 (compiler-provided `PartialEq`/`Eq` for plain enums)
Depends on: `std/meta` (`fields_of`, `variants_of`, `params_of`, `uses_param`, `type_name`), `std/target` (`HAS_GC`), and, through the code it generates, `std/hash` (`Hash`), `std/fmt` (`Format`, `Formatter`), `std/dyn` (`Dyn`, `IntoDyn`, `FromDyn`, `DynErr`, Q177), `std/induct` (the conjunction lemmas of the generated `Eq` proofs, Q178); prelude `PartialEq`, `Eq`
Replaces: hand-written `==`, hash and `printf`-style boilerplate; C X-macros over struct fields

## 1. Purpose and scope

SafeC has no attributes and no `impl` blocks; a type meets a requirement by an explicit `satisfy` (`language.md` §9.9). `std/derive` writes the routine `satisfy` for the structural requirements: each function is a `comptime fn` that reflects on one `struct` or `enum` with `std/meta` and returns the items of a `satisfy`, built with `quote` and `$name` splices (`language.md` §3.5). It is a syntax macro, not a generics mechanism (Q99): the expansion is checked and borrow-checked where it is spliced, like hand-written code, and the compiler never re-expands it at instantiation.

A derive is written as an item-level call, in the unit that declares the type, after the declaration:

```
struct Point { x: i32, y: i32 }
derive.derive_eq(Point);          // grammar.md §2.1: a call to a comptime fn that yields items
derive.derive_hash(Point);
```

It does not: derive `Copy`, `Zeroable`, `Send`, `Sync` or `Drop` (the compiler satisfies the first four, `rules.md` §G.4.0; `Drop` is hand-written), derive ordering requirements (L-derive-7), add run-time reflection (design rule 5; `derive_dyn` produces direct conversion code, not a type table), or provide JSON text conversion (it composes with `std/json`, §10).

## 2. Import

```
use derive = include(std/derive.sc);
```

After the import: `derive.derive_eq`, `derive.derive_partial_eq`, `derive.derive_ord`, `derive.derive_hash`, `derive.derive_format`, `derive.derive_dyn`. `FromDyn`, `DynErr` and `DynErrKind` are in `std/dyn` (Q177), not here. Generated code names the modules it needs (`std/fmt`, `std/hash`, `std/dyn`, `std/induct`) by the definition-site resolution of quotes (`language.md` §3.5, Hygiene): the user's unit need not import them for the expansion to resolve. To write the resulting names (a `Hash` bound in a `where` clause, `fmt.Formatter` in a hand-written `fmt`), the user imports them as usual.

## 3. Types

This module declares no type. `DynErr { kind: DynErrKind, field: str(static) }` and `DynErrKind` (`pragma(non_exhaustive)`, Q173) are declared in `std/dyn` next to `FromDyn` (`dyn.md` §3, Q177). The functions of §5 are compile-time functions with results of the syntax category `decl` (`language.md` §3.5).

## 4. Requirements

This module declares no requirement. `IntoDyn` and `FromDyn` are both declared in `std/dyn` (`dyn.md` §4, Q177); `FromDyn` is the inverse of `IntoDyn`, `from_dyn` never traps on a malformed `Dyn` (it returns `Err(DynErr)`), and neither has laws.

The satisfactions *generated* by the derives are listed in §5. A derive never writes a satisfaction for a requirement other than its own.

## 5. Functions and methods

### 5.0 Common rules of every derive

Every function of §5 takes `T: type`, the argument being the name of a `struct` or `enum` (a concrete type, or a generic declaration written without arguments, §5.5 of `std/meta`).

- **Where.** The call is legal only in the unit that declares `T`: the satisfactions it writes are for requirements that `std/derive` or the prelude, `std/hash`, `std/fmt`, `std/dyn` declare, so the only legal place is the unit of the head type of the first argument (`rules.md` §H.3). A call in any other unit is E507. It must come after the declaration (items expand in source order; before it, `T` is E200).
- **Which types.** `T` is a `struct` or an `enum` (plain or tagged). A `union`, a tuple, a primitive, a type alias to a foreign or primitive type, an opaque `extern "C"` type, or an abstract type parameter is an error (E601 naming the derive and the kind, from `std/meta`'s `kind_of`).
- **Once only.** A derive writes one family of satisfactions (several items: `derive_eq` writes `PartialEq` and `Eq`, `derive_ord` writes `PartialOrd` and `Ord`, §5.2a). If any satisfaction it would write already exists, hand-written or derived, the call is E506 (`rules.md` §H.2). In particular `derive_eq` and `derive_partial_eq` on a plain enum are E506: the compiler already provides `PartialEq` and `Eq` for plain enums (Q136). A derive may also require a satisfaction to exist first (`derive_ord` requires `Eq(T)`, E505 otherwise, §5.2a).
- **Field and payload requirements.** The expansion is ordinary code. A field or payload whose type does not satisfy the requirements of the family (for `derive_ord`, both `PartialOrd` and `Ord`) fails the expansion with E505 reported at the field, naming the quote and the call site (`language.md` §3.5, Checking). Nothing is silently skipped.
- **Generic declarations.** For a generic `struct` or `enum` named without arguments, `Pair`, the derive writes one generic satisfaction (per requirement of its family) over the declaration's parameters (`rules.md` §B.5, Q97): `satisfy(A: type, B: type) R(Pair(A, B)) where R(A), R(B) { ... }`, with the lifetime and `const` parameters passed through unchanged. Only a `type` parameter that some field or payload type mentions, at any depth, is constrained by the derived requirement: `meta.uses_param(F, P)` (`meta.md` §5.2) is asked for every field type `F` and parameter `P`, so a phantom parameter, or one used only behind `ptr`, gets no bound (Q178, L-derive-4). The satisfaction also carries the declaration's own `where` clause (Q156: the implied bounds are narrow, so they are restated). With arguments (`Pair(i32, bool)`) it writes a concrete satisfaction. Overlap with another satisfaction of the same requirement is E506.
- **Laws (Q178).** A derived satisfaction states a mode for every law of the requirement, never `by assume` (the one exception is `lt_equals` of `derive_ord`, which is `by proof` for value types and may be `by assume("derived")` for a type that needs a drop, §5.2a), because the default gate rejects `assumed` obligations (`rules.md` §G.4.5). The modes: **`by proof`** for the three `Eq` laws of `derive_eq` when the type qualifies (§5.2: generated concrete proof defs, no new trusted mode and no parametric lemma); **`by test(sample(256))`** (`rules.md` §B.2, Q92) for everything else: the `Eq` laws of a type that does not qualify, the laws of `derive_ord` (generated `Ord` proofs are group C item C25) and the `consistent` law of `derive_hash`. If a law's parameters cannot be generated by `sample` (a field of type `own`, `gc`, `ptr`, a float or a function value; `rules.md` §B.2, §C.5) the derive stops with E601 saying to write the satisfaction by hand with an explicit mode.
- **Safe code only.** Derived code contains no `unsafe`; the spliced tokens carry the safety context of the quote or of the call site, and no `unsafe` block is written (`language.md` §3.5, Q58).
- **Discriminants (Q200).** For an enum with written discriminants, `derive_eq` and `derive_hash` compare and hash the discriminant (equal values iff equal variants), `derive_ord` keeps declaration order (value order is `E as T`), and `derive_format` prints the variant name.
- **Determinism.** The expansion depends only on the declaration of `T`: fields and variants in declaration order. The same declaration gives the same code on every target.

### 5.1 The functions

All are `pub comptime fn derive_*(T: type) -> decl`. At item level the returned `decl` quote holds the items of the expansion, several items allowed (L-derive-1). Each runs when the call is expanded (Step 3, on demand), reads `T` with `std/meta`, and returns syntax; it has no run-time effect. The expansions below are normative in effect; the exact tokens are not (the shown form is for `struct Point { x: i32, y: i32 }`).

### 5.2 `derive_eq`, `derive_partial_eq`

```
pub comptime fn derive_eq(T: type) -> decl;
pub comptime fn derive_partial_eq(T: type) -> decl;
```

`derive_partial_eq` writes `PartialEq(T)`; `derive_eq` writes `PartialEq(T)` and `Eq(T)` (`derive_partial_eq` is **(new)**, for types with float fields, which satisfy `PartialEq` but never `Eq`, `spec/generics.md` §4). Field requirement: `PartialEq(F)` for every field type (`Eq(F)` for `derive_eq`: a float field makes `derive_eq` E505).

```
satisfy PartialEq(Point) {
    const equals = (a: ref(Point), b: ref(Point)) -> bool => { return PartialEq.equals(&a.x, &b.x) && PartialEq.equals(&a.y, &b.y); };
}
satisfy Eq(Point) {
    law reflexive by proof(Point_eq_reflexive);       // generated proof defs (Q178), below
    law symmetric by proof(Point_eq_symmetric);
    law transitive by proof(Point_eq_transitive);
}
comptime fn Point_eq_reflexive(a: ref(Point)) -> holds(PartialEq.equals(a, a)) {
    return induct.and_intro(PartialEq.equals(&a.x, &a.x), PartialEq.equals(&a.y, &a.y),
                            Eq.reflexive(i32, &a.x), Eq.reflexive(i32, &a.y));     // concrete law citation, rules.md B.3
}
```

- Struct: the conjunction of `equals(&a.f, &b.f)` over the fields in declaration order (`true` for no fields), short-circuiting as `&&` does. Tagged enum: `match (a, b)` over the borrowed operands with one arm per variant `(E.V(x0, ..), E.V(y0, ..)) => equals(x0, y0) && ...` (the bindings are `ref` to the payload) and a final `default => false`; an enum with no payload variants never reaches here (plain enum, E506). Two values compare equal exactly when they have the same variant and equal payloads.
- `equals` takes both operands by borrow, `ref(T)` (`spec/generics.md` §4, Q140), so the expansion never moves a field and works for types with `own` and `Drop` fields (L-derive-3). A derive never emits satisfactions for wrapped types (`ref(T)`, `[]T`, ...): the prelude and library already give those.
- Laws are the three of `Eq` (`spec/generics.md` §4). The shown proof def is the first of three; `symmetric` and `transitive` are generated the same way.
- **Generated proofs (Q178).** For each law, `derive_eq` emits one **concrete proof def per type** (in the unit of `T`, named by the derive and bound with `by proof(other)`, `rules.md` §B.2), composed from the laws of the field types: C.3 unfolds `equals` field by field into the conjunction `equals(&a.f1, &b.f1) && ...`, and the proof cites each field's law at the field's concrete type (`Eq.reflexive` at `i32`: a law of `R` for `X` with a satisfaction `R(X)` is usable as a lemma, `rules.md` §B.3) and glues the cases with the conjunction lemmas `and_intro`, `and_elim_l` and `and_elim_r` of `std/induct` (§5.1 there). The proof of `symmetric` takes its hypothesis apart with `and_elim_l/r`, applies each field's `symmetric` and puts the result back with `and_intro`; `transitive` does the same with two hypotheses. A tagged enum adds a `match` on the operands, one case per variant, and an `absurd` for each pair of different variants. There is no new trusted mode and no parametric lemma over the fields (that would need higher-order quantification over field types, beyond Q151). What the report says follows the assumption tracking of `rules.md` §C.6, not a rule of the derive:
  - **every field is a value type (C.5) whose law is proved:** the derived law is `proved` (a primitive field contributes its prelude entry, named in the assumption set, `rules.md` §B.9);
  - **a field whose law is only tested** (for example a hand-written satisfaction with `by test`): the derived law is `proved assuming: ... (tested)`, and `--require=proved` rejects it, which is correct;
  - **a field that needs a drop or is an owner** (`String`, `Vec(T)`, `own(T)`): C.5 excludes the proof, so the three laws stay `by test(sample(256))`;
  - **a generic declaration:** an abstract parameter counts as needing a drop (`language.md` §9.8), so the generic satisfaction states `by test(sample(256))`, run per instantiation (`rules.md` §B.5); a generic proof under `where Copy(A)` comes later;
  - `derive_partial_eq` has no laws and generates nothing.

### 5.2a `derive_ord` (Q152)

```
pub comptime fn derive_ord(T: type) -> decl;
```

One call per requirement family (there is no attribute syntax, L-derive-6): `derive_ord` writes `PartialOrd(T)` and `Ord(T)`, the way `derive_eq` writes `PartialEq(T)` and `Eq(T)`. `Eq(T)` must already be satisfied (hand-written or by `derive_eq`), because `Ord` requires it (`requirement Ord(T: type) where PartialOrd(T), Eq(T)`, Q140): otherwise the derive fails with E505, with a hint to call `derive_eq` first. Field requirement: `PartialOrd(F)` and `Ord(F)` for every field type. The order is that of `spec/generics.md` §4: structs compare lexicographically, the first field pair with `!equals` deciding; enums by variant declaration order, then by payload; `le` is not defined through `lt` for floats (a type with float fields satisfies only `PartialOrd`, so `derive_ord` is E505 on it). The expansion also emits the law line `law lt_equals by ...` of Q140: `by proof` for value types (integers, `bool`, `char`, enums and structs of them, `rules.md` §C.5), and, for a type that needs a drop (which a proof cannot unfold, §C.5), `by test(sample(256))` or `by assume("derived")`, the latter with the reason recorded in the assumption set (`rules.md` §B.9, §C.6). The other laws of `Ord` (`irreflexive`, `transitive`, `le_total`) stay `by test(sample(256))` in v1 (Q178): generated `Ord` proofs are group C item C25.

### 5.3 `derive_hash`

```
pub comptime fn derive_hash(T: type) -> decl;
```

Writes `Hash(T)` (`std/hash`, streaming form of Q175: `requirement Hash(T: type) where Eq(T) { fn hash(H: type, x: ref(T), h: mut(H)) where Hasher(H); law consistent(a: ref(T), b: ref(T)) -> ...; }`). `Eq(T)` must already be satisfied: the prerequisite is checked at the satisfaction (E505 otherwise). Field requirement: `Hash(F)` for every field type.

The operation has its own type parameter `H`, which a closure literal cannot declare (`rules.md` B.3), so the derive emits the satisfaction and one generated generic function that it binds (Q152 splices):

```
fn Point.derived_hash(H: type, x: ref(Point), h: mut(H)) where hashmod.Hasher(H) {
    hashmod.Hash.hash(H, &x.x, h);               // hashmod: std/hash, resolved at the definition site
    hashmod.Hash.hash(H, &x.y, h);
}
satisfy Hash(Point) {
    const hash = Point.derived_hash;
    law consistent by test(sample(256));
}
```

The writing order is normative and is the prefix-free encoding of `std/hash` (`hash.md` §Requirements, Encodings): the fields are written in declaration order, each by its own `Hash`, and nothing else is written for a struct (a struct with no fields writes no bytes). For a tagged or plain enum the **variant index** is written first, as a `u32` little-endian (declaration order from 0), then the payload elements of that variant in order. There is no `combine` and no per-type seed: the bytes go to whatever hasher the caller passes, and the key lives in that hasher (`Hasher.keyed`), so a derived `Hash` is as DoS-resistant as the hasher of the table (`SipHash13` for `Map`; `std/hash` and `std/map` own seeding, L-hash-3). The one law of `Hash`, `consistent` (equal values write equal byte logs), holds by construction when every field's `Hash` is consistent with its `Eq` and the `Eq` is the derived one, and is `by test(sample(256))` (Q178): the Eq/Hash consistency property that `HashMap` relies on, `equals(a, b)` implies equal `ByteLog`s (`hash.md`), is not proved in v1, because the proof would need an induction over the byte-log encodings of every field type.

### 5.4 `derive_format`

```
pub comptime fn derive_format(T: type) -> decl;
```

Writes `Format(T)` (`std/fmt`: `fn fmt(self: &T, f: ^Formatter(_)) -> Result(void, FmtErr)`), no laws. Field requirement: `Format(F)` for every field type. The text is one fixed, debug-style layout, independent of `FmtKind`; each field is written with `f.put(&field)`, so the current spec (width, precision, `Debug` quoting of `str` and `char`) applies to the leaves.

```
satisfy Format(Point) {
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

Writes `IntoDyn(T)` and `FromDyn(T)`, both declared in `std/dyn` (`spec/dyn.md` §2.3, `dyn.md` §4, Q177), in the unit of `T` (place 2 of the orphan rule, `rules.md` §H.3), which is how a user type meets them (any other type is E505 at `Dyn.from`). It is E601 when `std/target.HAS_GC` is false, because `Dyn` is GC-backed (`language.md` §11.4, `spec/dyn.md` §2.2). Neither requirement has laws.

Encoding, normative (so that `into_dyn` and `from_dyn` are inverse and JSON text is predictable):
- A struct encodes as a `Map` with one entry per field, key `Str` = the field name, value = the encoded field.
- A variant without payload (of any enum) encodes as `Str` = the variant name.
- A variant with payload encodes as a `Map` with the entry `"tag"` = `Str` of the variant name and one entry per payload element with key `"0"`, `"1"`, ... = the encoded element.
- Field leaf encodings (by `kind_of` of the field type): `bool` as `Bool`; every integer type as `Int` through `as i64`, except that `u64`, `usize` and the unsigned `c_*` types of 64 bits use a **checked conversion**, `i64.checked_from(U, v)` (`language.md` §13.1, Q179), never a bare `as`: on `None` the generated `into_dyn` traps (Q160) with a message that names the type, the field and the value, for example `derive_dyn: Point.n: value 18446744073709551615 exceeds i64`, formatted with `std/fmt` into a 256-byte stack buffer as `assert.fail_eq` does (Q177, L-derive-8). There is no fallible `try_into_dyn` (`IntoDyn` has one operation): the docs tell users to convert untrusted `u64` values explicitly before `into_dyn`; `f32`/`f64` as `Float` through `as f64`; `str(a)` as `Str` through `Dyn.str_copy`; `Dyn` itself unchanged. Any other field type `F` uses `IntoDyn(F)` / `FromDyn(F)` (E505 when missing, for example `String`, `Option(T)`, `Vec(T)` until `std/dyn`, `std/str` and `std/vec` declare them).

```
satisfy IntoDyn(Point) {
    const into_dyn = (x: Point) -> Dyn => {
        var m = Dyn.map();
        m[Dyn.from("x")] = Dyn.from(x.x as i64);
        m[Dyn.from("y")] = Dyn.from(x.y as i64);
        return m;
    };
}
```

`from_dyn` is written with the checked accessors of `std/dyn` (`Dyn.at`, `try_as_i64`, `try_as_str`, ...), so it never traps: a `Dyn` of the wrong tag is `Err(DynErr { kind: WrongTag, field: name })`, a missing key `Err(DynErr { kind: MissingField, field: name })`, an `Int` outside the field's range (including a negative `Int` for a `u64`, as `FromDyn(u64)` of `std/dyn` does) `Err(DynErr { kind: OutOfRange, field: name })`, an unknown variant name `Err(DynErr { kind: UnknownVariant, field: enum_name })` (`DynErr` and `DynErrKind` are in `std/dyn`, `dyn.md` §3). Extra keys in a map are ignored. Both functions allocate (GC heap); `into_dyn` consumes `x` (by value, as the requirement says).

## 6. Errors

This module declares no error type; `DynErr` of `std/dyn` (Q177) satisfies `Error` there. The derive functions report these diagnostics from `language.md` §15.2, always naming the derive, the type and the call site, and for generated code also the quote:

| Code | Raised when |
|---|---|
| E601 | `T` is not a struct or enum; a type whose laws cannot be sampled (§5.0); `derive_dyn` without a GC binding; any other failed compile-time call |
| E505 | a field type has no satisfaction of the derived requirement; `Eq`, `Hash` prerequisite not met |
| E506 | the satisfaction already exists (hand-written or derived), including a plain enum for `derive_eq` |
| E507 | the call is not in the unit that declares `T` |
| E200 | `T` is not declared before the call |
| E002 | the expansion of `derive_dyn` moves a non-`Copy` field out of its by-value operand (`derive_eq` no longer does: its operands are borrowed, Q140) |
| E500 | a derived law fails its `by test` run: the report carries the counterexample and input index (`rules.md` §B.2) |
| E604, E605 | a defect of this library (splice or quote of the wrong category); not caused by user code |
| E606 | the declaration of `T` depends on the output of the derive that reflects on it |

## 7. Safety

No `unsafe` and no `unsafe satisfy`. The expansions are safe code and are checked as such; the unsafe-hygiene rule means a derive cannot grant `unsafe` to, or require it of, the call site (`language.md` §3.5, Q58). A derived satisfaction is subject to the orphan rule and to coherence like any other (`rules.md` §H.2, §H.3), and is listed in the proof report with its law modes (Q178): the `Eq` laws of a qualifying type appear as `proved` or `proved assuming: ...` with the assumption set of `rules.md` §C.6, every other derived law as `tested over sample(256)`. The generated proof defs are ordinary proof defs, checked by the same checker and re-checked by `judge`; they add nothing to the trusted base.

## 8. C lowering and platform

`std/derive` emits no run-time code of its own. The generated function literals lower as capture-free functions (static C functions with mangled names, `language.md` §6.8, Q71) bound by `const` to the requirement operations, so every call is a static, direct call (`rules.md` §H.4); there is no run-time type information, vtable or table of field names, except the `Str` keys that `derive_dyn` writes as string literals, and `Dyn` itself, which is already in the libsafec platform-binding tier (`language.md` §0.3, `spec/dyn.md` §5). `derive_hash` is pure 64-bit integer arithmetic and `derive_eq` is integer and bool logic, available on freestanding targets. `derive_format` needs only `std/fmt` (Tier 1). `derive_dyn` needs the GC binding.

## 9. Examples

```
use derive = include(std/derive.sc);
use dyn    = include(std/dyn.sc);
use json   = include(std/json.sc);
use map    = include(std/map.sc);

struct Point { x: i32, y: i32 }
derive.derive_eq(Point);        // PartialEq + Eq
derive.derive_hash(Point);      // Hash(Point): Eq(Point) is already satisfied
derive.derive_format(Point);    // Format(Point)
derive.derive_dyn(Point);       // IntoDyn + FromDyn

enum Shape { Circle(f32), Rect(f32, f32), Empty }
derive.derive_partial_eq(Shape);   // f32 fields: PartialEq only

struct Pair(A: type, B: type) { first: A, second: B }
derive.derive_eq(Pair);         // satisfy(A, B) PartialEq(Pair(A, B)) where PartialEq(A), PartialEq(B), then Eq

fn main() -> i32 {
    var seen: map.Map(Point, bool) = map.Map(Point, bool).new();     // Point: Hash and Eq
    const d = dyn.Dyn.from(Point, Point { x: 1, y: 2 });              // Map {"x": 1, "y": 2}
    const text = json.stringify(d);                                   // {"x":1,"y":2}
    const back: Result(Point, dyn.DynErr) = dyn.FromDyn.from_dyn(d);          // Ok(Point { x: 1, y: 2 })
    return 0;
}
```

JSON is the composition of `std/json` with the derived conversion (there is no `derive_json`, Q177): `json.stringify(IntoDyn.into_dyn(p))` and `FromDyn.from_dyn(json.parse(bytes)?)`; a struct's JSON field order is the map order of `std/dyn`; `into_dyn` inserts the fields in declaration order.

## 10. Open questions

- **L-derive-1: several items from one `comptime fn`.** **Resolved (Q152):** a `decl` quote may hold any number of items and an item-level `comptime fn` call expands to all of them in order (`language.md` §3.5, `grammar.md` §2.1); names written literally in the quote are hygienic, so a derive adds no nameable item (satisfactions are unnamed).
- **L-derive-2: laws `by test`, not `by proof`.** **Resolved (Q178):** `derive_eq` generates concrete per-type proof defs from the field laws for qualifying types (§5.2), status by `rules.md` §C.6; owner, drop and generic types, `derive_ord` (C25) and the `Hash` consistency law stay `by test(sample(256))`.
- **L-derive-3: by-value `equals` and non-`Copy` types.** **Resolved (Q140):** `PartialEq.equals` takes `ref(T)` operands and `==` lowers to `equals(&a, &b)`; a derived `equals` compares field by field with `equals(&a.f, &b.f)` and never consumes an owner field.
- **L-derive-4: constraints on generic declarations.** **Resolved (Q178):** only the parameters a field type mentions at any depth are constrained, found with the new `meta.uses_param(T, P)` (`meta.md` §5.2), plus the type's own `where` clause (§5.0).
- **L-derive-5: assumptions about sibling modules.** **Resolved (Q177):** `FromDyn`, `DynErr` and `DynErrKind` live in `std/dyn` next to `IntoDyn` (`dyn.md` §3, §4); `derive_hash` writes bytes into a hasher (Q175, no `combine`); `derive_format` uses only `Format.fmt`, `Formatter.write_str` and `Formatter.put`, and `derive_dyn` the `Dyn` API of `dyn.md` (`Dyn.map`, index assignment, `at`, `try_as_*`, `str_copy`).
- **L-derive-6: the call form.** **Resolved (Q152):** one call per derive family, no attribute syntax: `derive_eq(T)` emits `PartialEq` and `Eq`, `derive_ord(T)` emits `PartialOrd` and `Ord` and requires `Eq(T)` already satisfied (E505 with a hint), as §5.2a states.
- **L-derive-7: further derives.** **Resolved (Q178; `derive_ord` by Q152):** `derive_ord` is specified (§5.2a). There is no `Clone` and no `Default` requirement in v1 (`clone` is an inherent method, `Zeroable` covers zero defaults), so nothing to derive: a `Clone`/`Default` requirement is group C item C27. `Copy`, `Zeroable`, `Send`, `Sync` cannot be user-satisfied and are never derivable (`rules.md` §G.4.0).
- **L-derive-8: integer mapping to `Int`.** **Resolved (Q177):** `Int` is `i64`; `derive_dyn` converts `u64`/`usize` fields with a checked conversion and traps (Q160, naming type, field and value) on overflow; no `try_into_dyn`; `FromDyn(u64)` returns `OutOfRange` on a negative `Int` (§5.5).
- **L-derive-9: no `derive_json`.** **Resolved (Q177):** no separate derive; `json.md` shows the two-line pattern of `derive_dyn` plus `json.parse`/`json.stringify`.
- **L-derive-10: splicing sequences of tokens (language gap).** **Resolved (Q152):** `$xs` with `xs: []token` in a sequence position (generic parameters, `where` constraints, type arguments, call arguments, literal elements, `match` arms, items, statements) stands for zero or more elements, each parsed in the position's category (E605 naming the element index on a mismatch); an empty splice drops a group the grammar requires non-empty (the generic parameter group, the `where` clause with its keyword, the type-argument list of an applied type); `meta.join` is rejected (`language.md` §3.5). The generic case of §5.0 is implementable.
