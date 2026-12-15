# std/meta: compile-time reflection and syntax helpers

Date: 2026-12-05
Status: Candidate (proposal until the user approves it)
Tier: compile-time (`spec/stdlib.md` §5; runs in Step 3 on demand, `language.md` §2.2; zero run-time cost)
Anchor: none. Constrained by `language.md` §3.1 (compile-time calls, `error`, intrinsic declarations), §3.2 (compile-time values, compile-time-only types), §3.3 (`include` search), §3.5 (tokens, quote, `eval`, call-site positions), §7.1 (`sizeof`, `alignof`), §2.2 (on-demand expansion, E606), Q99, Q110, Q118, Q145, Q146, Q147, Q152, Q153, Q167, Q168 (`spec/comptime-requirements.md`)
Depends on: none (prelude `type`, `token`, `expr`, `ident`, `str`, `eval`, `error`)
Replaces: `offsetof` tricks, `_Static_assert`, `#error`, X-macro field tables, `xxd -i` / `#embed` for data files (C `sizeof` and `_Alignof` are the language forms `sizeof` and `alignof`, `language.md` §7.1)

## 1. Purpose and scope

`std/meta` gives `comptime fn` code a view of types and of the build. A `comptime fn` (a syntax macro, `language.md` §9.8) cannot otherwise ask what fields a struct has or what a file contains. The module provides: type queries (`kind_of`, `type_name`, `offset_of`), structure queries (`fields_of`, `variants_of`, `params_of`, `uses_param`), a compile-time assertion (`static_assert`), data embedding (`embed`, `embed_str`), call-site information (`column`, `text_of`, `Location`), a small compile-time string and identifier facility (`concat`, `to_text`, `to_hex`, `bytes`, `from_bytes`, `ident`, §5.7, Q168), and inspection of syntax nodes (`token_kind`, `children`, `ident_text`, `literal_text`, §5.8, Q168). The size and alignment of a type are the language forms `sizeof(T)` and `alignof(T)` (`language.md` §7.1, Q146), not functions of this module. `std/derive` is built on it.

It does not: evaluate an argument's syntax implicitly (the syntax of an argument is read with §5.6 and §5.8; `type_of(e)` returns the checked type of a value expression, Q199, and is the only way to learn that type at compile time; a value is not otherwise observable); format or compute floats (Q46, CR-2 is deferred); give run-time type information (design rule 5; the one exception is `Dyn`, `spec/dyn.md` §5); allow a generic body to branch on its type parameter (generics are checked once at definition, Q99: a `comptime fn` runs at expansion, not at instantiation, `language.md` §9.8); create declarations (that is `quote`); read the environment or run programs (only `embed` reads a file).

**Relationship to the language documents.**
- `sizeof(T)` and `alignof(T)` are language forms (`language.md` §1.4, §7.1, Q146); this module has no `size_of` or `align_of` (L-meta-2).
- `error("msg")` already stops compilation with E601 (`language.md` §3.1). `static_assert` is sugar for `when (!cond) { error(msg) }`; there is no `compile_error` (L-meta-3).
- `requirements.md` Q20 is amended by Q145: `embed` is not a core builtin; it is provided by this module and specified in §5.4 (L-meta-1).
- Aggregates follow the C rules of the target (`language.md` §14.3). The compiler needs the sizes and alignments of C's integer and pointer types for the build's target; they come from the target configuration that `std/target` exposes and that the build passes to both compilers (Q67).

## 2. Import

```
use meta = include(std/meta.sc);
```

Every item is `pub`. Compile-time functions are called like ordinary functions, `meta.fields_of(Point)` (the old `@` sigil is only the deprecated alias `fn @name`, `language.md` §3.1, Q20). After the import the names `Field`, `Variant`, `Param`, `TypeKind`, `ParamKind`, `TokenKind`, `Location` and the functions of §5 are in scope under `meta.`.

**Declaration convention (Q147).** The functions of §5 are compiler intrinsics: their behaviour needs the compiler's symbol table, so they have no SafeC body. They are written as `pub comptime fn name(params) -> R;`, an intrinsic declaration (`language.md` §3.1, `grammar.md` §2.3), which is legal because `std/meta` is a compiler-provided unit (`modules-and-tooling.md` §5). The compiler binds each declaration by unit and name, the declared signature is normative and type-checked, and a declaration the compiler does not implement is an error when the unit is built (L-meta-4). The unit keeps an interface and a hash like every unit; helpers that are not intrinsics are ordinary SafeC beside the declarations.

## 3. Types

`Field`, `Variant` and `Param` hold a `type` or an `ident`, so they are compile-time-only types, like `type`, `token` and `prop` (`language.md` §3.2, Q147): they have no C layout, are never lowered, are trivially `Copy` with no `Drop`, `Send` or `Sync`, and a run-time use of one (a `var`, a run-time parameter or result, a field of a run-time type, an allocation, `sizeof`) is E608. A struct of compile-time values may hold a `type` (L-meta-8). `TypeKind`, `ParamKind` and `TokenKind` are plain enums, and `Location` (below) holds only run-time values and is an ordinary type; the others may be built from compile-time values (`language.md` §3.2: struct, enum variant, fixed array, read-only slice built from compile-time values; `type`, `ident` and `str` are compile-time values).

```
pub enum TypeKind {
    Bool, Int, Float, Char, Str, Array, Slice, Tuple,
    Ptr, Own, Gc, Ref, Mut, Fn, DynRef, DynMut, DynOwn,
    Struct, PlainEnum, TaggedEnum, Union, Opaque, Param
}
pub enum ParamKind { Type, Lifetime, Const }
pub enum TokenKind {
    Ident, Literal, Keyword, Punct, Group,
    Expr, Stmt, Decl, Type, Pattern, Block
}

pub struct Field   { pub name: str(static), pub id: ident, pub ty: type, pub index: usize, pub is_pub: bool }
pub struct Variant { pub name: str(static), pub id: ident, pub tag: usize, pub value: u64, pub payload: []type }
pub struct Param   { pub name: str(static), pub id: ident, pub kind: ParamKind }
pub struct Location { pub file: str(static), pub line: u32, pub col: u32 }
```

