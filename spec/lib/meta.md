# std/meta: compile-time reflection and syntax helpers

Date: 2026-12-05
Status: Candidate (proposal until the user approves it)
Tier: compile-time (`spec/stdlib.md` §5; runs in Step 3 on demand, `language.md` §2.2; zero run-time cost)
Anchor: none. Constrained by `language.md` §3.1 (compile-time calls, `error`), §3.2 (compile-time values), §3.3 (`include` search), §3.5 (tokens, quote, `eval`), §2.2 (on-demand expansion, E606), Q99, Q110, Q118
Depends on: none (prelude `type`, `token`, `expr`, `ident`, `str`, `eval`, `error`)
Replaces: C `sizeof`, `_Alignof`/`offsetof` tricks, `_Static_assert`, `#error`, X-macro field tables, `xxd -i` / `#embed` for data files

## 1. Purpose and scope

`std/meta` gives `fn @` code a view of types and of the build. A `fn @` (a syntax macro, `language.md` §9.8) cannot otherwise ask what fields a struct has, how big a type is, or what a file contains. The module provides: type queries (`kind_of`, `size_of`, `align_of`, `type_name`), structure queries (`fields_of`, `variants_of`, `params_of`), compile-time assertions (`static_assert`, `compile_error`) and data embedding (`embed`, `embed_str`). `std/derive` is built on it.

It does not: reflect on values or expressions (types and declarations only); give run-time type information (design rule 5; the one exception is `Dyn`, `spec/dyn.md` §5); allow a generic body to branch on its type parameter (generics are checked once at definition, Q99: a `fn @` runs at expansion, not at instantiation, `language.md` §9.8); create declarations (that is `quote`); read the environment or run programs (only `embed` reads a file).

**Relationship to the language documents.**
- `sizeof` is a reserved word with no meaning, kept free "for a compile-time size query" (`language.md` §1.4, Annex B, Q112); `grammar.md` has no production for it. `size_of(T)` is that query as a library function; it needs no grammar change and works inside `fn @`. Two spellings would be redundant, so `sizeof` should stay reserved and unused (L-meta-2).
- `error("msg")` already stops compilation with E601 (`language.md` §3.1). `static_assert` is new (a condition and a source-text message); `compile_error` duplicates `error` (L-meta-3).
- `requirements.md` Q20 says `embed("file")` "is not part of the language; it is not specified"; `spec/stdlib.md` §5 specifies it in `std/meta`. This file follows `stdlib.md` (L-meta-1).
- Aggregates follow the C rules of the target (`language.md` §14.3). The compiler needs the sizes and alignments of C's integer and pointer types for the build's target; they come from the target configuration that `std/target` exposes and that the build passes to both compilers (Q67).

## 2. Import

```
use meta = include("std/meta.sc");
```

Every item is `pub`. Compile-time functions are called like ordinary functions, `meta.size_of(Point)` (the `@` appears only in definitions, `language.md` §1.5, Q20). After the import the names `Field`, `Variant`, `Param`, `TypeKind`, `ParamKind` and the functions of §5 are in scope under `meta.`.

**Declaration convention.** The functions of §5 are compiler intrinsics: their behaviour needs the compiler's symbol table, so they have no SafeC body. They are written below as `pub fn @name(params) -> R;` for exposition; `grammar.md` §2.3 requires a block, see L-meta-4. The unit is compiler-provided, like the prelude, and its interface exports the signatures only.

## 3. Types

All are compile-time-only types, like `type`, `token` and `prop` (`language.md` §3.5): they have no C layout, are not `Copy` in the run-time sense, and a run-time declaration of one (a `var`, a field, a parameter of a non-`fn @` function) is an error (the code is not allocated in §15.2, see L-meta-7). They may be built from compile-time values (`language.md` §3.2: struct, enum variant, fixed array, read-only slice built from compile-time values; `type`, `ident` and `str` are compile-time values).

```
pub enum TypeKind {
    Bool, Int, Float, Char, Str, Array, Slice, Tuple,
    Ptr, Own, Gc, Ref, Mut, Fn, DynRef, DynMut, DynOwn,
    Struct, PlainEnum, TaggedEnum, Union, Opaque, Param
}
pub enum ParamKind { Type, Lifetime, Const }

pub struct Field   { pub name: str(static), pub id: ident, pub ty: type, pub index: usize, pub is_pub: bool }
pub struct Variant { pub name: str(static), pub id: ident, pub tag: usize, pub payload: []type }
pub struct Param   { pub name: str(static), pub id: ident, pub kind: ParamKind }
```

