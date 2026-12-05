# std/derive: generated satisfactions for Eq, Hash, Format and Dyn conversion

Date: 2026-12-05
Status: Candidate (proposal until the user approves it)
Tier: compile-time (`spec/stdlib.md` §5; runs in Step 3; the generated code is ordinary run-time code)
Anchor: none. Constrained by `language.md` §3.5 (quote, splice, hygiene, Q58), §9.9 and `rules.md` §B.5, §H.2, §H.3 (satisfactions, coherence, orphan rule), Q97 (generic satisfactions), Q99 (no templates), Q136 (compiler-provided `PartialEq`/`Eq` for plain enums)
Depends on: `std/meta` (`fields_of`, `variants_of`, `params_of`, `type_name`), `std/target` (`HAS_GC`), and, through the code it generates, `std/hash` (`Hash`), `std/fmt` (`Format`, `Formatter`), `std/dyn` (`Dyn`, `IntoDyn`), `std/error` (`Error`); prelude `PartialEq`, `Eq`
Replaces: hand-written `==`, hash and `printf`-style boilerplate; C X-macros over struct fields

## 1. Purpose and scope

SafeC has no attributes and no `impl` blocks; a type meets a requirement by an explicit `satisfy` (`language.md` §9.9). `std/derive` writes the routine `satisfy` for the structural requirements: each function is a `fn @` that reflects on one `struct` or `enum` with `std/meta` and returns the items of a `satisfy`, built with `quote` and `$name` splices (`language.md` §3.5). It is a syntax macro, not a generics mechanism (Q99): the expansion is checked and borrow-checked where it is spliced, like hand-written code, and the compiler never re-expands it at instantiation.

A derive is written as an item-level call, in the unit that declares the type, after the declaration:

```
struct Point { x: i32, y: i32 }
derive.derive_eq(Point);          // grammar.md §2.1: a call to a fn @ that yields items
derive.derive_hash(Point);
```

It does not: derive `Copy`, `Zeroable`, `Send`, `Sync` or `Drop` (the compiler satisfies the first four, `rules.md` §G.4.0; `Drop` is hand-written), derive ordering requirements (L-derive-7), add run-time reflection (design rule 5; `derive_dyn` produces direct conversion code, not a type table), or provide JSON text conversion (it composes with `std/json`, §10).

## 2. Import

```
use derive = include(std/derive.sc);
```

After the import: `derive.derive_eq`, `derive.derive_partial_eq`, `derive.derive_ord`, `derive.derive_hash`, `derive.derive_format`, `derive.derive_dyn`, the requirement `derive.FromDyn` and the type `derive.DynErr`. Generated code names the modules it needs (`std/fmt`, `std/hash`, `std/dyn`) by the definition-site resolution of quotes (`language.md` §3.5, Hygiene): the user's unit need not import them for the expansion to resolve. To write the resulting names (a `Hash` bound in a `where` clause, `fmt.Formatter` in a hand-written `fmt`), the user imports them as usual.

## 3. Types

```
pub enum DynErr {
    WrongTag(str(static)),        // the Dyn has the wrong tag; payload: the field or type name
    MissingField(str(static)),    // a map has no entry for the field
    OutOfRange(str(static)),      // an Int does not fit the field's integer type
    UnknownVariant(str(static)),  // a Str or "tag" entry names no variant; payload: the enum name
}
```

`DynErr`: a tagged enum with `str(static)` payloads. `Copy`, `Send`, `Sync`, not `Zeroable` (no payload-free zero variant), no `Drop`, not an owner, not GC-carrying. C layout: tag plus a union of `str` payloads (`language.md` §4.3b). It is the error type of `FromDyn`.

No other type is declared. The functions of §5 are compile-time functions with results of the syntax category `decl` (`language.md` §3.5).

## 4. Requirements

```
pub requirement FromDyn(T: type) { fn from_dyn(d: Dyn) -> Result(T, DynErr); }
satisfy Error(DynErr) { const message = DynErr.message; }
```

