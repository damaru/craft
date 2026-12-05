# std/meta: compile-time reflection and syntax helpers

Date: 2026-12-05
Status: Candidate (proposal until the user approves it)
Tier: compile-time (`spec/stdlib.md` §5; runs in Step 3 on demand, `language.md` §2.2; zero run-time cost)
Anchor: none. Constrained by `language.md` §3.1 (compile-time calls, `error`, intrinsic declarations), §3.2 (compile-time values, compile-time-only types), §3.3 (`include` search), §3.5 (tokens, quote, `eval`, call-site positions), §7.1 (`sizeof`, `alignof`), §2.2 (on-demand expansion, E606), Q99, Q110, Q118, Q145, Q146, Q147, Q153
Depends on: none (prelude `type`, `token`, `expr`, `ident`, `str`, `eval`, `error`)
Replaces: `offsetof` tricks, `_Static_assert`, `#error`, X-macro field tables, `xxd -i` / `#embed` for data files (C `sizeof` and `_Alignof` are the language forms `sizeof` and `alignof`, `language.md` §7.1)

## 1. Purpose and scope

`std/meta` gives `fn @` code a view of types and of the build. A `fn @` (a syntax macro, `language.md` §9.8) cannot otherwise ask what fields a struct has or what a file contains. The module provides: type queries (`kind_of`, `type_name`, `offset_of`), structure queries (`fields_of`, `variants_of`, `params_of`), a compile-time assertion (`static_assert`), data embedding (`embed`, `embed_str`), and call-site information (`column`, `text_of`, `Location`). The size and alignment of a type are the language forms `sizeof(T)` and `alignof(T)` (`language.md` §7.1, Q146), not functions of this module. `std/derive` is built on it.

It does not: reflect on values or expressions (types and declarations only); give run-time type information (design rule 5; the one exception is `Dyn`, `spec/dyn.md` §5); allow a generic body to branch on its type parameter (generics are checked once at definition, Q99: a `fn @` runs at expansion, not at instantiation, `language.md` §9.8); create declarations (that is `quote`); read the environment or run programs (only `embed` reads a file).

**Relationship to the language documents.**
- `sizeof(T)` and `alignof(T)` are language forms (`language.md` §1.4, §7.1, Q146); this module has no `size_of` or `align_of` (L-meta-2).
- `error("msg")` already stops compilation with E601 (`language.md` §3.1). `static_assert` is sugar for `when (!cond) { error(msg) }`; there is no `compile_error` (L-meta-3).
- `requirements.md` Q20 is amended by Q145: `embed` is not a core builtin; it is provided by this module and specified in §5.4 (L-meta-1).
- Aggregates follow the C rules of the target (`language.md` §14.3). The compiler needs the sizes and alignments of C's integer and pointer types for the build's target; they come from the target configuration that `std/target` exposes and that the build passes to both compilers (Q67).

## 2. Import

```
use meta = include("std/meta.sc");
```

Every item is `pub`. Compile-time functions are called like ordinary functions, `meta.fields_of(Point)` (the `@` appears only in definitions, `language.md` §1.5, Q20). After the import the names `Field`, `Variant`, `Param`, `TypeKind`, `ParamKind`, `Location` and the functions of §5 are in scope under `meta.`.

**Declaration convention (Q147).** The functions of §5 are compiler intrinsics: their behaviour needs the compiler's symbol table, so they have no SafeC body. They are written as `pub fn @name(params) -> R;`, an intrinsic declaration (`language.md` §3.1, `grammar.md` §2.3), which is legal because `std/meta` is a compiler-provided unit (`modules-and-tooling.md` §5). The compiler binds each declaration by unit and name, the declared signature is normative and type-checked, and a declaration the compiler does not implement is an error when the unit is built (L-meta-4). The unit keeps an interface and a hash like every unit; helpers that are not intrinsics are ordinary SafeC beside the declarations.

## 3. Types