- `Int` covers every integer type of §4.1, `usize`, `isize` and the `c_*` types; `Float` covers `f32` and `f64`. `Opaque` is an `extern "C"` opaque type (`language.md` §13.3). `Param` is an abstract type parameter of a generic declaration (only seen when reflecting on a generic declaration, §5.5). Owner, borrow and closure constructors map to `Own`, `Gc`, `Ref`, `Mut`, `Fn`, `Ptr`, `DynRef`, `DynMut`, `DynOwn` and `Slice`/`Array`/`Str`.
- `Field.name` is the declared name; `id` is the same name as an `ident` token, to be spliced as `$id` in a quote (`language.md` §1.5). `Field.index` is the zero-based declaration position. `Variant.tag` is the variant number (declaration order from 0; the integer a plain enum converts to, `language.md` §4.3b); `payload` lists the payload types in order (empty for a unit variant).
- Elements of the slices returned by `fields_of`, `variants_of`, `params_of` are in declaration order, which is stable across builds and targets.

## 4. Requirements

None declared, none satisfied.

## 5. Functions and methods

All functions are `fn @`; the argument of a `T: type` parameter is received as syntax and resolved on demand (`language.md` §2.2, Q118): resolving it may check the declaration of that type first. A `T: type` argument that is itself a `type`-typed parameter of the calling `fn @` is passed as its value, not as the syntax of the name (`rules.md` §B.1, decided 2026-12-04). Every function below also fails with E308 when an argument is of the wrong kind (a value where a type is required) and with E606 when resolving the argument leads back to the expansion that asked (`language.md` §2.2). Failures reported "by `meta`" are E601 (a failed compile-time call, `language.md` §15.2) with a message naming the function, the argument and the reason; dedicated codes are proposed in L-meta-7.

### 5.1 Type queries

```
pub fn @kind_of(T: type) -> TypeKind;
pub fn @type_name(T: type) -> str(static);
pub fn @size_of(T: type) -> usize;
pub fn @align_of(T: type) -> usize;
```

- `kind_of(T)`: the outermost constructor of the fully resolved `T` (aliases are transparent, `generics.md` §3). Total on every type.
- `type_name(T)`: the SafeC spelling of `T` as diagnostics print it, without the declaring unit: `i32`, `str(static)`, `Vec(u8)`, `Pair(i32, ref(_, str))`, `Shape`. Plain `str(static)` value, usable in messages and in generated text. It is deterministic and independent of the import alias used at the call. Two distinct types can have the same name in different units; do not use it as an identity (L-meta-5).
- `size_of(T)`: the size in bytes of `T` as lowered to C99 for the target, a `usize` constant. The layout is that of the C struct rules for the target (`language.md` §14.3, implementation-defined): fields are never reordered, enums are a tag plus union (`language.md` §4.3b), `[0]T` has size 1 (Q68), a slice is a pointer and a `usize`, a trait object is two pointers, a closure is its lowered struct (`language.md` §9.5). Preconditions: `T` is complete and concrete, and has a run-time representation. `size_of` of `void`, of an abstract type parameter (a generic body is not re-expanded at instantiation, `language.md` §2.2), of `type`, `prop`, `token` or another compile-time-only type, and of an unresolved generic constructor is an error by `meta`. The value comes from the target layout model of `std/target` (L-meta-2).
- `align_of(T)`: the alignment in bytes under the same rules, honouring `pragma(align(N))` and `pragma(packed)` (`language.md` §3.1). `align_of` is always a power of two and divides `size_of(T)` for a complete type.

A use of `size_of`/`align_of` that reaches generated code (a constant in run-time code, an array length, a `when` condition) makes the C output carry a layout check (§8).

### 5.2 Structure queries

```
pub fn @fields_of(T: type) -> []Field;
pub fn @variants_of(T: type) -> []Variant;
pub fn @params_of(T: type) -> []Param;
```

