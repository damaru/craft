# SafeC Generics, Lifetimes on Structs, Operators, and Trait Objects

Date: 2026-12-05. Status: **normative draft**, synchronized with `spec/language.md`, `spec/rules.md`, `spec/borrow-checker.md`, and `spec/type-inference.md`.

Related: `spec/language.md` (§4.3a, §4.3b, §6.7, §6.8, §7.1, §7.2, §9.8, Annex A), `spec/rules.md` (§B.1, §B.3, §B.5, §F.2 #7, §H.2, §H.3, §H.6), `spec/borrow-checker.md` (§10.2, §10.6), `spec/concurrency.md` (§3), `spec/dyn.md`, `spec/type-inference.md`.

---

## 1. Unified compile-time parameter syntax

**The only generics mechanism (Q99).** Generic functions, methods, structs and enums are checked once at their definition, with each type parameter abstract: the body may use only the operations of its `where` constraints, moves, borrows and type construction (`spec/language.md` §9.8, E512). An instantiation reports only unsatisfied constraints (E505), failed semantic constraints (E500) and G.5 type comparisons; it never reports a type or borrow error in the generic body. Compile-time functions are syntax macros (`comptime fn`; the deprecated alias `fn @` is accepted during migration) and are not used for generics; templates are not part of the language.

Generic structs, enums, functions, and methods reuse SafeC's existing compile-time parameter syntax (`T: type`, `a: lifetime`, and `const n: T` where `T` is an integer, `bool` or `char` type, as in `const n: u64`; `spec/language.md` §9.8) inside parentheses — no `<T>` angle brackets:

- **Generic structs and enums:**
  ```
  struct Pair(A: type, B: type) { pub first: A, pub second: B }
  enum Option(T: type) { None, Some(T) }   // the prelude declaration, language.md §4.3c
  ```
- **Constraints on type declarations (Q156).** A `struct`, `enum` or `union` may carry a `where` clause after its parameters: `pub struct Cell(T: type) where Copy(T) { ... }`, `struct Map(K: type, V: type) where Hash(K) { ... }`. Only requirement constraints are allowed (`Copy(T)`, `Hash(K), Eq(K)`); a proposition constraint (`spec/language.md` §9.9) or a lifetime-outlives constraint is an error at the declaration. The constraint is checked at every type expression `S(A1, ..., An)` after substitution, wherever a type may be written (signatures, locals, fields, casts, generic arguments, nested types, aliases, trait-object payloads): a concrete argument needs a satisfaction, otherwise E505 at the type expression, naming the declaration's `where` (so `Cell(String)` fails where it is written); an abstract argument needs the constraint from the `where` clauses in scope or from the implied bounds below, otherwise E505. The requirement propagates: `struct W(T: type) { c: Cell(T) }` needs `where Copy(T)`. **Implied bounds** hold (amended by ISS-683): (1) inside the type's own methods, (2) in satisfactions whose first argument is `S(params)`, and (3) in any function or method whose parameter or return types contain `S(args...)`, transitively through type arguments and the constructors that wrap them (`Option(Map(K, V))` and `&Map(K, i32)` imply `Hash(K)` and `Eq(K)`), so `fn lookup_or_zero(K: type, m: &Map(K, i32), k: &K) -> i32` needs no restated `where Hash(K), Eq(K)`. A type expression `S(T)` written only in a body (a local annotation, a cast, an explicit generic argument) is not in the signature and still restates the constraint (the E505 hint says so); a struct, enum or union field does too. A constraint that implies a prerequisite (`Hash(K)` implies `Eq(K)`, Q94) needs no repetition. Coherence and dispatch are unaffected (`rules.md` §H.2 ignores `where`; the instantiations of H.4 are already well-formed), and a derive copies the type's `where` or relies on the implied bound.
- **Monomorphised generic functions:**
  ```
  fn max(T: type, a: T, b: T) -> T where Ord(T) {
      if a > b { return a; }
      return b;
  }
  ```
  At call sites, `T: type` may be passed explicitly (`max(i32, 3, 7)`) or omitted when uniquely inferred from the value arguments (`max(3, 7)`, `spec/type-inference.md` §2).
- **`out` parameters of requirements (rules.md §H.2, ISS-681).** In a `requirement` declaration's parameter list a trailing type parameter may be marked `out`: `requirement Graph(G: type, out Node: type, out Edge: type)`; `out` is a contextual word only there (`spec/grammar.md` §2.4). The inputs (parameters without `out`, at least one, first) determine the outputs. Coherence compares input tuples only, and once the inputs are concrete the outputs of the unique satisfaction fill omitted type arguments at a call (rules.md §H.2, `spec/type-inference.md` §3). Any requirement may declare `out` parameters; it is not a prelude-only rule.
- **Methods on generic types:** compile-time parameters are declared on the type name before the dot:
  ```
  pub fn List(T: type).push_front(self: ^List(T), val: T) { ... }
  ```
  Monomorphisation generates one concrete C99 `struct` / function per distinct tuple of concrete type arguments.
- **Linkage of instantiations** (`spec/language.md` §6.8, Q71). Each C translation unit that uses an instantiation emits its own copy:
  - an instantiation of a generic function or method (and of an inferred private polymorphic function, `spec/type-inference.md` §5) is emitted as a `static` C function in every unit that uses it, named by the mangled name of §6.8 with its `G…E` arguments. It never has external linkage, so two units that instantiate the same function with the same arguments never clash at link time;
  - an instantiation of a generic `struct`, `enum` or `union` is emitted as a C type definition in every unit that uses it, with the same mangled tag and the same members in the same order, so the definitions are compatible types across units (C99 6.2.7) and values pass between units unchanged;
  - whether two function pointers to the same instantiation taken in different units compare equal with the built-in `==` is unspecified (`spec/language.md` §7.1). Within one unit they compare equal. This is one reason function pointers have no `PartialEq` satisfaction (§4, Q136);
  - an implementation may share one copy between units (for example through a linker feature) when that does not change the meaning of the program.

---

## 2. Lifetime parameters on `struct` and `enum`

A `struct` or `enum` may declare `a: lifetime` parameters and store `ref(a, T)` or `mut(a, T)` fields:

```
struct SliceIter(a: lifetime, T: type) {
    data: ref(a, []T),
    idx: usize,
}
```

- Every borrow field's lifetime must appear in the declaration's parameter list.
- Conversely, every lifetime parameter must be used by some field, through a borrow type or through the prelude marker `Held(a: lifetime, T: type)`; a lifetime parameter no field uses is E332 (Q205). `Held(a, T)` has no data and is not `Copy`. The borrow checker and the variance computation treat it as a `mut(a, T)` field, so a struct with a `Held(a, T)` field holds an exclusive right for `a` (`spec/borrow-checker.md` §10.6). It lowers to nothing, or to one `char` member where C99 needs a member. It is the marker for views whose elements are not a contiguous range (`spec/memory.md` §3, range-disjointness contract).
- `borrow-checker.md` §10.6 enforces that any instance of `SliceIter(a, T)` cannot outlive `a`.
- **Implied bounds.** A declaration's fields give its well-formedness bounds: `SliceIter(a, T)` requires every lifetime in `T` to outlive `a`. Code that names `SliceIter(a, T)` may assume them (`borrow-checker.md` §10.6). Explicit bounds are written on the parameter: `struct Pair(a: lifetime, b: lifetime + a) { ... }`.
- **Variance.** Each lifetime and type parameter has the variance computed from the field types (`borrow-checker.md` §10.6): `SliceIter(a, T)` is covariant in `a` and `T`, so a `SliceIter(static, u8)` is accepted where a `SliceIter(b, u8)` is expected. A parameter is invariant when it appears in the pointee of `mut`, `slice_mut` or `dyn_mut`, under `ptr`, in an interior-mutability type, or in both a parameter and a result position of a function-typed field. The lifetime argument of `mut(a, …)` itself stays covariant.
- Methods and functions over a type with lifetime parameters follow the elision rules of `borrow-checker.md` §10.6; an elided lifetime in `self: ref(SliceIter(_, T))` is a fresh parameter (`borrow-checker.md` §10.6, Elision, first rule).
- A `struct` / `enum` instance, generic or not, is `Copy` exactly when it has no `Drop` satisfaction and all its fields are `Copy`, under the list of `spec/language.md` §9.8 (Q77): a `ref(a, T)` field keeps it `Copy`; a `mut(a, T)`, `own` or `Drop` field makes it move-only (`mut` is non-`Copy` to preserve exclusivity). An abstract `T` field is `Copy` only under `where Copy(T)`.

---

## 3. Type aliases and C-style `union`

- **Type alias:** `type Name = T;` (or `pub type Name(T: type) = ...;`) introduces a transparent alias for `T`; it is identical to `T` under §4.8 type equality.
- **C-style `union`:** `union U { f: f32, u: u32 }` lowers directly to a C99 `union`. Writing any field is safe; **reading** any field of an untagged `union` is allowed only inside `unsafe`. Untagged `union` fields may not contain `own(T)` or any other type that needs a drop (`Drop`, `spec/language.md` §9.8), borrows (`ref`, `mut`, slices, `str(a)`), `gc(T)` or other GC-carrying types, closures, or trait objects (`dyn_ref`, `dyn_mut`, `dyn_own`): a union has no tag, so the borrow checker and the collector could not tell which field is live. Fields are therefore `Copy` types without lifetimes, raw pointers, or other unions and C-ABI structs of those. Unions are excluded from proofs (`rules.md` §C.5). GC-carrying types live only in collector-scanned storage (`spec/language.md` §11.4, Q55).
- **Generic unions** (Q136; amended by ISS-682). A union may take type and `const` parameters, `union U(T: type) where Plain(T) { a: T, bits: [8]u8 }`, with the syntax of a generic struct (§1). Every type parameter must appear in a `Plain(T)` constraint of the declaration's `where` clause (a syntactic check, error at the declaration; `where` on declarations is §1, Q156), and a union takes no lifetime parameters. The field rules above are checked at the declaration, generic or not: a parameter constrained by `Plain(T)` is a plain value type, so every field is `Plain` at the definition (the field rules are exactly `Plain(F)`, where `Plain` is the compiler-provided prelude requirement of `spec/language.md` §4.3a, §13.1: no borrow, no `gc` handle, no `Drop`). A generic union therefore passes definition-site checking, and an instantiation that breaks the rules is rejected at the type expression with E505 naming `Plain(...)` on the argument (for example `Raw(ref(a, i32))` or `Raw(str)`); no instantiation-time field check exists. An instantiation of `Raw(T: type) where Copy(T)` is rejected at its declaration (`E505` naming the parameter), because `Copy` allows borrows and `gc` handles. Instantiations are emitted as described under linkage (§1).

---

## 4. Operator requirements (`rules.md` F.2 #7)

Binary and unary operators on constrained type parameters resolve through prelude requirements, using the same static dispatch rule (`rules.md` §H.4) as `Index*` (`language.md` §7.1):

| Operator(s) | Requirement | Operation |
|---|---|---|
| `+`, `-`, `*`, `/`, `%` | `Add(T)`, `Sub(T)`, `Mul(T)`, `Div(T)`, `Rem(T)` | `add`, `sub`, `mul`, `div`, `rem` |
| `==`, `!=` | `PartialEq(T)` | `equals(a: ref(T), b: ref(T)) -> bool` |
| `<`, `<=`, `>`, `>=` | `PartialOrd(T)` | `lt(a: ref(T), b: ref(T)) -> bool`, `le(a: ref(T), b: ref(T)) -> bool` |

- **`out` parameters in the prelude requirements (ISS-681).** The prelude's determining requirements are ordinary declarations with `out` on their determined parameters — `Iterator(I: type, out T: type)`, `IntoIter(C: type, out I: type)`, `Deref(T: type, out U: type)`, `DerefMut(T: type, out U: type) where Deref(T, U)`, `AsSlice(T: type, out E: type)`, `AsSliceMut(T: type, out E: type) where AsSlice(T, E)` — and the compiler keeps no hardcoded list of determining requirement names (rules.md §H.2).
- **Names (Q93).** The `PartialEq(T)` operation is `equals`, not `eq`: `eq(T, a, b)` is the prelude proposition constructor (`rules.md` §B.1), and a name cannot denote both (`language.md` §6.3, no overloading). `a != b` is `!equals(&a, &b)`. A requirement operation is always reachable qualified by its requirement (`PartialEq.equals(a, b)`, `PartialOrd.lt(a, b)`); the unqualified name is in scope inside a body constrained by the requirement only when no other name in scope has that spelling, otherwise the qualified form is required.
- **Borrowed operands (Q140).** The operations take their operands by shared borrow (`ref(T)`, lifetimes elided independently), so comparing owners such as `String` or `Vec(T)` never moves them. The operators lower as `a == b` = `PartialEq.equals(&a, &b)`, `a != b` = `!PartialEq.equals(&a, &b)`, `a < b` = `lt(&a, &b)`, `a <= b` = `le(&a, &b)`, `a > b` = `lt(&b, &a)`, `a >= b` = `le(&b, &a)` (the lowering and its evaluation-order and temporary rules are `language.md` §7.1, §7.5). Operands of type `ref(T)` or `mut(T)` compare through to the pointee; borrows have no `PartialEq` of their own.
- **Elision in requirement signatures (Q154).** The elision rules of `borrow-checker.md` §10.6 apply to every operation of a requirement: each elided lifetime is a fresh lifetime parameter of that operation (`ref(T)` in `equals` is `ref(_, T)` with an independent `_` per parameter), and result elision is unchanged. A satisfaction's bound function must be a **lifetime subtype** of the requirement's signature after substitution of the arguments (`rules.md` B.3, B.5; amended by ISS-683): the non-lifetime types must match exactly, and the lifetimes must be at least as general under the variance rules of `borrow-checker.md` §10.6 (`static` outlives every region; a bound function may accept shorter or independent input lifetimes and return longer lifetimes such as `static`). A bound function less general than the signature is E300; a lifetime-more-general function has the same C99 ABI, so no wrapper is needed. M4 checks the non-lifetime equality and the `static` direction; the named/elided lifetime pairs are carried to M5 (`sat_pairs`, SI-047).
- **Partial and total orders (Q94).** The operators bind to the *partial* requirements, which carry no laws, so IEEE floats can satisfy them: `a < b` is `lt(&a, &b)`, `a <= b` is `le(&a, &b)`, `a > b` is `lt(&b, &a)`, `a >= b` is `le(&b, &a)`. `le` is its own operation, never derived from `lt`, because for floats `a <= b` is not `!(b < a)` when either is NaN. The total requirements add only laws, over the partial ones they name as prerequisites (`rules.md` §B.3); laws take their arguments as `ref` parameters and write no `&` in propositions (Q140). The law lines use the canonical `theorem` form; `law` remains accepted as a deprecated alias during migration:

  ```
  requirement PartialEq(T: type) { fn equals(a: ref(T), b: ref(T)) -> bool; }
  requirement Eq(T: type) where PartialEq(T) {
      theorem reflexive(a: ref(T)) -> holds(equals(a, a));
      theorem symmetric(a: ref(T), b: ref(T)) -> (holds(equals(a, b))) -> holds(equals(b, a));
      theorem transitive(a: ref(T), b: ref(T), c: ref(T)) -> (holds(equals(a, b)), holds(equals(b, c))) -> holds(equals(a, c));
  }
  requirement PartialOrd(T: type) { fn lt(a: ref(T), b: ref(T)) -> bool; fn le(a: ref(T), b: ref(T)) -> bool; }
  requirement Ord(T: type) where PartialOrd(T), Eq(T) {
      theorem irreflexive(a: ref(T)) -> holds(!lt(a, a));
      theorem transitive(a: ref(T), b: ref(T), c: ref(T)) -> (holds(lt(a, b)), holds(lt(b, c))) -> holds(lt(a, c));
      theorem le_total(a: ref(T), b: ref(T)) -> eq(bool, le(a, b), !lt(b, a));
      theorem lt_equals(a: ref(T), b: ref(T)) -> eq(bool, equals(a, b), !lt(a, b) && !lt(b, a));
  }
  ```

  `le_total` fails for NaN, so a float can never satisfy `Ord` (nor `Eq`, whose `reflexive` fails for NaN, so `Ord`'s prerequisite `Eq` fails too). `lt_equals` ties the order to equality: an `Ord` type's `equals` is exactly "neither is less" (Q140, amends Q94). Matching the built-in operators of `language.md` §7.1, the prelude satisfies `PartialEq` and `Eq` for the integer types (including `usize`, `isize` and the `c_*` types), `bool` and `char`, and the compiler provides them for every plain enum, as it provides `Copy` (user code may not write `satisfy PartialEq(E)` or `satisfy Eq(E)` for a plain enum: E506, overlapping the compiler-provided satisfaction); `PartialOrd` and `Ord` for the integer types and `char`; and only `PartialEq` and `PartialOrd` for `f32` and `f64`, with IEEE semantics (`NaN != NaN`; every ordering with a NaN operand is false). Their law lines are prelude entries (`rules.md` §B.9). A generic function that sorts or takes a maximum is written `where Ord(T)` and therefore rejects floats with E505; the prelude provides separate float methods (`f64.max`, `f64.total_lt` with the IEEE 754 totalOrder predicate, and the `f32` versions) for code that needs a total order on floats. `f64.max(a, b)` and `f64.min(a, b)` return the other operand when one operand is NaN, and NaN when both are, and `-0 < +0` (IEEE 754-2019 `maximumNumber`/`minimumNumber`, Q183, amends Q136): `f64.max(-0.0, +0.0)` is `+0.0` and `f64.min(-0.0, +0.0)` is `-0.0` in either argument order; `f64.total_lt(a, b)` is the IEEE 754 totalOrder predicate (`-NaN < -inf < … < -0 < +0 < … < +inf < +NaN`). The `f32` versions are the same.

**Content equality and order for builtin types (Q140).** The prelude also satisfies, headless and in the requirement's unit (`rules.md` §H.3, place 1): `str(a)` (`PartialEq`, `Eq`, `PartialOrd`, `Ord`, bytewise; for valid UTF-8 this is code-point order, a `memcmp`; collation and case folding are library functions); `slice(a, T)` and `[N]T` where the element type has the requirement; tuples per arity; `Option(T)` and `Result(T, E)` structurally. There is none for `slice_mut` (compare `s[..]`, `language.md` Q139). `String` and `Vec(T)` satisfy them in `std/str` and `std/vec` by delegation. A user `satisfy PartialEq([]Point)` is E506 (it overlaps the prelude's). Compound order: find the first index `i` with `!equals(&a_i, &b_i)` and take `lt`/`le` of that element pair; if there is none, compare the lengths. A compound `PartialOrd` is `where PartialEq(T), PartialOrd(T)`. Enums order by variant declaration order first (`None < Some`, `Ok < Err`), then by payload (`spec/lib/derive.md`). With NaN, `[1.0, NaN] < [1.0, NaN]` and `<=` are both false, and float slices never satisfy `Eq` or `Ord`. A compound `Ord` has its laws proved by induction or `by assume` in the prelude (`rules.md` §B.9). Primitives compile to the C `==` and `<` operators.

`ptr(T)` and capture-free function values have the built-in `==` of `language.md` §7.1 but no `PartialEq` satisfaction, so a generic `where PartialEq(T)` rejects them (E505). Their equality is address identity, and for function pointers to instantiations it depends on the translation unit (§1, Q71), so it is not a value equality that `PartialEq`'s laws could describe (Q136).

**`Integer(T)` (Q179).** A prelude requirement with no operations and no laws, satisfied by the compiler for every integer type (`i8` to `i64`, `u8` to `u64`, `isize`, `usize`, the `c_*` types) and by nothing else, under the rules of `Copy`; user code may not write `satisfy Integer`. Because a generic body may call only requirement operations (`rules.md` H.5), `where Integer(T)` allows no arithmetic on `T`: the requirement exists to constrain the type arguments of the integer methods of `spec/language.md` §13.1 (`i64.checked_from(I, x) where Integer(I)`) and of `std/num` (`parse_int(T, s) where Integer(T)`). A requirement with operations (`CheckedArith(T)`) is open question C26.

**`Plain(T)` (ISS-682).** A compiler-provided structural prelude requirement with no operations and no laws, under the same rules as `Copy` (user code may not write `satisfy Plain`): it holds for exactly the plain value types with no borrow, no `gc` handle and no `Drop` (`spec/language.md` §4.3a, §13.1), and it is the bound every generic `union` type parameter carries (§3).

**`Drop` and `may_dangle` (Q192, Q207).** A generic satisfaction `satisfy (T: type) Drop(C(T))` gives `C(T)` a destructor, and the Drop-Check Rule of `spec/borrow-checker.md` §10.4 decides which lifetimes of its type arguments a drop of `C(T)` uses: all of them unless the parameter is `may_dangle`. A type parameter `P` of a `Drop` satisfaction is `may_dangle` when it appears in no `where` constraint of the satisfaction and the bound `drop` body contains no `unsafe` block (checked at the definition, where generic bodies are checked, §1), or when the satisfaction is explicitly marked:

```
pragma(may_dangle(T))
unsafe satisfy (T: type) Drop(Vec(T)) { const drop = ...; }
```

`may_dangle` is an item pragma (`spec/language.md` §3.1) on a `satisfy` of `Drop`; every argument names a type parameter of that satisfaction. It is an error (**E505**) to put `may_dangle` on a satisfaction of any requirement other than `Drop`, on a `satisfy` not declared `unsafe`, with no argument, on a parameter that is not a type parameter of the satisfaction, or on a parameter named in the satisfaction's `where` clause; a `may_dangle` on any other item is the pragma-placement error **E206** (Q111), and a repeated `may_dangle` on one satisfaction is **E207**. `unsafe satisfy` is otherwise only for `Send` and `Sync` (`spec/rules.md` §H); `Drop` joins them for this pragma. The compiler records the satisfaction's `may_dangle` parameter bitmask in the unit interface (`spec/language.md` §2.1) so a cross-unit drop is checked exactly.

Primitive types receive compiler-provided satisfactions in the prelude only (`rules.md` §G.4.0). User types may satisfy these requirements in their declaring unit, and a user requirement may be satisfied in its own unit for any type, primitives included (orphan rule, `rules.md` §H.3, Q95). A generic type is satisfied by a generic satisfaction, `satisfy(T: type) PartialEq(Vec(T)) where PartialEq(T) { ... }`; satisfactions whose argument tuples unify overlap and are an error (E506), so a generic satisfaction cannot be specialised for one argument (`rules.md` §B.5, §H.2, Q97).

---

## 5. Fat-pointer trait objects (`dyn_ref` / `dyn_mut` / `dyn_own`)

For runtime polymorphism over a requirement `R(T)` without using `Dyn` (`spec/dyn.md`), SafeC provides three fat-pointer constructors. The two mechanisms coexist with different roles: `Dyn` is a dynamic data value over a fixed set of variants (scripting, JSON, `pragma(dynamic)` files), while `dyn_ref`, `dyn_mut` and `dyn_own` are statically typed trait objects whose operations are exactly those of `R`, for runtime polymorphism in static code. They follow the access modes of `ref`, `mut`, and `own` (`spec/borrow-checker.md` §10.4):

- `dyn_ref(a, R)`: shared trait object, lowering to `{ const void *data; const R_Vtable *vtable; }`. It is `Copy`, like `ref(a, T)`.
- `dyn_mut(a, R)`: exclusive trait object, lowering to `{ void *data; const R_Vtable *vtable; }`. It is not `Copy`, like `mut(a, T)`, and holds a `Mut` loan on its source for `a`.
- `dyn_own(R)`: owned trait object, lowering to `{ void *data; const R_Vtable *vtable; }` (vtable includes a `drop` entry that runs `T`'s `Drop` satisfaction, if any, drops `T`'s fields and frees the allocation, so scope-end drops release the underlying `own(T)`).
- **No run-time type information (Q154, design rule 5).** A vtable is a constant table of function pointers built at compile time for one (requirement, type) pair and carries no type identity, so there is no downcast, no type test and no `any` type. Trait objects are the only indirect calls of a static file besides function values and closures (`spec/dyn.md` §5).
- Every trait object is statically sized (two pointers). There is no unsized `dyn R` type and no `own(dyn R)`; this keeps every SafeC type sized, like `slice`, `slice_mut` and `str` (Q135).
- **Object safety:** a requirement `R(T)` may be used in a trait object only if, in every operation, `T` appears only as the receiver (`self: ref(T)`, `self: mut(T)` or `self: own(T)`). No other parameter and no result may mention `T`, and the operation has no type or `const` parameters of its own and no requirement constraints of its own; lifetime parameters, and `where` clauses that relate only lifetimes, are allowed (Q154: lifetimes are erased, so one C function serves every entry, and a call through `dyn_ref(b, R)` instantiates the lifetimes at the call site; this admits `dyn_ref(_, Error)` and `dyn_mut(a, Writer)`). So `PartialEq` (`equals(a: T, b: T)`) is not object-safe; using a requirement that is not object-safe in a trait object is E505. Each call is checked against the object's mode:
  - through `dyn_ref(a, R)`, only `self: ref(T)` operations may be called;
  - through `dyn_mut(a, R)`, `self: ref(T)` and `self: mut(T)` operations;
  - through `dyn_own(R)`, `self: ref(T)`, `self: mut(T)` (when the `dyn_own` binding is `var`), and `self: own(T)`, which consumes the object: the payload moves into the operation, the object's binding becomes `Moved`, and the vtable's `drop` entry is not run (the operation owns the payload; the allocation shell is freed by the call thunk).

  Forming an object is allowed even when its mode cannot call some of the operations. Calling one of them is E003.
- **Lifetimes:** a `dyn_ref(a, R)` or `dyn_mut(a, R)` payload is behind `ref(a, T)` / `mut(a, T)`, so the implied bound of the borrow already requires every lifetime in `T` to outlive `a` (`spec/borrow-checker.md` §10.6). A `dyn_own(R)` payload must hold no borrow: `own(T)` coerces to `dyn_own(R)` only when every lifetime in `T` is `static`. A payload that holds borrows is written with a lifetime bound, `dyn_own(R + a)`: coercion to it requires every lifetime in `T` to outlive `a`, and the object may not outlive `a` (it is treated like a value of a type with lifetime parameter `a`). Bounds combine: `dyn_own(R + Send + a)`. Otherwise the payload's lifetimes would be erased and the object could outlive a borrow it holds.
- **Reborrowing:** `&d` on a `dyn_mut(a, R)` or `dyn_own(R)` place yields `dyn_ref(b, R)`; `^d` on a `dyn_mut(a, R)` place or a `var dyn_own(R)` place yields `dyn_mut(b, R)`, with `b` bounded by `a` and freezing `d` as for `mut` (`spec/language.md` §7.2).
- **Coercion:** `&x` to `dyn_ref(a, R)`, `^x` to `dyn_mut(a, R)`, and `own(T)` to `dyn_own(R)` or `dyn_own(R + a)` are explicit (`as`) or happen at a typed parameter or return boundary when `T` satisfies `R` and the lifetime rule above holds. A shared borrow never coerces to `dyn_mut` (Q27). The borrow operators are those of `spec/language.md` §7.2, so `&x` with `x: own(T)` or `x: mut(a, T)` deref-borrows or reborrows before the coercion.
- **Thread bounds:** the payload type is erased, so a trait object is `Send` or `Sync` only when the bound is written in its type, as `R + Send`, `R + Sync` or `R + Send + Sync` (for example `dyn_own(Handler + Send)`). Coercion to such a type requires the source type to satisfy the bound as well as `R` (`spec/concurrency.md` §3).

---

## 6. Ownership builtin: `unbox`

`unbox` is a prelude builtin (`spec/language.md` §13.1), always in scope with no import. It extracts a non-`Copy` value `T` from an `own(T)` without violating `borrow-checker.md` §10.2 (no partial move through `*p`):

- `unbox(p: own(T)) -> T` moves the `T` out of the heap allocation, frees the heap shell (without dropping `T`; a `T` that needs a drop is dropped later by its new holder), and transitions `p` to `Moved`.