`Field`, `Variant` and `Param` hold a `type` or an `ident`, so they are compile-time-only types, like `type`, `token` and `prop` (`language.md` §3.2, Q147): they have no C layout, are never lowered, are trivially `Copy` with no `Drop`, `Send` or `Sync`, and a run-time use of one (a `var`, a run-time parameter or result, a field of a run-time type, an allocation, `sizeof`) is E608. A struct of compile-time values may hold a `type` (L-meta-8). `TypeKind` and `ParamKind` are plain enums, and `Location` (below) holds only run-time values and is an ordinary type; the others may be built from compile-time values (`language.md` §3.2: struct, enum variant, fixed array, read-only slice built from compile-time values; `type`, `ident` and `str` are compile-time values).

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
pub struct Location { pub file: str(static), pub line: u32, pub col: u32 }
```

`Location` (Q153) is declared once here and reused by `std/error`, `std/test` and `std/log`; `file` is the path relative to its search root, `line` and `col` are 1-based (§5.6). `Field.is_pub` is named so because `pub` is a reserved word.

- `Int` covers every integer type of §4.1, `usize`, `isize` and the `c_*` types; `Float` covers `f32` and `f64`. `Opaque` is an `extern "C"` opaque type (`language.md` §13.3). `Param` is an abstract type parameter of a generic declaration (only seen when reflecting on a generic declaration, §5.5). Owner, borrow and closure constructors map to `Own`, `Gc`, `Ref`, `Mut`, `Fn`, `Ptr`, `DynRef`, `DynMut`, `DynOwn` and `Slice`/`Array`/`Str`.
- `Field.name` is the declared name; `id` is the same name as an `ident` token, to be spliced as `$id` in a quote (`language.md` §1.5). `Field.index` is the zero-based declaration position. `Variant.tag` is the variant number (declaration order from 0; the integer a plain enum converts to, `language.md` §4.3b); `payload` lists the payload types in order (empty for a unit variant).
- Elements of the slices returned by `fields_of`, `variants_of`, `params_of` are in declaration order, which is stable across builds and targets.

## 4. Requirements

None declared, none satisfied.

## 5. Functions and methods

All functions are `fn @`; the argument of a `T: type` parameter is received as syntax and resolved on demand (`language.md` §2.2, Q118): resolving it may check the declaration of that type first. A `T: type` argument that is itself a `type`-typed parameter of the calling `fn @` is passed as its value, not as the syntax of the name (`rules.md` §B.1, decided 2026-12-04). Every function below also fails with E308 when an argument is of the wrong kind (a value where a type is required) and with E606 when resolving the argument leads back to the expansion that asked (`language.md` §2.2). Failures reported "by `meta`" use the codes of §6 (E607 for reflection misuse, E609 for `sizeof`/`alignof`/`offset_of` of an abstract type, E610 to E613 for `embed`, E601 for `static_assert`), each with a message naming the function, the argument and the reason (L-meta-7).

### 5.1 Type queries

```
pub fn @kind_of(T: type) -> TypeKind;
pub fn @type_name(T: type) -> str(static);
pub fn @offset_of(T: type, field: ident) -> usize;
```

- `kind_of(T)`: the outermost constructor of the fully resolved `T` (aliases are transparent, `generics.md` §3). Total on every type.
- `type_name(T)`: the SafeC spelling of `T` as diagnostics print it, without the declaring unit: `i32`, `str(static)`, `Vec(u8)`, `Pair(i32, ref(_, str))`, `Shape`. Plain `str(static)` value, usable in messages and in generated text. It is deterministic and independent of the import alias used at the call. Two distinct types can have the same name in different units; do not use it as an identity (L-meta-5).
- `offset_of(T, f)`: the byte offset of field `f` in the struct `T`, a `usize` constant from the layout model of `std/target`, under the C struct rules of the target (`language.md` §14.3: fields are never reordered). `T` must be a concrete struct and `f` one of its fields (else E607); an abstract `T` is E609. Like every compile-time-evaluated `sizeof` and `alignof`, a use of `offset_of` carries a layout check into the C output (§8).
- **Size and alignment are not functions of this module (Q146).** `sizeof(T)` and `alignof(T)` are language forms (`language.md` §7.1): lowered to C `sizeof(T')` and `SC_ALIGNOF(T')` per instantiation in run-time code, and, in compile-time positions (array length, `when`, `eval`, top-level `const`), taken from the layout model of `std/target` for a concrete `T` (an abstract `T` there is E609). They are usable inside `fn @` code like any expression. The layout rules (fields never reordered, enums a tag plus union, `[0]T` and a field-less struct size 1, a slice a pointer and a `usize`, a trait object two pointers, a closure its lowered struct, `void` size 0) are in `language.md` §7.1 and §14.3 (L-meta-2, L-meta-6).

### 5.2 Structure queries

```
pub fn @fields_of(T: type) -> []Field;
pub fn @variants_of(T: type) -> []Variant;
pub fn @params_of(T: type) -> []Param;
```

- `fields_of(T)`: the fields of a `struct` in declaration order, with their types. `T` is a struct (concrete, or a generic struct named without arguments, §5.5). A tuple, a union, an enum, a primitive or an opaque type is E607 (the tuple case, which has no field names, is L-meta-5). **Visibility (`language.md` §6.6, E204 for patterns):** in the unit that declares `T` all fields are returned; in any other unit only `pub` fields, and `is_pub` is `true` for them; a generated access to a private field from another unit would be E204 anyway.
- `variants_of(T)`: the variants of an `enum` (plain or tagged, including the prelude `Option` and `Result`) in declaration order, with payload types. E607 when `T` is not an enum.
- `params_of(T)`: the compile-time parameters (`T: type`, `a: lifetime`, `const n: U`) of a generic declaration named without arguments, in declaration order; the empty slice for a non-generic type. For a concrete instantiation (`Pair(i32, str(static))`) it returns the empty slice and `fields_of` returns the instantiated field types.

These calls evaluate at Step 3 on the declaration as it stands when they run; a type declared later in the unit is not yet parsed (items are processed in source order, `language.md` §3.2), which is E607 (E200 from resolution): put the call after the declaration.

### 5.3 Assertions

```
pub fn @static_assert(cond: expr, msg: str) -> token;
```

- `static_assert(cond, msg)` is sugar for `when (!cond) { error(msg) }` (Q147). `cond` is an unevaluated `expr`; the function runs `eval(cond)` under the fuel budget (`language.md` §3.5). It must be a `bool`. If true the call expands to nothing (an empty item or statement: the result is an empty `token`, parsed in the category the context requires). If false it stops compilation with E601 whose message is `msg` followed by the source text of `cond` (`meta.text_of`, §5.6) and its span. A `cond` with no compile-time value, or one that is not a `bool`, is E511; a float in `cond` is E603 (`language.md` §3.2). `msg` must be a compile-time `str`.
- There is no `compile_error`: the prelude `error(msg)` (`language.md` §3.1) stops compilation with E601 and `msg` (L-meta-3).

`static_assert` is usable wherever a compile-time call is: at item level and as a statement in a block, including the taken branches of `when`:

```
meta.static_assert(sizeof(Header) == 16, "Header must be 16 bytes");
```

An untaken `when` branch is not parsed, so a `static_assert` there does not run (`language.md` §3.4).

### 5.4 Embedding files

```
pub fn @embed(path: expr) -> expr;
pub fn @embed_str(path: expr) -> expr;
```

`embed("rel/path.bin")` reads a file at compile time and yields a compile-time constant of type `[N]u8`, where `N` is the file's length in bytes. `embed_str("rel/path.txt")` yields a `str(static)` over the same bytes. The argument is evaluated with `eval`: a string literal or any compile-time `str`; one with no compile-time value is E511. The result is an `expr` node holding the bytes (not a token list of N literals), so a large file costs no per-byte fuel (L-meta-1). Usable wherever a compile-time constant of its type is: a `const` initializer (`const LOGO = meta.embed("logo.bin");`, the type is inferred), `.len`, an array length, a `match` on its bytes.

- **Compiler-known and the I/O rule (Q145).** `meta.embed` and `meta.embed_str` are known to the compiler by identity, and no other compile-time function reads files; they are not core builtins and reserve no prelude name (Q86). The files a compilation reads are its sources, the interfaces of imported units, headers named by `cinclude`, and the files these two functions name (`language.md` §3.2).
- **Search and sandbox (`spec/stdlib.md` §5, G6).** A relative path is resolved against the roots in this order: the directory of the file that contains the **outermost call in run-time code** (the unit whose output holds the bytes; the dependency is recorded in that unit's interface), then the `-I` directories in the order given; never the system directories. An absolute path, or a path whose resolution (after `..` and symlinks) leaves every permitted root, is E611 unless the directory is permitted explicitly with `--embed-allow=DIR`, repeatable, the only escape. Only **regular files** are read: symlinks are followed, and the target must be a regular file inside a permitted root, else E612. A file that cannot be found or read is E610.
- **Reproducibility and staleness.** The unit's interface records, for each embedded file, its resolved path relative to its search root, its length and its SHA-256 hash (`spec/stdlib.md` §5; `modules-and-tooling.md` §5). When the compiler checks that an interface is current, it re-resolves each recorded embed and compares the resolved root, the relative path and the hash (the same rule as for `include`, defined once in `modules-and-tooling.md` §5); a difference or a missing file makes the unit **stale** like a changed source (`language.md` §2.1), so the unit is recompiled and, through the interface-hash rule, so are the units that import it. A tool may skip rehashing when size and modification time match; the cache is unobservable.
- **Across units.** A constant defined by `embed` is emitted once, by the defining unit, as a C static array. Its interface carries the type `[N]u8`, the embed record (path, length, hash) and a reference; an importer that needs the contents at compile time reads the recorded file and checks the hash, and a mismatch means the defining unit is stale.
- **Limit.** A file larger than the embed limit is E613. The limit is `--embed-max=BYTES`, default 16 MiB, applied **per file**; there is no total limit per unit.
- **Content.** No validation: `embed_str` does not require UTF-8 (a `str` is bytes, Q14); it may contain NUL, since a `str` has an explicit length (`language.md` §4.4). `embed` gives the raw bytes. An `embed_utf8` that checks UTF-8 is deferred (Annex B of `language.md`).

### 5.5 Generic declarations

When the argument of `fields_of`, `variants_of` or `params_of` is the name of a generic `struct` or `enum` written without arguments (`derive_eq(Pair)`), the result describes the declaration: field and payload types are the declared types and may mention the parameters (`kind_of` of such a type is `Param`), and `params_of` lists them. Used in the checked-once model of generics (`generics.md` §1), this lets a `fn @` emit a generic `satisfy(...)` over the declaration instead of one per instantiation (`rules.md` §B.5). With arguments (`Pair(i32, bool)`) the result describes that instantiation.

### 5.6 Call-site positions and source text (Q153)

```
pub fn @column() -> u32;
pub fn @text_of(e: token) -> str(static);
```

- `file()` and `line()` are prelude compile-time calls (`language.md` §3.1); `column()` is this module's. All three denote the position of the **outermost call in run-time code** of the expansion that produced them, or their own position when no expansion produced them (`language.md` §3.5). `file()` is `str(static)`, the path relative to its search root with `/` separators, never absolute; `line()` and `column()` are `u32`. `column()` is the 1-based UTF-8 byte offset within the line, the unit of compiler diagnostic columns (`language.md` §15.1): a tab counts as one byte, and CRLF and LF files give the same columns. The definition position of a macro is obtained with a top-level `const DEF_LINE = line();` spliced as `$DEF_LINE`; there is no `call_file` or `call_line`.
- `text_of(e)`: the source bytes of the node from the start of its first token to the end of its last, with comments removed and each maximal run of whitespace replaced by one space. A node with no source text (built in a quote) gives its tokens joined by single spaces; a mixed node is rendered piecewise. It is the condition text of `assert`-style macros; tests compare such messages by substring, since messages are not an API.
- `Location { file, line, col }` (§3) is what a `fn @` front-end builds from these three calls and passes to a run-time library function, because a plain function cannot see its caller (there is no `track_caller` in v1): `ErrObj.new_at(code, msg, at)`, `Logger.emit(level, at, ...)`, `log.info(...)`, `error.here(code, msg)`.

## 6. Errors

`std/meta` declares no error type; it reports compile-time diagnostics from `language.md` §15.2:

| Code | Raised when |
|---|---|
| E601 | `static_assert` false (`error(msg)` called) |
| E607 | reflection misuse: `fields_of` of a non-struct, `variants_of` of a non-enum, `offset_of` of a non-field, a query on a type not yet declared at the call |
| E608 | a compile-time-only type (`Field`, `Variant`, `Param`, `type`, ...) used at run time |
| E609 | `offset_of` (or `sizeof`/`alignof`) of an abstract type in a compile-time position |
| E610 | `embed`/`embed_str`: file not found or unreadable |
| E611 | `embed`/`embed_str`: path outside the permitted roots (sandbox escape) |
| E612 | `embed`/`embed_str`: the target is not a regular file |
| E613 | `embed`/`embed_str`: file larger than `--embed-max` |
| E408 | the C layout check of a compile-time `sizeof`/`alignof`/`offset_of` failed (§8) |
| E511 | `eval` of `cond` or `path` with no compile-time value, or a `static_assert` condition that is not a `bool` |
| E600 | the fuel budget ran out while evaluating an argument |
| E603 | a float in `cond` or in the argument of a `meta` call |
| E606 | resolving the type argument needs the output of the expansion that asked (for example `sizeof(S)` in an array length inside `S`) |
| E308 | an argument of the wrong kind |
| E200 | the named type does not exist |

## 7. Safety

No `unsafe` and no `unsafe satisfy`. `std/meta` produces constants and syntax only. Layout queries are the one place where compile-time and C-compile-time facts could diverge (a wrong compile-time `sizeof` used in `unsafe` pointer arithmetic would be undefined behaviour in `unsafe` code); that is why every compile-time-evaluated `sizeof`, `alignof` and `offset_of` that reaches the output carries a C99 layout check (§8) and why a layout model that does not match the C compiler fails the build (E408) instead of miscompiling. `embed` can read arbitrary files at compile time; the sandbox (§5.4) is the only protection and is on by default. Tokens produced for `quote` carry the safety context of the quote that wrote them; `std/meta` writes no `unsafe` block (`language.md` §3.5, Q58).

## 8. C lowering and platform

The module emits no run-time code and no C definitions: its functions run only in the interpreter, on the host that runs the compiler, never on the target (`spec/stdlib.md` §5). Their results are constants and syntax already folded into the generated code.

- **Layout checks (Q146).** For each compile-time-evaluated `sizeof(T)`, `alignof(T)` and `offset_of(T, f)` whose value is used in generated code, the C output includes, in the same unit, a C99 compile-time check that fails with a negative array size if the C compiler disagrees: `typedef char sc_layout_chk_N[(sizeof(T') == V) ? 1 : -1];` and, for alignment and offsets, the `SC_ALIGNOF(T')` and `offsetof(T', f)` equivalents (`<stddef.h>`, C99 7.17). `_Static_assert` and `_Alignof` are C11 and are not used. The driver maps a failing check to E408, which names the type, the target and both values. The checks have no run-time effect. A run-time `sizeof` needs no check: it is the C `sizeof` itself.
- **`embed`.** A `[N]u8` constant lowers to a `static const` array of `uint8_t` initialised from the bytes (`language.md` §4.3: an array lowers to a struct holding a C array); `embed_str` to a `str(static)` over a string literal or a `static const` byte array (`language.md` §4.4). C99 guarantees objects of only 65535 bytes (5.2.4.1), so a very large embed may exceed a minimal implementation's limits; common compilers accept more. The build report lists each embedded file with its size and hash.
- **Freestanding targets.** Unaffected: nothing runs on the target and no file system is needed on it.

## 9. Examples

Layout assertion and a field walk:

```
use meta = include("std/meta.sc");

struct Header { magic: u32, len: u32, flags: u16, kind: u8 }

meta.static_assert(sizeof(Header) <= 16, "Header grew past one cache half-line");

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
when (target.PTR_BITS == 64) { meta.static_assert(sizeof(usize) == 8, "usize must be 64 bits"); }
```

## 10. Open questions

- **L-meta-1: `embed` is both specified and "not part of the language".** **Resolved (Q145):** `embed`/`embed_str` stay in `std/meta` and are known to the compiler by identity; Q20 is amended to "not a core builtin, specified in `std/meta`"; the I/O rule, sandbox (`--embed-allow`, regular files only), staleness re-resolution, cross-unit records and per-file `--embed-max` are in §5.4 and `modules-and-tooling.md` §5.
- **L-meta-2: `size_of(T)` against the reserved `sizeof`.** **Resolved (Q146):** `sizeof(T)` and `alignof(T)` are language forms and `meta.size_of`/`meta.align_of` are dropped; the layout model comes from `std/target`, and every compile-time-evaluated use carries a C layout check, E408 on disagreement (§5.1, §8).
- **L-meta-3: `static_assert`/`compile_error` against `error`.** **Resolved (Q147):** `compile_error` is dropped; `static_assert` is sugar for `when (!cond) { error(msg) }`, failure E601 (§5.3).
- **L-meta-4: bodiless `fn @`.** **Resolved (Q147):** an `fn`/`fn @` declared with `;` is an intrinsic declaration, legal only in a compiler-provided unit (prelude, `std/meta`, `std/target`), E116 elsewhere; the declared signature is normative (§2, `language.md` §3.1, `grammar.md` §2.3).
- **L-meta-5: reflection coverage.** Not specified here: tuples (positional, no field names; `fields_of` is an error), `type_name` qualified with the declaring unit for identity, reflection on function signatures, attributes or doc comments, `satisfies(R, T)`. Recommendation: defer; derive needs only structs and enums. A qualified `type_name_full` is the first to add if diagnostics need it.
- **L-meta-6: abstract `T` in a generic body.** **Resolved (Q146):** `sizeof(T)` and `alignof(T)` with abstract `T` in a generic body are run-time uses, lowered per instantiation to C `sizeof(T')`, and work; in a compile-time position an abstract `T` is E609. `fields_of(T)` with an abstract `T` still cannot run (no re-expansion, `language.md` §2.2, §9.8).
- **L-meta-7: diagnostic codes.** **Resolved (Q147, Q145, Q146):** E607 reflection misuse, E608 compile-time-only type at run time, E609 `sizeof`/`alignof`/`offset_of` of an abstract type in a compile-time position, E610 to E613 the four `embed` errors, E408 layout-model disagreement (`language.md` §15.2; §6).
- **L-meta-8: compile-time-only struct types.** **Resolved (Q147):** `language.md` §3.2 states that a struct, enum, tuple or array that contains a `type`, `token` or `prop` at any depth is compile-time-only and may be declared anywhere.