- `fields_of(T)`: the fields of a `struct` in declaration order, with their types. `T` is a struct (concrete, or a generic struct named without arguments, §5.5). A tuple, a union, an enum, a primitive or an opaque type is an error by `meta` (the tuple case, which has no field names, is L-meta-5). **Visibility (`language.md` §6.6, E204 for patterns):** in the unit that declares `T` all fields are returned; in any other unit only `pub` fields, and `is_pub` is `true` for them; a generated access to a private field from another unit would be E204 anyway.
- `variants_of(T)`: the variants of an `enum` (plain or tagged, including the prelude `Option` and `Result`) in declaration order, with payload types. An error by `meta` when `T` is not an enum.
- `params_of(T)`: the compile-time parameters (`T: type`, `a: lifetime`, `const n: U`) of a generic declaration named without arguments, in declaration order; the empty slice for a non-generic type. For a concrete instantiation (`Pair(i32, str(static))`) it returns the empty slice and `fields_of` returns the instantiated field types.

These calls evaluate at Step 3 on the declaration as it stands when they run; a type declared later in the unit is not yet parsed (items are processed in source order, `language.md` §3.2), which is an error by `meta` (E200 from resolution): put the call after the declaration.

### 5.3 Assertions

```
pub fn @static_assert(cond: expr, msg: str) -> token;
pub fn @compile_error(msg: str) -> token;
```

- `static_assert(cond, msg)`: `cond` is an unevaluated `expr`; the function runs `eval(cond)` under the fuel budget (`language.md` §3.5). It must be a `bool`. If true the call expands to nothing (an empty item, statement or expression-less position: the result is an empty `token`, parsed in the category the context requires). If false it stops compilation with E601 whose message is `msg` followed by the source text of `cond` and its span. A `cond` with no compile-time value is E511; a `cond` that is not `bool` is E601 naming the type; a float in `cond` is E603 (`language.md` §3.2). `msg` must be a compile-time `str`.
- `compile_error(msg)`: stops compilation with E601 and `msg`, exactly as the prelude `error(msg)` does (`language.md` §3.1); it exists as the name the catalogue lists (L-meta-3). The result type is `token` so the call can stand where an item, statement or expression stands; it never returns normally.

Both are usable at item level, in blocks, and inside the taken branches of `when`:

```
meta.static_assert(meta.size_of(Header) == 16, "Header must be 16 bytes");
```

An untaken `when` branch is not parsed, so a `static_assert` there does not run (`language.md` §3.4).

### 5.4 Embedding files

```
pub fn @embed(path: expr) -> expr;
pub fn @embed_str(path: expr) -> expr;
```

`embed("rel/path.bin")` reads a file at compile time and yields a compile-time constant of type `[N]u8`, where `N` is the file's length in bytes. `embed_str("rel/path.txt")` yields a `str(static)` over the same bytes. The argument is evaluated with `eval`: a string literal or any compile-time `str`; one with no compile-time value is E511. The result is an `expr` node holding the bytes (not a token list of N literals), so a large file costs no per-byte fuel (L-meta-1). Usable wherever a compile-time constant of its type is: a `const` initializer (`const LOGO = meta.embed("logo.bin");`, the type is inferred), `.len`, an array length, a `match` on its bytes.

- **Search and sandbox (`spec/stdlib.md` §5, G6).** A relative path is resolved against the directory of the declaring `.sc` file, then the `-I` directories in the order given, matching the quoted form of `include` (`language.md` §3.3, Q2), but never the system directories. An absolute path, or a path whose resolution (after `..` and symlinks) leaves the project root and all `-I` directories, is an error by `meta` unless the directory is permitted explicitly; the project root is the directory of the unit given to `safec compile` or `safec build`. The permission mechanism is **(new)** `--embed-allow=DIR`, repeatable, see L-meta-1.
- **Reproducibility.** The unit's interface records, for each embedded file, its resolved path relative to its search root, its length and its SHA-256 hash (`spec/stdlib.md` §5; `modules-and-tooling.md` §5). When the compiler checks that an interface is current, it also rehashes each recorded file; a different hash or a missing file makes the unit **stale** like a changed source (`language.md` §2.1), so the unit is recompiled and, through the interface-hash rule, so are the units that import it. This extends the staleness definition of `modules-and-tooling.md` §5, see L-meta-1.
- **Limit.** A file larger than the embed limit is an error by `meta`. The limit is **(new)** `--embed-max=BYTES`, default 16 MiB.
- **Content.** No validation: `embed_str` does not require UTF-8 (a `str` is bytes, Q14); it may contain NUL, since a `str` has an explicit length (`language.md` §4.4).