`Location` (Q153) is declared once here and reused by `std/errobj`, `std/test` and `std/log`; `file` is the path relative to its search root, `line` and `col` are 1-based (§5.6). `Field.is_pub` is named so because `pub` is a reserved word.

- `Int` covers every integer type of §4.1, `usize`, `isize` and the `c_*` types; `Float` covers `f32` and `f64`. `Opaque` is an `extern "C"` opaque type (`language.md` §13.3). `Param` is an abstract type parameter of a generic declaration (only seen when reflecting on a generic declaration, §5.5). Owner, borrow and closure constructors map to `Own`, `Gc`, `Ref`, `Mut`, `Fn`, `Ptr`, `DynRef`, `DynMut`, `DynOwn` and `Slice`/`Array`/`Str`.
- `TokenKind` (Q168) is the category of a syntax node, closed and small; its members are defined in §5.8. `Expr`, `Stmt`, `Decl`, `Type` and `Ident` are the refinements of `language.md` §3.5; `Pattern` and `Block` are its other result kinds; `Literal`, `Keyword`, `Punct` and `Group` are the lexical and token-tree nodes of `grammar.md`.
- `Field.name` is the declared name; `id` is the same name as an `ident` token, to be spliced as `$id` in a quote (`language.md` §1.5). `Field.index` is the zero-based declaration position. `Variant.tag` is the declaration index (from 0). `Variant.value` is the variant's discriminant (Q200): the integer it converts to with `as`, as the bit pattern at the width of the underlying type, sign-extended for a signed type; for an enum without written discriminants it equals `tag`.
- Elements of the slices returned by `fields_of`, `variants_of`, `params_of` are in declaration order, which is stable across builds and targets.

## 4. Requirements

None declared, none satisfied.

## 5. Functions and methods

All functions are `comptime fn`; the argument of a `T: type` parameter is received as syntax and resolved on demand (`language.md` §2.2, Q118): resolving it may check the declaration of that type first. A `T: type` argument that is itself a `type`-typed parameter of the calling `comptime fn` is passed as its value, not as the syntax of the name (`rules.md` §B.1, decided 2026-12-04). Every function below also fails with E308 when an argument is of the wrong kind (a value where a type is required) and with E606 when resolving the argument leads back to the expansion that asked (`language.md` §2.2). Failures reported "by `meta`" use the codes of §6 (E607 for reflection misuse, E609 for `sizeof`/`alignof`/`offset_of` of an abstract type, E610 to E613 for `embed`, E601 for `static_assert`), each with a message naming the function, the argument and the reason (L-meta-7).

### 5.1 Type queries

```
pub comptime fn kind_of(T: type) -> TypeKind;
pub comptime fn type_name(T: type) -> str(static);
pub comptime fn offset_of(T: type, field: ident) -> usize;
```

- `kind_of(T)`: the outermost constructor of the fully resolved `T` (aliases are transparent, `generics.md` §3). Total on every type.
- `type_name(T)`: the SafeC spelling of `T` as diagnostics print it, without the declaring unit: `i32`, `str(static)`, `Vec(u8)`, `Pair(i32, ref(_, str))`, `Shape`. Plain `str(static)` value, usable in messages and in generated text. It is deterministic and independent of the import alias used at the call. Two distinct types can have the same name in different units; do not use it as an identity (L-meta-5).
- `offset_of(T, f)`: the byte offset of field `f` in the struct `T`, a `usize` constant from the layout model of `std/target`, under the C struct rules of the target (`language.md` §14.3: fields are never reordered). `T` must be a concrete struct and `f` one of its fields (else E607); an abstract `T` is E609. Like every compile-time-evaluated `sizeof` and `alignof`, a use of `offset_of` carries a layout check into the C output (§8).
- **Size and alignment are not functions of this module (Q146).** `sizeof(T)` and `alignof(T)` are language forms (`language.md` §7.1): lowered to C `sizeof(T')` and `SC_ALIGNOF(T')` per instantiation in run-time code, and, in compile-time positions (array length, `when`, `eval`, top-level `const`), taken from the layout model of `std/target` for a concrete `T` (an abstract `T` there is E609). They are usable inside `comptime fn` code like any expression. The layout rules (fields never reordered, enums a tag plus union, `[0]T` and a field-less struct size 1, a slice a pointer and a `usize`, a trait object two pointers, a closure its lowered struct, `void` size 0) are in `language.md` §7.1 and §14.3 (L-meta-2, L-meta-6).

### 5.2 Structure queries

```
pub comptime fn fields_of(T: type) -> []Field;
pub comptime fn variants_of(T: type) -> []Variant;
pub comptime fn underlying_of(E: type) -> type;                              // (new, Q200)
pub comptime fn params_of(T: type) -> []Param;
pub comptime fn uses_param(T: type, P: Param) -> bool;                       // (new, Q178)
```