`FromDyn` is the inverse of `IntoDyn` (`std/dyn`): `from_dyn` reads a `Dyn` into a `T`, never traps on a malformed `Dyn` (it returns `Err`), and has no laws. It is declared here because `std/dyn` declares only `IntoDyn` (L-derive-5). `DynErr.message` returns a fixed `str(static)` per variant (`"wrong Dyn tag"`, `"missing field"`, `"integer out of range"`, `"unknown variant"`), accepted as `str(a)` (`spec/errors.md` §3).

The satisfactions *generated* by the derives are listed in §5. A derive never writes a satisfaction for a requirement other than its own.

## 5. Functions and methods

### 5.0 Common rules of every derive

Every function of §5 takes `T: type`, the argument being the name of a `struct` or `enum` (a concrete type, or a generic declaration written without arguments, §5.5 of `std/meta`).

- **Where.** The call is legal only in the unit that declares `T`: the satisfactions it writes are for requirements that `std/derive` or the prelude, `std/hash`, `std/fmt`, `std/dyn` declare, so the only legal place is the unit of the head type of the first argument (`rules.md` §H.3). A call in any other unit is E507. It must come after the declaration (items expand in source order; before it, `T` is E200).
- **Which types.** `T` is a `struct` or an `enum` (plain or tagged). A `union`, a tuple, a primitive, a type alias to a foreign or primitive type, an opaque `extern "C"` type, or an abstract type parameter is an error (E601 naming the derive and the kind, from `std/meta`'s `kind_of`).
- **Once only.** A derive writes one family of satisfactions (several items: `derive_eq` writes `PartialEq` and `Eq`, `derive_ord` writes `PartialOrd` and `Ord`, §5.2a). If any satisfaction it would write already exists, hand-written or derived, the call is E506 (`rules.md` §H.2). In particular `derive_eq` and `derive_partial_eq` on a plain enum are E506: the compiler already provides `PartialEq` and `Eq` for plain enums (Q136). A derive may also require a satisfaction to exist first (`derive_ord` requires `Eq(T)`, E505 otherwise, §5.2a).
- **Field and payload requirements.** The expansion is ordinary code. A field or payload whose type does not satisfy the requirements of the family (for `derive_ord`, both `PartialOrd` and `Ord`) fails the expansion with E505 reported at the field, naming the quote and the call site (`language.md` §3.5, Checking). Nothing is silently skipped.
- **Generic declarations.** For a generic `struct` or `enum` named without arguments, `Pair`, the derive writes one generic satisfaction (per requirement of its family) over the declaration's parameters (`rules.md` §B.5, Q97): `satisfy(A: type, B: type) R(Pair(A, B)) where R(A), R(B) { ... }`, with the lifetime and `const` parameters passed through unchanged. Every `type` parameter is constrained by the derived requirement, whether or not a field uses it (L-derive-4). With arguments (`Pair(i32, bool)`) it writes a concrete satisfaction. Overlap with another satisfaction of the same requirement is E506.
- **Laws.** A derived satisfaction states a mode for every law of the requirement. The mode is `by test(sample(256))` (`rules.md` §B.2, Q92): never `by assume` (the one exception is `lt_equals` of `derive_ord`, which is `by proof` for value types and may be `by assume("derived")` for a type that needs a drop, §5.2a), because the default gate rejects `assumed` obligations (`rules.md` §G.4.5), and no proof is generated (L-derive-2). If a law's parameters cannot be generated by `sample` (a field of type `own`, `gc`, `ptr`, a float or a function value; `rules.md` §B.2, §C.5) the derive stops with E601 saying to write the satisfaction by hand with an explicit mode.
- **Safe code only.** Derived code contains no `unsafe`; the spliced tokens carry the safety context of the quote or of the call site, and no `unsafe` block is written (`language.md` §3.5, Q58).
- **Determinism.** The expansion depends only on the declaration of `T`: fields and variants in declaration order. The same declaration gives the same code on every target.

### 5.1 The functions

All are `pub fn @derive_*(T: type) -> decl`. At item level the returned `decl` quote holds the items of the expansion, several items allowed (L-derive-1). Each runs when the call is expanded (Step 3, on demand), reads `T` with `std/meta`, and returns syntax; it has no run-time effect. The expansions below are normative in effect; the exact tokens are not (the shown form is for `struct Point { x: i32, y: i32 }`).

### 5.2 `derive_eq`, `derive_partial_eq`

```
pub fn @derive_eq(T: type) -> decl;
pub fn @derive_partial_eq(T: type) -> decl;
```

`derive_partial_eq` writes `PartialEq(T)`; `derive_eq` writes `PartialEq(T)` and `Eq(T)` (`derive_partial_eq` is **(new)**, for types with float fields, which satisfy `PartialEq` but never `Eq`, `spec/generics.md` §4). Field requirement: `PartialEq(F)` for every field type (`Eq(F)` for `derive_eq`: a float field makes `derive_eq` E505).

```
satisfy PartialEq(Point) {
    const equals = (a: ref(Point), b: ref(Point)) -> bool => { return PartialEq.equals(&a.x, &b.x) && PartialEq.equals(&a.y, &b.y); };
}
satisfy Eq(Point) {
    law reflexive by test(sample(256));
    law symmetric by test(sample(256));
    law transitive by test(sample(256));
}
```

- Struct: the conjunction of `equals(&a.f, &b.f)` over the fields in declaration order (`true` for no fields), short-circuiting as `&&` does. Tagged enum: `match (a, b)` over the borrowed operands with one arm per variant `(E.V(x0, ..), E.V(y0, ..)) => equals(x0, y0) && ...` (the bindings are `ref` to the payload) and a final `default => false`; an enum with no payload variants never reaches here (plain enum, E506). Two values compare equal exactly when they have the same variant and equal payloads.
- `equals` takes both operands by borrow, `ref(T)` (`spec/generics.md` §4, Q140), so the expansion never moves a field and works for types with `own` and `Drop` fields (L-derive-3). A derive never emits satisfactions for wrapped types (`ref(T)`, `[]T`, ...): the prelude and library already give those.
- Laws are the three of `Eq` (`spec/generics.md` §4).

### 5.2a `derive_ord` (Q152)

```
pub fn @derive_ord(T: type) -> decl;
```

One call per requirement family (there is no attribute syntax, L-derive-6): `derive_ord` writes `PartialOrd(T)` and `Ord(T)`, the way `derive_eq` writes `PartialEq(T)` and `Eq(T)`. `Eq(T)` must already be satisfied (hand-written or by `derive_eq`), because `Ord` requires it (`requirement Ord(T: type) where PartialOrd(T), Eq(T)`, Q140): otherwise the derive fails with E505, with a hint to call `derive_eq` first. Field requirement: `PartialOrd(F)` and `Ord(F)` for every field type. The order is that of `spec/generics.md` §4: structs compare lexicographically, the first field pair with `!equals` deciding; enums by variant declaration order, then by payload; `le` is not defined through `lt` for floats (a type with float fields satisfies only `PartialOrd`, so `derive_ord` is E505 on it). The expansion also emits the law line `law lt_equals by ...` of Q140: `by proof` for value types (integers, `bool`, `char`, enums and structs of them, `rules.md` §C.5), and, for a type that needs a drop (which a proof cannot unfold, §C.5), `by test(sample(256))` or `by assume("derived")`, the latter with the reason recorded in the assumption set (`rules.md` §B.9, §C.6).

### 5.3 `derive_hash`

```
pub fn @derive_hash(T: type) -> decl;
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

The writing order is normative and is the prefix-free encoding of `std/hash` (`hash.md` §Requirements, Encodings): the fields are written in declaration order, each by its own `Hash`, and nothing else is written for a struct (a struct with no fields writes no bytes). For a tagged or plain enum the **variant index** is written first, as a `u32` little-endian (declaration order from 0), then the payload elements of that variant in order. There is no `combine` and no per-type seed: the bytes go to whatever hasher the caller passes, and the key lives in that hasher (`Hasher.keyed`), so a derived `Hash` is as DoS-resistant as the hasher of the table (`SipHash13` for `Map`; `std/hash` and `std/map` own seeding, L-hash-3). The one law of `Hash`, `consistent` (equal values write equal byte logs), holds by construction when every field's `Hash` is consistent with its `Eq` and the `Eq` is the derived one, and is `by test(sample(256))` like the other derived laws.

### 5.4 `derive_format`

```
pub fn @derive_format(T: type) -> decl;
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
pub fn @derive_dyn(T: type) -> decl;
```

Writes `IntoDyn(T)` (`std/dyn`, `dyn.md` §2.3) and `FromDyn(T)` (§4). It is E601 when `std/target.HAS_GC` is false, because `Dyn` is GC-backed (`language.md` §11.4, `spec/dyn.md` §2.2). Neither requirement has laws.

Encoding, normative (so that `into_dyn` and `from_dyn` are inverse and JSON text is predictable):
- A struct encodes as a `Map` with one entry per field, key `Str` = the field name, value = the encoded field.
- A variant without payload (of any enum) encodes as `Str` = the variant name.
- A variant with payload encodes as a `Map` with the entry `"tag"` = `Str` of the variant name and one entry per payload element with key `"0"`, `"1"`, ... = the encoded element.
- Field leaf encodings (by `kind_of` of the field type): `bool` as `Bool`; every integer type as `Int` through `as i64`, except that `u64`, `usize` and the unsigned `c_*` types of 64 bits trap with `trap("derive_dyn: value exceeds i64")` above `i64` maximum (L-derive-8); `f32`/`f64` as `Float` through `as f64`; `str(a)` as `Str` through `Dyn.str_copy`; `Dyn` itself unchanged. Any other field type `F` uses `IntoDyn(F)` / `FromDyn(F)` (E505 when missing, for example `String`, `Option(T)`, `Vec(T)` until `std/dyn`, `std/str` and `std/vec` declare them).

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

`from_dyn` is written with the checked accessors of `std/dyn` (`Dyn.at`, `try_as_i64`, `try_as_str`, ...), so it never traps: a `Dyn` of the wrong tag is `Err(DynErr.WrongTag(name))`, a missing key `Err(MissingField(name))`, an `Int` outside the field's range `Err(OutOfRange(name))`, an unknown variant name `Err(UnknownVariant(enum_name))`. Extra keys in a map are ignored. Both functions allocate (GC heap); `into_dyn` consumes `x` (by value, as the requirement says).

## 6. Errors

`DynErr` (§3) is the only error type; it satisfies `Error`. The derive functions report these diagnostics from `language.md` §15.2, always naming the derive, the type and the call site, and for generated code also the quote:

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

No `unsafe` and no `unsafe satisfy`. The expansions are safe code and are checked as such; the unsafe-hygiene rule means a derive cannot grant `unsafe` to, or require it of, the call site (`language.md` §3.5, Q58). A derived satisfaction is subject to the orphan rule and to coherence like any other (`rules.md` §H.2, §H.3), and is listed in the proof report with its law modes: derived laws appear as `tested over sample(256)`, never as `proved`.

## 8. C lowering and platform

`std/derive` emits no run-time code of its own. The generated function literals lower as capture-free functions (static C functions with mangled names, `language.md` §6.8, Q71) bound by `const` to the requirement operations, so every call is a static, direct call (`rules.md` §H.4); there is no run-time type information, vtable or table of field names, except the `Str` keys that `derive_dyn` writes as string literals, and `Dyn` itself, which is already in the libsafec platform-binding tier (`language.md` §0.3, `spec/dyn.md` §5). `derive_hash` is pure 64-bit integer arithmetic and `derive_eq` is integer and bool logic, available on freestanding targets. `derive_format` needs only `std/fmt` (Tier 1). `derive_dyn` needs the GC binding and so a hosted-class target.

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
    const back: Result(Point, derive.DynErr) = derive.FromDyn.from_dyn(d);   // Ok(Point { x: 1, y: 2 })
    return 0;
}
```

JSON is the composition of `std/json` with the derived conversion: `json.stringify(IntoDyn.into_dyn(p))` and `FromDyn.from_dyn(json.parse(bytes)?)`; a struct's JSON field order is the map order of `std/dyn`; `into_dyn` inserts the fields in declaration order.

## 10. Open questions

- **L-derive-1: several items from one `fn @`.** **Resolved (Q152):** a `decl` quote may hold any number of items and an item-level `fn @` call expands to all of them in order (`language.md` §3.5, `grammar.md` §2.1); names written literally in the quote are hygienic, so a derive adds no nameable item (satisfactions are unnamed).
- **L-derive-2: laws `by test`, not `by proof`.** The derived `Eq` and `Hash` laws are tested over `sample(256)`, so `--require=proved` rejects a program that derives them, and a transitivity law with random inputs rarely finds a counterexample. Generating proof defs needs lemma calls of the field laws and boolean case splits that the proof language has no automation for (`rules.md` §C.2). Options: (a) `by test` as here; (b) a larger or per-law domain (`all()` for small types); (c) generate proofs for structs of integer fields. Recommendation: (a) now, (c) later as a library pattern in `std/induct`.
- **L-derive-3: by-value `equals` and non-`Copy` types.** **Resolved (Q140):** `PartialEq.equals` takes `ref(T)` operands and `==` lowers to `equals(&a, &b)`; a derived `equals` compares field by field with `equals(&a.f, &b.f)` and never consumes an owner field.
- **L-derive-4: constraints on generic declarations.** Constraining every `type` parameter is conservative (a phantom parameter gets a needless `where R(P)`), and a parameter used only behind `ref` or `ptr` may not need it. Options: constrain only parameters that occur in some field type (needs a `uses_param` query in `std/meta`); or the current rule. Recommendation: add `uses_param(ty, p)` to `std/meta` and constrain exactly the used parameters.
- **L-derive-5: assumptions about sibling modules.** (i) `FromDyn` is declared here because `std/dyn` has none; it belongs in `std/dyn` next to `IntoDyn` (a satisfaction is in the head type's unit either way). (ii) `derive_hash` relies on `Hash` with its single law `consistent` and on `combine(seed, h)` of `std/hash` (`hash.md`); a change there changes derived hash values. (iii) `derive_format` uses only `Format.fmt`, `Formatter.write_str` and `Formatter.put` of `std/fmt` (`fmt.md`), and `derive_dyn` the `Dyn` API of `lib/dyn.md` (`Dyn.map`, `set`/index assignment, `at`, `try_as_*`, `str_copy`). `hash.md` says "`derive Hash` combines fields with `combine`", matching §5.3. Recommendation: move `FromDyn` and `DynErr` into `std/dyn` when it is next revised.
- **L-derive-6: the call form.** **Resolved (Q152):** one call per derive family, no attribute syntax: `derive_eq(T)` emits `PartialEq` and `Eq`, `derive_ord(T)` emits `PartialOrd` and `Ord` and requires `Eq(T)` already satisfied (E505 with a hint), as §5.2a states.
- **L-derive-7: further derives.** **Partly resolved (Q152):** `derive_ord` is specified (§5.2a); still open: `Default` and `Clone` (not derivable, no prelude requirement). `PartialOrd`/`Ord` (specified by `derive_ord`, §5.2a: lexicographic over fields, the first field pair with `!equals` decides, as the compound order of `generics.md` §4; enums by variant declaration order first, then payload, `None < Some`, `Ok < Err`; `le` must not be defined through `lt` for floats; `Ord` needs `Eq` with `lt_equals`, Q140); not specified: `Default`, `Clone`. `Copy`, `Zeroable`, `Send`, `Sync` cannot be user-satisfied and are never derivable (`rules.md` §G.4.0). `derive_ord` is now specified (§5.2a, Q152); the others are out of scope.
- **L-derive-8: integer mapping to `Int`.** `Int` holds `i64`; a `u64` above `i64` maximum traps in `into_dyn` (§5.5), which a JSON writer would rather report as an error. Options: trap (here); `Float` (lossy); `Str` of decimal digits. Recommendation: keep the trap; a fallible `try_into_dyn` is a `std/dyn` decision.
- **L-derive-9: no `derive_json`.** The catalogue says "Dyn/JSON conversions"; the JSON conversion is the composition of `derive_dyn` with `json.parse`/`json.stringify`. Recommendation: no separate derive.
- **L-derive-10: splicing sequences of tokens (language gap).** **Resolved (Q152):** `$xs` with `xs: []token` in a sequence position (generic parameters, `where` constraints, type arguments, call arguments, literal elements, `match` arms, items, statements) stands for zero or more elements, each parsed in the position's category (E605 naming the element index on a mismatch); an empty splice drops a group the grammar requires non-empty (the generic parameter group, the `where` clause with its keyword, the type-argument list of an applied type); `meta.join` is rejected (`language.md` §3.5). The generic case of §5.0 is implementable.