### 5.5 Generic declarations

When the argument of `fields_of`, `variants_of` or `params_of` is the name of a generic `struct` or `enum` written without arguments (`derive_eq(Pair)`), the result describes the declaration: field and payload types are the declared types and may mention the parameters (`kind_of` of such a type is `Param`), and `params_of` lists them. Used in the checked-once model of generics (`generics.md` §1), this lets a `fn @` emit a generic `satisfy(...)` over the declaration instead of one per instantiation (`rules.md` §B.5). With arguments (`Pair(i32, bool)`) the result describes that instantiation.

## 6. Errors

`std/meta` declares no error type; it reports compile-time diagnostics from `language.md` §15.2:

| Code | Raised when |
|---|---|
| E601 | a `meta` call fails: `static_assert` false, `compile_error` called, `fields_of` of a non-struct, `size_of` of an abstract or compile-time-only type or of `void`, `embed` of a missing, unreadable, too large or sandbox-violating file |
| E511 | `eval` of `cond` or `path` with no compile-time value |
| E600 | the fuel budget ran out while evaluating an argument |
| E603 | a float in `cond` or in the argument of a `meta` call |
| E606 | resolving the type argument needs the output of the expansion that asked (for example `size_of(S)` in an array length inside `S`) |
| E308 | an argument of the wrong kind |
| E200 | the named type is not declared yet at the call, or does not exist |

## 7. Safety

No `unsafe` and no `unsafe satisfy`. `std/meta` produces constants and syntax only. Layout queries are the one place where compile-time and C-compile-time facts could diverge (a wrong `size_of` used in `unsafe` pointer arithmetic would be undefined behaviour in `unsafe` code); that is why every use that reaches the output carries a C99 layout check (§8) and why a layout model that does not match the C compiler fails the build (E405) instead of miscompiling. `embed` can read arbitrary files at compile time; the sandbox (§5.4) is the only protection and is on by default. Tokens produced for `quote` carry the safety context of the quote that wrote them; `std/meta` writes no `unsafe` block (`language.md` §3.5, Q58).

## 8. C lowering and platform

The module emits no run-time code and no C definitions: its functions run only in the interpreter, on the host that runs the compiler, never on the target (`spec/stdlib.md` §5). Their results are constants and syntax already folded into the generated code.

- **Layout checks.** For each distinct `T` whose `size_of` or `align_of` result is used in generated code, the C output includes, in the same unit, a C99 compile-time check that fails with a negative array size if the C compiler disagrees: `typedef char sc_H...[(sizeof(T) == N) ? 1 : -1];` and, for alignment, `typedef char sc_H...[(offsetof(struct { char c; T t; }, t) == A) ? 1 : -1];` (`<stddef.h>`, C99 7.17). `_Static_assert` and `_Alignof` are C11 and are not used. A failing check is E405 (the C compiler rejected the output). The checks have no run-time effect.
- **`embed`.** A `[N]u8` constant lowers to a `static const` array of `uint8_t` initialised from the bytes (`language.md` §4.3: an array lowers to a struct holding a C array); `embed_str` to a `str(static)` over a string literal or a `static const` byte array (`language.md` §4.4). C99 guarantees objects of only 65535 bytes (5.2.4.1), so a very large embed may exceed a minimal implementation's limits; common compilers accept more. The build report lists each embedded file with its size and hash.
- **Freestanding targets.** Unaffected: nothing runs on the target and no file system is needed on it.

## 9. Examples

Layout assertion and a field walk:

```
use meta = include("std/meta.sc");

struct Header { magic: u32, len: u32, flags: u16, kind: u8 }

meta.static_assert(meta.size_of(Header) <= 16, "Header grew past one cache half-line");

fn @field_count(T: type) -> usize { return meta.fields_of(T).len; }
const N: usize = field_count(Header);        // 4
```

Embedding data:

```
const FONT = meta.embed("assets/font.bin");           // [N]u8, N = file length
const BANNER: str(static) = meta.embed_str("banner.txt");
meta.static_assert(FONT.len % 8 == 0, "font data must be 8-byte aligned in length");
```

Target-dependent `when` with a reflected size (`std/target`):