- `fields_of(T)`: the fields of a `struct` in declaration order, with their types. `T` is a struct (concrete, or a generic struct named without arguments, §5.5). A tuple, a union, an enum, a primitive or an opaque type is E607 (the tuple case, which has no field names, is L-meta-5). **Visibility (`language.md` §6.6, E204 for patterns):** in the unit that declares `T` all fields are returned; in any other unit only `pub` fields, and `is_pub` is `true` for them; a generated access to a private field from another unit would be E204 anyway.
- `underlying_of(E)` (Q200): the underlying type `T` of an `enum E: T`; E607 for an enum declared without `: T` or a type that is not an enum.
- `variants_of(T)`: the variants of an `enum` (plain or tagged, including the prelude `Option` and `Result`) in declaration order, with payload types. E607 when `T` is not an enum.
- `params_of(T)`: the compile-time parameters (`T: type`, `a: lifetime`, `const n: U`) of a generic declaration named without arguments, in declaration order; the empty slice for a non-generic type. For a concrete instantiation (`Pair(i32, str(static))`) it returns the empty slice and `fields_of` returns the instantiated field types.
- `uses_param(T, P)` (Q178): `true` when the type `T` mentions the type parameter `P` (an element of `params_of` of a generic declaration, `kind` `Type`) at any depth: as a type argument, behind `ref`, `ptr`, `own` or `gc`, in an array, slice or tuple element, or in a function type. It is a pure query on the syntax of `T` (no instantiation, no `where` clauses followed), it is `false` for a phantom parameter and for any `P` that is not a type parameter, and it is evaluated at Step 3 like the other queries. `std/derive` uses it to constrain exactly the parameters that some field type mentions (`derive.md` §5.0).

These calls evaluate at Step 3 on the declaration as it stands when they run; a type declared later in the unit is not yet parsed (items are processed in source order, `language.md` §3.2), which is E607 (E200 from resolution): put the call after the declaration.

### 5.3 Assertions

```
pub comptime fn static_assert(cond: expr, msg: str) -> token;
pub comptime fn assert(cond: expr, msg: str) -> token;
```

`assert` is the same intrinsic under the name a library exports; both return
the empty token, so either expands to nothing where it stands (ISS-147).

- `static_assert(cond, msg)` is sugar for `when (!cond) { error(msg) }` (Q147). `cond` is an unevaluated `expr`; the function runs `eval(cond)` under the fuel budget (`language.md` §3.5). It must be a `bool`. If true the call expands to nothing (an empty item or statement: the result is an empty `token`, parsed in the category the context requires). If false it stops compilation with E601 whose message is `msg` followed by the source text of `cond` (`meta.text_of`, §5.6) and its span. A `cond` with no compile-time value, or one that is not a `bool`, is E511; a float in `cond` is E603 (`language.md` §3.2). `msg` must be a compile-time `str`.
- There is no `compile_error`: the prelude `error(msg)` (`language.md` §3.1) stops compilation with E601 and `msg` (L-meta-3).

`static_assert` is usable wherever a compile-time call is: at item level and as a statement in a block, including the taken branches of `when`:

```
meta.static_assert(sizeof(Header) == 16, "Header must be 16 bytes");
```

An untaken `when` branch is not parsed, so a `static_assert` there does not run (`language.md` §3.4).

A `comptime fn` returning a `token` refinement expands **where the call stands**, and a call written as a statement is no exception: `require_expr(x);` runs the macro and expands its result in statement position, so an empty token becomes *zero* statements and a `-> stmt` quote becomes the statements it holds. A call in statement position must not be routed through the expression-position build (`E605: ... produced no expression` was that bug, fixed under ISS-147). Calls in item position, expression position and the branches of `when` behave as before.

### 5.4 Embedding files

```
pub comptime fn embed(path: expr) -> expr;
pub comptime fn embed_str(path: expr) -> expr;
```

`embed("rel/path.bin")` reads a file at compile time and yields a compile-time constant of type `[N]u8`, where `N` is the file's length in bytes. `embed_str("rel/path.txt")` yields a `str(static)` over the same bytes. The argument is evaluated with `eval`: a string literal or any compile-time `str`; one with no compile-time value is E511. The result is an `expr` node holding the bytes (not a token list of N literals), so a large file costs no per-byte fuel (L-meta-1). Usable wherever a compile-time constant of its type is: a `const` initializer (`const LOGO = meta.embed("logo.bin");`, the type is inferred), `.len`, an array length, a `match` on its bytes.

- **Compiler-known and the I/O rule (Q145).** `meta.embed` and `meta.embed_str` are known to the compiler by identity, and no other compile-time function reads files; they are not core builtins and reserve no prelude name (Q86). The files a compilation reads are its sources, the interfaces of imported units, headers named by `cinclude`, and the files these two functions name (`language.md` §3.2).
- **Search and sandbox (`spec/stdlib.md` §5, G6).** A relative path is resolved against the roots in this order: the directory of the file that contains the **outermost call in run-time code** (the unit whose output holds the bytes; the dependency is recorded in that unit's interface), then the `-I` directories in the order given; never the system directories. An absolute path, or a path whose resolution (after `..` and symlinks) leaves every permitted root, is E611 unless the directory is permitted explicitly with `--embed-allow=DIR`, repeatable, the only escape. Only **regular files** are read: symlinks are followed, and the target must be a regular file inside a permitted root, else E612. A file that cannot be found or read is E610.
- **Reproducibility and staleness.** The unit's interface records, for each embedded file, its resolved path relative to its search root, its length and its SHA-256 hash (`spec/stdlib.md` §5; `modules-and-tooling.md` §5). When the compiler checks that an interface is current, it re-resolves each recorded embed and compares the resolved root, the relative path and the hash (the same rule as for `include`, defined once in `modules-and-tooling.md` §5); a difference or a missing file makes the unit **stale** like a changed source (`language.md` §2.1), so the unit is recompiled and, through the interface-hash rule, so are the units that import it. A tool may skip rehashing when size and modification time match; the cache is unobservable.
- **Across units.** A constant defined by `embed` is emitted once, by the defining unit, as a C static array. Its interface carries the type `[N]u8`, the embed record (path, length, hash) and a reference; an importer that needs the contents at compile time reads the recorded file and checks the hash, and a mismatch means the defining unit is stale.
- **Limit.** A file larger than the embed limit is E613. The limit is `--embed-max=BYTES`, default 16 MiB, applied **per file**; there is no total limit per unit.
- **Content.** No validation: `embed_str` does not require UTF-8 (a `str` is bytes, Q14); it may contain NUL, since a `str` has an explicit length (`language.md` §4.4). `embed` gives the raw bytes. An `embed_utf8` that checks UTF-8 is deferred (Annex B of `language.md`).

### 5.5 Generic declarations

When the argument of `fields_of`, `variants_of` or `params_of` is the name of a generic `struct` or `enum` written without arguments (`derive_eq(Pair)`), the result describes the declaration: field and payload types are the declared types and may mention the parameters (`kind_of` of such a type is `Param`), and `params_of` lists them. Used in the checked-once model of generics (`generics.md` §1), this lets a `comptime fn` emit a generic `satisfy(...)` over the declaration instead of one per instantiation (`rules.md` §B.5). With arguments (`Pair(i32, bool)`) the result describes that instantiation.

### 5.6 Call-site positions and source text (Q153)

```
pub comptime fn column() -> u32;
pub comptime fn text_of(e: token) -> str(static);
```

- `file()` and `line()` are prelude compile-time calls (`language.md` §3.1); `column()` is this module's. All three denote the position of the **outermost call in run-time code** of the expansion that produced them, or their own position when no expansion produced them (`language.md` §3.5). `file()` is `str(static)`, the path relative to its search root with `/` separators, never absolute; `line()` and `column()` are `u32`. `column()` is the 1-based UTF-8 byte offset within the line, the unit of compiler diagnostic columns (`language.md` §15.1): a tab counts as one byte, and CRLF and LF files give the same columns. The definition position of a macro is obtained with a top-level `const DEF_LINE = line();` spliced as `$DEF_LINE`; there is no `call_file` or `call_line`.
- `text_of(e)`: the source bytes of the node from the start of its first token to the end of its last, with comments removed and each maximal run of whitespace replaced by one space. A node with no source text (built in a quote) gives its tokens joined by single spaces; a mixed node is rendered piecewise. It is the condition text of `assert`-style macros; tests compare such messages by substring, since messages are not an API.
- `Location { file, line, col }` (§3) is what a `comptime fn` front-end builds from these three calls and passes to a run-time library function, because a plain function cannot see its caller (there is no `track_caller` in v1): `ErrObj.new_at(code, msg, at)`, `Logger.emit(level, at, ...)`, `log.info(...)`, `errobj.here(code, msg)`.

### 5.7 Compile-time strings and identifiers (Q168, CR-1)

```
pub comptime fn concat(parts: ...expr) -> str(static);
pub comptime fn to_text(v: expr) -> str(static);
pub comptime fn to_hex(v: expr) -> str(static);
pub comptime fn bytes(s: str) -> expr;
pub comptime fn from_bytes(b: expr) -> str(static);
pub comptime fn ident(s: str) -> ident;
```

A small facility for building names and text in compile-time code; it is not the run-time `std/str`. Like every compile-time call it is usable only in compile-time code: `comptime fn` bodies, `eval`, `when` conditions, and the initialiser of a top-level `const` that is evaluated at compile time (`language.md` §3.1). The results are values of the compile-time subset (`str`, `[N]u8`, `ident`); no float ever enters or leaves it (Q46, §6).

- `concat(parts...)`: the bytes of the parts joined in order. It is the one concatenation form: a variadic `comptime fn` over the rest parameter of Q167 (`...expr`), so `concat("a", x, "c")` takes any number of arguments, zero giving the empty string, and there is no separate two-argument function. Each part is evaluated with `eval` and must be a `str` (E308 otherwise; E511 when it has no compile-time value; E603 for a float). The rest parameter is bound as a `[]expr` inside the intrinsic only; a `comptime fn` that wants to join a computed list builds the string with a loop and `concat(acc, part)`.
- `to_text(v)`: the text of an integer constant in decimal (`-` first for a negative value, no `+`, no leading zeros, `0` for zero), of a `bool` (`true` or `false`), or of a `char` (the UTF-8 encoding of the scalar value, unquoted and unescaped). Any other type is E308; a float is E603.
- `to_hex(v)`: an integer constant in lowercase hexadecimal, without a `0x` prefix and without leading zeros (`0` for zero); a negative value gives `-` followed by the hexadecimal of its magnitude, so the text depends on the value only and not on the width of its type. A `bool`, `char` or other type is E308; a float is E603. Use `concat("0x", to_hex(v))` for a prefixed literal.
- `bytes(s)`: the bytes of `s` as an array constant of type `[N]u8`, where `N` is the length of `s` in bytes (a `str` is bytes, Q14; there is no UTF-8 check and no terminating NUL). `from_bytes(b)` is the inverse: `b` is a compile-time `[N]u8` or `[]u8` (any other type is E308) and the result is a `str(static)` holding the same bytes. No validation: `from_bytes` accepts bytes that are not UTF-8, and a NUL stays in the string (`language.md` §4.4). `from_bytes(bytes(s))` equals `s`.
- `ident(s)`: an `ident` token with the spelling `s`, ready to be spliced as `$name` (the grammar's `splice` takes an identifier, so the result is bound to a name first: `const n = meta.ident(...);` then `$n`; no grammar change). `s` must be a valid `ident` of `grammar.md` §1 (`ident_start { ident_char }`, ASCII letters, digits and `_`, not starting with a digit) and not a reserved word of `language.md` §1.4; otherwise E607, naming the string and the reason (empty, bad character, starts with a digit, reserved word). Contextual words (`where`, `law`, ...) are identifiers and are accepted. The token has no source text; its position is that of the outermost call in run-time code of the expansion (Q153), and its safety context is that of the call site, like a token that arrives through `$x` (`language.md` §3.5, Q58). **Hygiene:** an identifier produced by `meta.ident` and spliced counts as a spliced name (Q152), so a generated item named with it binds in the calling unit, and a spliced binder and a spliced use made from equal spellings match each other within one expansion. A literal name written in the quote stays hygienic. Two `ident` values with the same spelling are the same name within one expansion.

A `comptime fn` may return a computed `str` or a computed `[N]u8`. When the value reaches run-time code, for example through `const S: str = f(...)` or a spliced constant, it is materialised as a **static byte array** (§8, `language.md` §3.2): the `str` has type `str(static)` and **no implicit NUL**; a C string needs `str.cstr(...)` (Q161). A `[N]u8` becomes a static array. There is no length limit beyond fuel.

```
comptime fn eq_name(T: type) -> ident {
    return meta.ident(meta.concat(meta.type_name(T), "_eq"));   // Point_eq
}

comptime fn derive_eq(T: type) -> decl {
    const name = eq_name(T);
    return quote { pub fn $name(a: ref(_, $T), b: ref(_, $T)) -> bool { return true; } };
}
```

All of §5.7 is deterministic: the same arguments give the same bytes on every host, and the functions read nothing but their arguments (no environment, clock, locale or file). **Fuel (`language.md` §3.2):** each call costs one step plus one step per 64 bytes (rounded up) of the string it builds or reads; `bytes` and `from_bytes` pay for the length of the string, and a result is a value, not a token list, so building a long string costs its length and no more. Running out of fuel is E600.

### 5.8 Inspecting syntax (Q168)

```
pub comptime fn token_kind(t: token) -> TokenKind;
pub comptime fn children(t: token) -> []token;
pub comptime fn ident_text(t: token) -> str(static);
pub comptime fn literal_text(t: token) -> str(static);
```

A minimal read-only view of a syntax node, enough to walk a dialect block that arrived as a `token` or `expr` argument and re-emit or translate it (with `text_of` of §5.6, and the strings of §5.7). It is not a full AST API: nodes cannot be built, edited or evaluated by these functions (`quote` builds syntax, `eval` evaluates an `expr`). As with `text_of`, an argument that is itself a variable of a `token` refinement (a parameter, a local, an element of the slice `children` returned) denotes the node it holds. The kind function is named `token_kind` because `kind_of(T: type) -> TypeKind` (§5.1) is taken.

`token_kind(t)` gives the node's category, the first of these that applies:

| `TokenKind` | The node is |
|---|---|
| `Ident` | one identifier token (contextual words included) |
| `Literal` | one literal token: integer, float, duration, character, string, `true`, `false` or `null` (`grammar.md` `literal`) |
| `Keyword` | one reserved word of `language.md` §1.4 that is not a literal |
| `Punct` | one punctuator or operator token |
| `Group` | a token tree: a delimited group `( ... )`, `[ ... ]` or `{ ... }`, or an undelimited sequence of token-tree elements (the value of a `token` argument of several tokens); and a parenthesised expression, which is a `Group` and not an `Expr` |
| `Block` | a parsed block `{ stmt* tail? }` (`grammar.md` `block`) |
| `Expr`, `Stmt`, `Decl`, `Type`, `Pattern` | a parsed node of that category that is none of the above |

The leaf kinds win over the refinement a node was parsed in: an `expr` argument `x` is an `Ident`, `1.5` a `Literal`, `a + b` an `Expr`. `token_kind` is total.

`children(t)` returns the immediate sub-nodes in source order:
- `Ident`, `Literal`, `Keyword`, `Punct`: the empty slice.
- `Group`: its top-level elements, without the delimiters (each element is a leaf or a nested `Group`); `text_of(t)` still starts with the delimiter, which is how a reader tells `(`, `[` and `{` apart.
- `Block`, `Expr`, `Stmt`, `Decl`, `Type`, `Pattern`: the sub-nodes of its production in `grammar.md`, **including the punctuators and keywords between them as `Punct` and `Keyword` leaves**, so that the children cover the node's tokens exactly once and in order; `a + b` has the children `a`, `+`, `b`, and `f(x, y)` has `f` and the `Group` `(x, y)`.

A node is never its own only child. The slice is a compile-time read-only slice of `token`; a child of a refined category (an `expr` operand) has that refinement. **Positions and hygiene (Q113, Q153):** every child keeps the source position, the name-resolution context and the safety context of the token it came from, so `text_of`, `file()`/`line()` and a splice of a child behave as if the child had been written where it was; a child spliced into a quote with `$` obeys the splice rules of `language.md` §3.5 (it keeps the call-site hygiene of the argument it came from).

- `ident_text(t)`: the spelling of an `Ident` node as a `str(static)`. Any other kind is E607.
- `literal_text(t)`: the spelling of a `Literal` node exactly as written (a string literal with its quotes and escapes, a float with its digits and suffix). Any other kind is E607. It is how a generator passes a float literal through as text without evaluating it: reading one is not compile-time float arithmetic, and a float literal read this way is not E603 (CR-2 is deferred, `language.md` Annex B). `text_of` of the same node gives the same bytes; these two functions exist so that a dialect reader checks the kind in the same call.

**Fuel.** `token_kind`, `ident_text` and `literal_text` cost one step (plus one per 64 bytes of text returned); `children` costs one step plus one per child. All are deterministic and read only the node.

**Asking what category a token is (ISS-147).** A macro that receives `e: expr` or `t: token` often has to tell its user *"that is not an expression"* instead of surfacing the compiler's own category diagnostic. Three functions over the `Cat` enum of `language.md` §3.5:

```
pub enum Cat { Expr, Type, Stmt, Decl, Pattern, Block, Ident, Literal, Keyword, Punct, Group }
pub comptime fn category(t: token) -> Cat;
pub comptime fn fits(t: token, c: Cat) -> bool;
pub comptime fn cat_name(c: Cat) -> str(static);
```

`category` reports the token's own category and is **for messages**. `fits` is what a decision must use, because the compiler's compatibility rule is not equality: an identifier fits every category, a block fits an expression, `Decl` and the item-list form fit each other, and a token with no category (a comma-list or a quote body) fits everything — an unknown category is not a mismatch. Writing `category(e) == Cat.Expr` therefore rejects `foo`, which is a perfectly good expression; `fits(e, Cat.Expr)` accepts it. `cat_name` spells a `Cat` for a diagnostic, so a macro can say `error(concat("expected an expression, found ", cat_name(category(e))))` rather than trapping.

The prototype, which is the shape to copy:

```
comptime fn require_expr(t: token) -> bool {
    if !fits(t, Cat.Expr) { error(concat("expected an expression, found ", cat_name(category(t)))); }
    return true;
}
```

These are compile-time reads of syntax: like `token_kind`, they cost one step and do not evaluate their argument. A `Cat` cannot be stored in a run-time value (E608).

```
// leaves of a dialect expression such as `x + 1.5 * y`, one per line;
// the float literal is read as text and never evaluated
comptime fn leaves(t: token) -> str(static) {
    var out: str(static) = "";
    for c in meta.children(t) {
        const k = meta.token_kind(c);
        when (k == meta.TokenKind.Ident)   { out = meta.concat(out, meta.ident_text(c), "\n"); }
        when (k == meta.TokenKind.Literal) { out = meta.concat(out, meta.literal_text(c), "\n"); }
        when (k == meta.TokenKind.Expr)    { out = meta.concat(out, leaves(c)); }
    }
    return out;
}
```

## 6. Errors

`std/meta` declares no error type; it reports compile-time diagnostics from `language.md` §15.2:

| Code | Raised when |
|---|---|
| E601 | `static_assert` false (`error(msg)` called) |
| E607 | reflection misuse: `fields_of` of a non-struct, `variants_of` of a non-enum, `offset_of` of a non-field, a query on a type not yet declared at the call; and (Q168) `ident(s)` with `s` not a valid identifier or a reserved word, `ident_text` of a node that is not an `Ident`, `literal_text` of one that is not a `Literal` |
| E608 | a compile-time-only type (`Field`, `Variant`, `Param`, `type`, ...) used at run time |
| E609 | `offset_of` (or `sizeof`/`alignof`) of an abstract type in a compile-time position |
| E610 | `embed`/`embed_str`: file not found or unreadable |
| E611 | `embed`/`embed_str`: path outside the permitted roots (sandbox escape) |
| E612 | `embed`/`embed_str`: the target is not a regular file |
| E613 | `embed`/`embed_str`: file larger than `--embed-max` |
| E408 | the C layout check of a compile-time `sizeof`/`alignof`/`offset_of` failed (§8) |
| E511 | `eval` of `cond`, `path` or a `concat`/`to_text`/`to_hex`/`from_bytes` argument with no compile-time value, or a `static_assert` condition that is not a `bool` |
| E600 | the fuel budget ran out while evaluating an argument or building a string (§5.7) |
| E603 | a float in `cond` or in the argument of a `meta` call (including `to_text`, `to_hex`, `concat`); reading a float literal with `literal_text` or `text_of` is text, not E603 |
| E606 | resolving the type argument needs the output of the expansion that asked (for example `sizeof(S)` in an array length inside `S`) |
| E308 | an argument of the wrong kind (also: a non-`str` part of `concat`, a non-integer argument of `to_hex`, a `to_text` argument that is not an integer, `bool` or `char`, a `from_bytes` argument that is not a `[N]u8` or `[]u8`) |
| E605 | an argument of the wrong syntax category (a rest-parameter element, Q167) |
| E200 | the named type does not exist |

## 7. Safety

No `unsafe` and no `unsafe satisfy`. `std/meta` produces constants and syntax only. Layout queries are the one place where compile-time and C-compile-time facts could diverge (a wrong compile-time `sizeof` used in `unsafe` pointer arithmetic would be undefined behaviour in `unsafe` code); that is why every compile-time-evaluated `sizeof`, `alignof` and `offset_of` that reaches the output carries a C99 layout check (§8) and why a layout model that does not match the C compiler fails the build (E408) instead of miscompiling. `embed` can read arbitrary files at compile time; the sandbox (§5.4) is the only protection and is on by default. Tokens produced for `quote` carry the safety context of the quote that wrote them; `std/meta` writes no `unsafe` block (`language.md` §3.5, Q58). An `ident` made by `ident` carries the safety context of the call site and cannot grant `unsafe`; `children` returns tokens with the safety context they were written with. The string functions and the inspection functions read nothing outside their arguments (no file, environment, clock or locale), so they add no input to the build and no non-determinism.

## 8. C lowering and platform

The module emits no run-time code and no C definitions: its functions run only in the interpreter, on the host that runs the compiler, never on the target (`spec/stdlib.md` §5). Their results are constants and syntax already folded into the generated code.

- **Layout checks (Q146).** For each compile-time-evaluated `sizeof(T)`, `alignof(T)` and `offset_of(T, f)` whose value is used in generated code, the C output includes, in the same unit, a C99 compile-time check that fails with a negative array size if the C compiler disagrees: `typedef char sc_layout_chk_N[(sizeof(T') == V) ? 1 : -1];` and, for alignment and offsets, the `SC_ALIGNOF(T')` and `offsetof(T', f)` equivalents (`<stddef.h>`, C99 7.17). `_Static_assert` and `_Alignof` are C11 and are not used. The driver maps a failing check to E408, which names the type, the target and both values. The checks have no run-time effect. A run-time `sizeof` needs no check: it is the C `sizeof` itself.
- **`embed`.** A `[N]u8` constant lowers to a `static const` array of `uint8_t` initialised from the bytes (`language.md` §4.3: an array lowers to a struct holding a C array); `embed_str` to a `str(static)` over a string literal or a `static const` byte array (`language.md` §4.4). C99 guarantees objects of only 65535 bytes (5.2.4.1), so a very large embed may exceed a minimal implementation's limits; common compilers accept more. The build report lists each embedded file with its size and hash.
- **Computed strings (Q168).** A `str` or `[N]u8` computed by compile-time code and used at run time lowers like an `embed` result: a `static const` array of `uint8_t` holding the bytes (no terminating NUL), and, for a `str`, a `str(static)` over it (`language.md` §4.4). An empty value lowers to a length-0 `str` over a one-byte array, since C99 has no zero-length arrays. A `pub` constant of this kind is emitted once, by the defining unit, as for `embed` (§5.4 "Across units"). `ident`, `TokenKind` values and token slices are compile-time only and are never lowered.
- **Freestanding targets.** Unaffected: nothing runs on the target and no file system is needed on it.

## 9. Examples

Layout assertion and a field walk:

```
use meta = include(std/meta.sc);

struct Header { magic: u32, len: u32, flags: u16, kind: u8 }

meta.static_assert(sizeof(Header) <= 16, "Header grew past one cache half-line");

comptime fn field_count(T: type) -> usize { return meta.fields_of(T).len; }
const N: usize = field_count(Header);        // 4
```

Embedding data:

```
const FONT = meta.embed("assets/font.bin");           // [N]u8, N = file length
const BANNER: str(static) = meta.embed_str("banner.txt");
meta.static_assert(FONT.len % 8 == 0, "font data must be 8-byte aligned in length");
```

A computed string and a generated public name (Q168):

```
comptime fn banner(name: str, major: u32) -> str(static) {
    return meta.concat("v", meta.to_text(major), " ", name, " 0x", meta.to_hex(255), "\n");
}
const B: str = banner("safec", 2);            // "v2 safec 0xff\n", static bytes, no NUL
const RAW = meta.bytes("ab");                 // [97, 98]: a [2]u8
```

Target-dependent `when` with a reflected size (`std/target`):

```
use target = include(std/target.sc);
when (target.PTR_BITS == 64) { meta.static_assert(sizeof(usize) == 8, "usize must be 64 bits"); }
```

## 10. Open questions

- **L-meta-1: `embed` is both specified and "not part of the language".** **Resolved (Q145):** `embed`/`embed_str` stay in `std/meta` and are known to the compiler by identity; Q20 is amended to "not a core builtin, specified in `std/meta`"; the I/O rule, sandbox (`--embed-allow`, regular files only), staleness re-resolution, cross-unit records and per-file `--embed-max` are in §5.4 and `modules-and-tooling.md` §5.
- **L-meta-2: `size_of(T)` against the reserved `sizeof`.** **Resolved (Q146):** `sizeof(T)` and `alignof(T)` are language forms and `meta.size_of`/`meta.align_of` are dropped; the layout model comes from `std/target`, and every compile-time-evaluated use carries a C layout check, E408 on disagreement (§5.1, §8).
- **L-meta-3: `static_assert`/`compile_error` against `error`.** **Resolved (Q147):** `compile_error` is dropped; `static_assert` is sugar for `when (!cond) { error(msg) }`, failure E601 (§5.3).
- **L-meta-4: bodiless `comptime fn`.** **Resolved (Q147):** an `fn`/`comptime fn` declared with `;` is an intrinsic declaration, legal only in a compiler-provided unit (prelude, `std/meta`, `std/target`), E116 elsewhere; the declared signature is normative (§2, `language.md` §3.1, `grammar.md` §2.3).
- **L-meta-5: reflection coverage.** **Resolved (group C):** structs and enums only; the rest is deferred. Not specified here: tuples (positional, no field names; `fields_of` is an error), `type_name` qualified with the declaring unit for identity, reflection on function signatures, attributes or doc comments, `satisfies(R, T)`. Recommendation: defer; derive needs only structs and enums. A qualified `type_name_full` is the first to add if diagnostics need it.
- **L-meta-6: abstract `T` in a generic body.** **Resolved (Q146):** `sizeof(T)` and `alignof(T)` with abstract `T` in a generic body are run-time uses, lowered per instantiation to C `sizeof(T')`, and work; in a compile-time position an abstract `T` is E609. `fields_of(T)` with an abstract `T` still cannot run (no re-expansion, `language.md` §2.2, §9.8).
- **L-meta-7: diagnostic codes.** **Resolved (Q147, Q145, Q146):** E607 reflection misuse, E608 compile-time-only type at run time, E609 `sizeof`/`alignof`/`offset_of` of an abstract type in a compile-time position, E610 to E613 the four `embed` errors, E408 layout-model disagreement (`language.md` §15.2; §6).
- **L-meta-9: compile-time strings and identifier construction (CR-1).** **Resolved (Q168):** `concat` (one variadic form over a Q167 rest parameter), `to_text`, `to_hex`, `bytes`, `from_bytes` and `ident` (§5.7); `ident` of a non-identifier or reserved word is E607 (no new code); an ident from `meta.ident` is a spliced name for Q152 hygiene, which closes the Q152 gap of how a macro builds a public name (`meta.ident(meta.concat(meta.type_name(T), "_eq"))`); a computed `str` or `[N]u8` is materialised as a static array, `str(static)`, no NUL. Floats stay outside (Q46; CR-2 deferred, `language.md` Annex B).
- **L-meta-10: token inspection.** **Resolved (Q168):** `token_kind`, `children`, `ident_text`, `literal_text` and the enum `TokenKind` (§5.8). The kind function is `token_kind`, not `kind_of`, because `kind_of(T: type)` of §5.1 exists; `children` of a parsed node include the punctuators and keywords so the children cover the node. Walking a parsed node by grammar production is as stable as `grammar.md`; deeper structure (operator precedence trees, type internals) is not exposed.
### 5.9 The type of an expression (Q199)

```
pub comptime fn type_of(e: expr) -> type;
```

The checked type of a value expression, as a `type`, usable wherever a compile-time `type` is: as an argument to another `meta` query, as `const U: type = meta.type_of(x);` inside a `comptime fn`, in `sizeof(meta.type_of(x))`, and in a `static_assert`. It exists so that a macro can tell its user what it found rather than trapping: `static_assert(fits(meta.type_of(e), T), "expected i32")` is the intended shape.

**`type_of` is not `typeof`.** `typeof(e)` (`language.md` §4.2, Q199) is a *type position* operator over a **value**: after Step 4 the form is replaced by `e`'s type, it is available in run-time code (a parameter or result type, an item-level `const`, a local annotation), and the C output has no trace of it. `meta.type_of(t)` is an *expression position* intrinsic over **unevaluated syntax** whose result is a compile-time `type` **value** that can be bound, compared, printed and passed on. Neither is a spelling of the other: `typeof` is what a run-time program writes for "the type of this value"; `meta.type_of` is what a macro writes to inspect syntax it has not yet validated, including syntax that would not type-check as the thing the caller intended. A macro that only needs the type of an expression it is about to splice can use `typeof` in the spliced code instead of computing a type value at expansion time.

**When it is available.** `type_of` needs the argument typed, so the argument must be an expression the compile-time evaluator can check in the definition-site scope: a local, a parameter-bound value, a literal, a const, or an operator applied to those. A local declared inside the `comptime fn` body is a valid argument too: the declared type of a body `const`/`let` is recorded on its binding when the declaration runs, so `const y: i32 = 5; const U: type = meta.type_of(y);` yields `i32` and `sizeof(U)` / `variants_of(U)` work with it (before ISS-147 the query reported `E399: 'y' has no type yet`, because a compile-time body is interpreted and never typed). The argument is type-checked in the expansion context, and no loan, move, temp or use mode is recorded for it (`typeof`, `language.md` §4.2 and Q199, gives the same guarantee). An expression that depends on a parameter of an enclosing abstract item (a generic item's `T`) is E609.

**What it does not do.** It does not evaluate the expression: a call in the argument position is typed but not run, and its result type is what is returned. It does not give a run-time type — the result is a compile-time `type` and cannot be stored in a run-time value (E608). It never yields a type carrying a region (`ref`, `mut`, `slice`, `slice_mut`, `str`, a borrow of a `dyn`): such a type is returned in its region-elided form, the same form `typeof` prints and `type_name` spells, so that a macro comparing types is not defeated by two different lifetimes. An argument that does not type-check reports the diagnostic it would report anywhere else, at its real position; `type_of` does not swallow it. Comparing a `type` for equality is the `==` of the compile-time evaluator, and printing one is `type_name`.

### 5.10 Recovering from a compile-time failure (ISS-147)

```
pub comptime fn try_eval(e: expr) -> Option(token);
pub comptime fn last_error() -> str(static);
```

`try_eval` evaluates the syntax of `e` in the scope it was written in, under the same fuel and depth budget as any compile-time code. A **trap** — `error()`, a `meta` misuse (E308, E607), an arithmetic trap, a pattern that does not match — does not abort the compilation: the diagnostic is not reported, the compile-time context is restored exactly as it was (bindings, the trapping latch, the call stack, the block), the result is `Option.None`, and `last_error()` returns the text of the diagnostic the trap would have carried, so the macro can re-raise it with its own context:

```
comptime fn require_i32(e: expr) -> bool {
    if try_eval(e) == Option.None {
        error(concat("expected i32: ", last_error()));
    }
    return true;
}
```

`last_error()` is `""` when the last `try_eval` succeeded or when no failure has been recovered in this expansion; it is a diagnostic's *message*, not its `file:line:col`.

**Fuel and depth stay fatal.** Exhausting the budget or the call-depth limit is E600, which is never recovered: a macro loop that hides an unbounded expansion is worse than a hard error. A diagnostic the compiler raises for its own reason during the attempt — a type error, a category mismatch, E600 — also propagates; only a trap is data.

**`Option.Some`** carries the token the argument evaluated to: the value itself when it is a token, otherwise the argument's own syntax. A compile-time `if` can compare the tag (`try_eval(e) == Option.None`); the payload needs a compile-time `match`, which the evaluator does not implement yet.

The argument is syntax: it is built and evaluated inside `try_eval`, so a `comptime fn` call in it is interpreted there, under the catch, and never expanded at the call site.



- **L-meta-11: the type of an expression (Q199).** **Resolved (Q199):** `meta.type_of(e: expr) -> type` (§5.9) returns the checked type of a value expression, region-elided, so a macro can name what it found in a `static_assert` message instead of trapping; the argument is typed but not evaluated, no loan or move is recorded, and an argument depending on an abstract item parameter is E609.
- **L-meta-12: recoverable compile-time failure (ISS-147).** **Implemented (ISS-147; awaiting a question number):** `meta.try_eval(e: expr) -> Option(token)` and `meta.last_error() -> str(static)` (§5.10) turn a compile-time *trap* into data, restore the compile-time context, and expose the inner diagnostic's text; E600 fuel and depth exhaustion and any diagnostic the compiler raises for its own reason stay fatal. The smaller shape is chosen over a `catch` inside `comptime fn` (`language.md` §9.8) because it needs no parser or evaluator change; a `catch` remains the more expressive form for a later round.
- **L-meta-8: compile-time-only struct types.** **Resolved (Q147):** `language.md` §3.2 states that a struct, enum, tuple or array that contains a `type`, `token` or `prop` at any depth is compile-time-only and may be declared anywhere.