```
use target = include("std/target.sc");
when (target.PTR_BITS == 64) { meta.static_assert(meta.size_of(usize) == 8, "usize must be 64 bits"); }
```

## 10. Open questions

- **L-meta-1: `embed` is both specified and "not part of the language".** `requirements.md` Q20 says `embed("file")` "is not part of the language; it is not specified"; `spec/stdlib.md` §5 specifies `embed`/`embed_str` in `std/meta` (G6) and this file specifies them as proposed there. They conflict. Further consequences: the interface content and staleness rule of `language.md` §2.1 and `modules-and-tooling.md` §5 must record the embedded file hashes (§5.4); the compile-time subset of `language.md` §3.2 gains file reads; the sandbox root and the flags `--embed-allow`, `--embed-max` are new. Options: (a) keep `embed` in `std/meta` and amend Q20's wording to "not part of the core language, specified in `std/meta`"; (b) drop `embed`. Recommendation: (a). It replaces `xxd -i`, is deterministic given the file hashes, and `include` already reads files at compile time; apply the Q20 and `modules-and-tooling.md` §5 amendments when approved.
- **L-meta-2: `size_of(T)` against the reserved `sizeof`.** No `sizeof` operator exists: it is reserved with no meaning and no grammar (`language.md` §1.4, Annex B). Options: (a) `size_of`/`align_of` stay library functions and `sizeof` stays reserved, with a dedicated diagnostic that names `size_of` when a C programmer writes `sizeof(T)` (as E109 does for `switch`); (b) make `sizeof(T)` a language form and drop `size_of`. Recommendation: (a); (b) needs a grammar production and a new form that `fn @` code cannot call. Resolving needs a new diagnostic code and an edit to Annex B ("settled: query is `std/meta.size_of`") and to §1.4's `sizeof` row. Related: where the layout model comes from (the target configuration of Q67, not discoverable from C99 alone) and whether the build verifies it (§8 checks are proposed); recommendation: the explicit target configuration plus the §8 checks.
- **L-meta-3: `static_assert`/`compile_error` against `error`.** `compile_error` is `error` under another name. Options: (a) keep both; (b) keep `static_assert` only and use the prelude `error` for the rest. Recommendation: (b); two names for one primitive differ only in the catalogue. If kept, `compile_error` must forward to `error` and share E601.
- **L-meta-4: bodiless `fn @`.** `grammar.md` §2.3 requires a block in a `macro_decl`. The intrinsics here have none. Options: (a) `std/meta` is a compiler-provided unit like the prelude, its declarations are exposition only; (b) allow `fn @name(...) -> R;` for intrinsics in a prelude-like unit only. Recommendation: (a), as for the other prelude `fn @` (`include`, `eval`, `error`).
- **L-meta-5: reflection coverage.** Not specified here: tuples (positional, no field names; `fields_of` is an error), `type_name` qualified with the declaring unit for identity, reflection on function signatures, attributes or doc comments, `satisfies(R, T)`. Recommendation: defer; derive needs only structs and enums. A qualified `type_name_full` is the first to add if diagnostics need it.
- **L-meta-6: abstract `T` in a generic body.** `size_of(T)` or `fields_of(T)` with `T` a type parameter of a generic function cannot run (no re-expansion, `language.md` §2.2, §9.8) and is an error by `meta`. Options: (a) accept the limitation; (b) a run-time-lowered `size_of_rt(T)` for abstract `T`, which lowers to C `sizeof(T)` at each instantiation but is not a compile-time constant and is outside proofs. Recommendation: (a) now; (b) is a separate decision in `std/mem` terms.
- **L-meta-7: diagnostic codes.** Everything uses E601 (and E511, E606, E308, E200). A reader cannot tell a layout failure from a failed assertion by code. Proposed new codes in the E6xx range, if the user wants them (the table is `language.md` §15.2; this file does not add codes): E607 reflection on a type of the wrong kind, E608 layout query on an abstract or compile-time-only type, E609 `embed` path rejected (sandbox, size, missing), E610 use of a compile-time-only `meta` type in run-time code. Recommendation: add E607 to E610 with the table update.
- **L-meta-8: compile-time-only struct types.** `Field` holds a `type` and an `ident`; `language.md` §3.2's list of compile-time values includes `type` and structs of compile-time values but does not say a struct may contain `type`. Recommendation: state it in §3.2.
