# Interface format (`.crafti`)

Status: normative, format version 2 (M2c). Owner: M2 (modules, compile-time,
interfaces); later milestones add sections through the registry (§6).

A module interface is a versioned, diffable text file written next to the
module's source as `FILE.crafti`. It records what an importer needs in order to
check and build against the module without re-reading its source: the unit
identity and source hash, the target configuration, the imports and the hash
of the interface each was compiled against, and every exported declaration
with its full signature. Later milestones add their own sections: satisfactions
and inline bodies, law status, function summaries, layout and C exports, and
dynamic-unit records.

The writer is `src/sema/sci_write.c` (with `src/sema/sci_write_ct.c` for the
compile-time records of `@decls`), the reader is `src/sema/sci_read.c`, and
the section registry is `src/sema/sci_registry.c`. This document describes
what those files actually emit, not an intended future format; §9 lists the
few places where the code is ahead of, or behind, the plan.

## 1. File framing

An interface is a version line followed by a sequence of **sections**. Each
section is one top-level s-expression whose head is an atom beginning with
`@`:

```
(sci N)
(@unit
  RECORD
)
(@imports
  RECORD
  RECORD
)
```

The exact bytes are fixed by the canonical writer (`sexp_write`):

- The version line is `(sci N)` followed by a newline, where `N` is
  `SCI_VERSION` (`src/sema/sci_sections.h`; currently `3`).
- A section opens with `(` immediately followed by the head atom (`@unit`),
  then a newline.
- Every record is written on its own line, indented by exactly two spaces,
  in canonical single-line form (one space between list elements, no line
  breaks inside a record).
- The section closes with `)` at column 0, followed by a newline.
- A section with no records is written on one line as `(@imports)`; the
  multi-line layout above applies only when at least one record follows the
  head.
- Sections follow one another immediately; there is no blank line between
  them and no trailing content after the last section.

Atoms are written bare. Strings are double-quoted and escape `\\`, `\"`,
`\n`, `\r`, `\t`, `\0`, and any other byte below `0x20` or `0x7f` as
`\xNN`. Numbers are decimal (`0x` prefixes are accepted on read). A missing
type or term is the atom `_`.

## 2. Section order and ownership

Sections are written in a fixed order: M2's sections first, in the order
below, then registered sections by name. Records within a section follow a
fixed order derived from declaration order, so two runs over the same input
produce identical bytes.

| Section | Owner | Contents | Written here |
|---|---|---|---|
| `@unit` | M2 | unit path, source hash, provided/dynamic flags | yes |
| `@config` | M2 | configuration hash, canonical config keys, target, test mode | yes |
| `@imports` | M2 | one `import` record per non-C import | yes |
| `@decls` | M2 | hidden names, exported declarations, compile-time records | yes |
| `@embeds` | M2 | embedded-file records, bytes never stored | read only, see §9 |
| `@cincs` | M2 | `cinclude` records | read only, see §9 |
| `@sats`, `@inline` | M4 | satisfactions with argument tuples, C.5 inline bodies | registry |
| `@laws` | M7 | law status, body hashes | registry |
| `@fnsum`, `@layout`, `@cexports` | M6 | function summaries, layout checks, C names | registry |
| `@dyn` | M10 | dynamic-unit name records | registry |

There is no `@defs` section: C names live in `@cexports`. M8 extends
`@fnsum` with capability bits; it does not add a section for them.

## 3. Shared record grammar

The records below use these common forms. All are plain s-expression lists.

### 3.1 Types (`TYPE`)

| Form | Meaning |
|---|---|
| `_` | absent type |
| `(err)` | error type |
| `(hole)` | inferred type not yet known |
| `(prim NAME)` | primitive named by the prelude (`i32`, `usize`, …) |
| `(name "REL" NAME TYPE...)` | a declared item; `REL` is the defining module's path relative to its search root |
| `(ctor NAME TYPE...)` | builtin type constructor (`ptr`, `ref`, `volatile`, …) |
| `(anon TYPE TYPE...)` | a type name with no resolved definition; first child is `inner` |
| `(array TERM TYPE)` | `[N]T`; `TERM` is a const term |
| `(slice TYPE)` | `[]T` |
| `(tuple TYPE...)` | `(T, …)` |
| `(fn (TYPE...) TYPE)` | `(T, …) -> R` |
| `(result TYPE TYPE)` | `T or E` |
| `(const TYPE)` | `const T` |
| `(param NAME)` | generic or const parameter |
| `(life NAME)`, `(life static)` | lifetime |
| `(value TERM)` | const-expression argument |
| `(typeof TERM)` | never emitted: M3 replaces it before writing |

### 3.2 Const terms (`TERM`)

| Form | Meaning |
|---|---|
| `_` | no term |
| `N` | integer literal magnitude |
| `true`, `false` | boolean literal |
| `(char N)` | character scalar |
| `(var NAME)` | local, generic or const parameter |
| `(ref "REL" NAME)` | top-level item |
| `(ty TYPE)` | a type used as a value |
| `(un OP TERM)` | unary expression; `OP` is the lexer token code |
| `(bin OP TERM TERM)` | binary expression |
| `(as TYPE TERM)` | cast |
| `(opaque)` | anything else; reads back as an error term |

### 3.3 Reusable fragments

- `(pragmas [packed] [(align N)] [non-exhaustive] [no-copy] [comptime-type-args] [dynamic])`
  — always present on aggregates and enums, empty as `(pragmas)`.
- `(generics (KIND NAME [TYPE])...)` — always present, empty as
  `(generics)`. `KIND` is one of `tparam`, `cparam`, `lparam`, `param`.
- `(where (req REF TYPE...)...)` — present only when the declaration has
  requirements. `REF` is `(ref "REL" NAME)`, or `_` when unresolved.
- `(params ENTRY...)` — function parameters. A value parameter is
  `(param [rest] NAME TYPE [var])`; `rest` marks a rest parameter, `var` a
  mutable binding. A type, const or lifetime parameter written in the
  parameter list keeps its kind as `(tparam NAME [TYPE])`,
  `(cparam NAME TYPE)` or `(lparam NAME)`, the spelling the comptime-fn
  parameter list already uses. Only `tparam` may carry a type.
- `(flags [unsafe] [diverges] [intrinsic])` — function flags, empty as
  `(flags)`.
- `(hidden NAME KIND)` — a private top-level name, recorded only so a later
  name lookup can report E204. It carries no signature.
- `(hidden-export NAME KIND (sig …) (cname "STRING"))` — a private item whose
  signature a consumer needs: one a `pub comptime fn` quote names freely (review
  R2-2), and one that a written signature mentions as a type (ISS-130). The
  `sig` shape depends on kind: `(sig (params TYPE...) TYPE)` for functions,
  `(sig TYPE)` for `const`/`var`/`alias`, `(sig)` otherwise. `cname` is a
  stable generated spelling `__craft_ct_<16 hex>_<name>` hashed from the unit
  path and name. A private `type` alias named by an exported signature has to
  appear here: `(hidden NAME alias)` carries no target, so without this record
  an importer would hold an alias whose `as.alias.target` is NULL and every
  use of it would be E300 "alias has no target type". The record for one alias
  may name another, so the writer follows an alias target through further
  private aliases and records each of them.
Kinds use two spellings. The `hidden` record, `req-op` records and the
generic-parameter tags use the short set (`fn`, `ctfn`, `method`,
`foreign-fn`, `req-op`, `tparam`, `cparam`, `lparam`, …). The
`hidden-export` record uses the long set (`fn`, `ctfn`, `method`,
`foreign-fn`, `requirement-op`, `type-param`, `const-param`,
`lifetime-param`, …). Both sets otherwise share `prim ctor struct enum union
alias variant field const var requirement satisfy law test module local param
label none`.

## 4. M2 sections

### 4.1 `@unit`

Exactly one record. Written first.

```
(unit "PATH" (src "SHA256") (provided YESNO) (dynamic YESNO))
```

- `PATH` is the unit's display path: the module's `path`, else its `rel`,
  else the source-map path for the file. Interfaces are deterministic only
  when this path is root-relative (§7).
- `src` is the lowercase hex SHA-256 of the unit's source bytes.
- `provided` is `yes` for a compiler-provided (standard-library) unit.
- `dynamic` is `yes` for a dynamically loaded unit.

### 4.2 `@config`

Exactly one record.

```
(config (hash "SHA256") (kv "KEY" "VALUE")... (target "NAME")
        (test YESNO) (dynamic YESNO))
```

- `hash` is the configuration hash (`iface_config_hash`): SHA-256 over
  `tcfg_text` followed by each extra value in key order, each value
  canonical `key=value` text terminated by a newline (§7).
- The extra `kv` records are, in this order: `cc` (canonical C compiler
  identity), `fp-flags` (canonical floating-point flags for the unit's
  mode), `test` (`yes`/`no`). Values may contain newlines; they are escaped
  in the string.
- `target` is the target name, or `host` when none is configured.
- `test` and `dynamic` are the parsed flags the reader exposes; they repeat
  `kv test` and the unit's `dynamic` on purpose. `test` matters because it
  changes the configuration hash.

### 4.3 `@imports`

Zero or more records, in source order. C includes are not imports and are
recorded in `@cincs` instead.

```
(import "PATH" FORM (alias NAME|none) (found (root ROOT) (rel "REL"))
        (sci "SHA256"))
```

- `PATH` is the imported module's stored path.
- `FORM` is `bare` or `quoted`: the spelling the import was written in. The
  two search differently — a quoted path looks in the unit's own directory
  first, a bare one starts at the `-I` roots — so the staleness rule re-checks
  the form that was written. A record without it reads as `quoted`.
- `alias` is the import alias atom, or `none`.
- `found` records how the file was found: `root` is `file`, `include` or
  `std`; `rel` is the path relative to that root.
- `sci` is the lowercase hex SHA-256 of the imported `.crafti` file's bytes,
  or `""` if it was unavailable.

### 4.4 `@decls`

Records appear in this order:

1. one `hidden` record per private top-level item, in hidden-list order;
2. one declaration record per exported item, in declaration order
   (`pub` items, plus every `law` and `satisfy`, which are recorded even
   when private);
3. compile-time records appended by the `@decls` compile-time writer (§4.4.10).

#### 4.4.1 Struct and union

```
(struct|union [pub] NAME (pragmas ...) (generics ...) [(where ...)]
  (field [pub] NAME (ty TYPE))...)
```

Fields follow declaration order.

#### 4.4.2 Enum

```
(enum [pub] NAME [(underlying TYPE)] (pragmas ...) (generics ...)
  [(where ...)] VARIANT...)

(variant NAME (payload TYPE...) [(value N) | (expr TERM)])
```

A variant carries a payload list (possibly empty) and either an explicit
discriminant `value` or its initialiser `expr`.

#### 4.4.3 Alias

```
(alias [pub] NAME (generics ...) [(where ...)] (target TYPE))
```

#### 4.4.4 Function and method

```
(fn|method [pub] NAME [(self REF)] (generics ...) [(where ...)]
  (params ...) (ret TYPE) (flags ...) [(cname "STRING")])
```

`self` is present only for a method with a receiver; `REF` is
`(ref "REL" NAME)`. `cname` is present only when a C spelling is set.

#### 4.4.5 Foreign function and foreign type

```
(foreign [pub] NAME [(self REF)] (generics ...) [(where ...)]
  (params ...) (ret TYPE) (flags ...) [(cname "STRING")])
(foreign type [pub] NAME (cname "NAME"))
```

A foreign type's `cname` defaults to the item's own spelling.

#### 4.4.6 Const and var

```
(const|var [pub] NAME (ty TYPE) (init TERM))
```

`init` is the initialiser term; it is `_` when absent.

#### 4.4.7 Requirement

```
(requirement [pub] NAME (generics ...) [(where ...)] (prereq TYPE...)
  (op NAME KIND)... (law NAME KIND)...)
```

`prereq` is always present, empty as `(prereq)`. Each `law` names a member
requirement and its short kind spelling. An operation is

```
(op NAME req-op [(generics ...) (params ...) (ret TYPE) (flags ...)])
```

where the signature fields are written by the current writer (the older
three-element `(op NAME req-op)` is still read, with no signature). The
signature is rebuilt as the operation's `TY_FN` on import so a constraint on
an imported requirement can be resolved (SI-041).

#### 4.4.8 Satisfy

```
(satisfy (req REF) (args TYPE...) (generics ...) [(may-dangle N)]
  (op NAME KIND)... (law NAME KIND)...)
```

A satisfaction has no name or `pub` flag and is recorded even when private.
`req` is `_` when the requirement is unresolved.

`(may-dangle N)` is written for a `Drop` satisfaction whose `may_dangle`
parameter bitmask `N` is non-zero (ISS-705, Q192/Q207,
`spec/borrow-checker.md` §10.4): bit `i` (counted from 0) is set when the
`i`-th entry of `(generics ...)` is a `may_dangle` type parameter. The child
is omitted when the mask is zero; a reader that does not know the child
ignores the satisfy record as before, and an absent mask means zero (every
parameter is used on drop, the conservative reading). The same bitmask is
carried by the `(sat ...)` record of the `@sats` section (§6) as
`(may-dangle N)`.

#### 4.4.9 Law and requirement operator

```
(law [pub] NAME (generics ...) [(where ...)] (mode MODE))
(req-op NAME req-op)
```

`MODE` is a mode atom, or `none` when no mode is set. A `req-op` record is a
bare three-element reference; its kind is the literal atom `req-op`.

#### 4.4.10 Compile-time records

`src/sema/sci_write_ct.c` produces the records for the compile-time closure
of a unit. They are written by `sci_ctfn_record`, `sci_const_record` and
`sci_hidden_export_record`, in that grouping, after the declaration records.

```
(ctfn [pub] NAME (params TYPE...) RET
  (body (origin "REL" LINE COL) "TEXT"))
```

A `ctfn` is a `comptime fn` item: the parameter types, the return type as a bare
`TYPE`, and its source text padded with leading newlines and spaces so that
re-parsing reports the original line and column. `REL` is the defining
module's root-relative path, with the source-map path as fallback.

```
(const [pub] NAME (ty TYPE) [(val VALUE)])
```

Private compile-time constants carry an evaluated `val`; public constants are
written by the declaration writer as `init` (§4.4.6). `VALUE` is one of
`(void)`, `(int TYPE N)`, `(char N)`, `(str "…")`, `(bytes "…")`,
`(array VALUE...)`, `(tuple VALUE...)`, `(slice VALUE...)`,
`(struct TYPE VALUE...)`, `(enum TYPE VARIANT VALUE...)`, `(type TYPE)`,
`(token)`, `(prop)`, `(opaque)`, or the atoms `true`/`false`. In `(int TYPE
N)` the type names the value's own width and sign as `iN`/`uN` (`i32`, `u64`;
`untyped` when it has none yet), never `isize`/`usize`, which a value cannot
know — a reader still accepts those two spellings as 64 bits.

```
(hidden-export NAME KIND (sig …) (cname "__craft_ct_<16 hex>_NAME"))
```

The last group holds one record per private item a consumer must be able to
use: each private item a quote of a `pub comptime fn` names, and each private type
alias that a written signature names — including the aliases reached through
another alias's target, as in `type Int = i32; type Count = Int;`. The reader
fills the `hidden` stub of the same name from it (`exports.c`
`fill_hidden_export`), so the target of an alias survives the boundary. A
private item that only a private signature mentions gets no record.

### 4.5 `@embeds`

Written by `sci_write.c` and read by `sci_read.c`; the staleness pass
re-reads the file and checks the recorded hash (SW_EMBED / SW_CINC).

```
(embed "REL" (root ROOT) (len N) (sha "SHA256"))
```

`REL` is the path relative to the search root; `ROOT` is the search root as
an index — `0` is written `file` (the unit's own directory), `1`..`nincdirs`
are the `-I` directories in order and the `--embed-allow` entries follow —
which is exactly `EmbedRec.root_kind` and what the staleness rule re-reads
through. A numeric index is what keeps two `-I` roots distinct; a name such
as `file`/`std` is still accepted on read. `len` is the file length and
`sha` is its lowercase hex SHA-256. The embedded bytes are never stored: an
importer re-reads the file through the sandbox and checks the hash.

### 4.6 `@cincs`

Written by `sci_write.c` and read by `sci_read.c`; the staleness pass
re-reads the file and checks the recorded hash (SW_EMBED / SW_CINC).

```
(cinclude "NAME" FORM (found (root ROOT) (rel "REL")) (sha "SHA256")
  (macros "SHA256") (cc "IDENTITY"))
```

`NAME` is the header name as written, `FORM` is `bare` or `quoted`, `found`
names the search root and the root-relative path (never an absolute path),
`sha` is the header's lowercase hex SHA-256, `macros` is the hash of the
predefined-macro state the include depends on, and `cc` is the C compiler
identity (`family`, `macro` and `version` keys, the same text as the
configuration hash's `cc` key) under which the header was translated; both
`macros` and `cc` are empty when neither the translation nor the
preprocessor probe could run. `ROOT` is `file`, `include`, `std` or `cc`: a
header this compiler can see is recorded with its Craft root and a content
hash the staleness rule re-checks, while a header only the C compiler
resolves (a system header) is recorded as `cc` with an empty `sha`, because
this compiler never opens it — its declarations come from the
compiler-provided C99 table and its identity is carried by `cc` and
`macros`, as well as by the configuration hash's `cc` key.

## 5. Version policy

The version line is `(sci N)` with `N = SCI_VERSION` (currently `3`). The
writer always emits the current version; there is no downgrade or in-place
migration.

- A reader that meets a version it does not know — older or newer — records
  it and does not fail. `sci_stale` reports `SW_VERSION`, so the interface
  is rebuilt from source when the source is available (decision R2-4,
  Q189).
- A stale interface whose source cannot be found, or a malformed document,
  is an input error (exit 2) with a diagnostic; neither is a crash. A
  malformed document reports E114 and `iface_load` returns `NULL`.
- A change to an existing record's grammar or meaning must bump
  `SCI_VERSION`. Adding a section through the registry is additive and does
  not bump it, because readers preserve sections they do not know (§6).
- The `(sci N)` line is the first form and the only form without an `@`
  head; everything after it is a section.

## 6. Registry contract for later sections

A milestone adds a section only through the registry, and never writes
another milestone's section. The API is in `src/sema/interface.h`:

```c
typedef int (*IfaceWriteFn)(Sema *, const HirUnit *, Sb *out);
typedef int (*IfaceReadFn)(Sema *, Module *, const struct SexpNode *section);
int iface_register_kind(const char *section, IfaceWriteFn, IfaceReadFn);
```

The M4 `@sats` section writes one record per satisfaction of the unit:

```
(@sats
  (sat "REQ" [(args "TYPE"...)] [(may-dangle N)] (bind FN OP)... (law NAME MODE)...
       (clause OP requires|ensures MODE)... [unsafe])
)
```

`(may-dangle N)` is the same parameter bitmask as in §4.4.8, omitted when
zero. `iface_sats.c` validates it on read: a single non-negative decimal or
hex integer with no extra children, at most once per record.

Rules:

- `section` may be given with or without the leading `@`; the registry stores
  the bare name. Registration is once per process, before any `Sema` is
  built (decision R4-3). A duplicate name, an empty name, or more than 64
  kinds returns `-1`.
- A **write** callback appends the complete `(@name …)` section form to
  `out`, using `sexp_write`, and a newline. The section's records use the
  same canonical one-line form (§1). Ordering across sections is by section
  name after M2's sections.
- A **read** callback receives the parsed section form, returns `0` on
  success and non-zero on a malformed record. `sci_read` dispatches M2's
  built-in sections first and then looks the name up in the registry.
- A section nobody has registered is not interpreted. Its exact bytes are
  kept in the parsed document (`SexpSection.raw`) and can be written back
  verbatim with `sexp_write_section`, so an interface written by a newer
  tool survives a round trip through an older one (Requirement 13).
- Canonical names reserved for later milestones: `@sats`, `@inline` (M4),
  `@laws` (M7), `@fnsum`, `@layout`, `@cexports` (M6), `@dyn` (M10). There
  is no `@defs`.

## 7. Determinism rules

An interface must be byte-identical across runs and across relocated project
trees. The writer guarantees this by following these rules; a new section
must follow them too.

- No timestamps, build ids, absolute paths, or addresses.
- Paths are relative to their search root, and the unit path is written
  root-relative. The unit record prefers the module's `path`; callers must
  therefore open the unit by a relative path for the file to stay portable.
- Hashes are lowercase hex SHA-256, always 64 characters. Hash inputs are
  the raw bytes (source, interface, header, embedded file); values that
  enter the configuration hash are canonical `key=value` text.
- Configuration keys are sorted by key for hashing. The writer emits the
  three extras in a fixed order (`cc`, `fp-flags`, `test`); the hash is over
  the sorted form, so ordering of the `kv` records cannot change it.
- Sections are in the fixed order of §2; records are in declaration, import
  or hidden-list order, never hash-map order.
- Formatting is canonical: one record per line, two-space indent, one space
  between list elements, no optional whitespace.
- The compile-time closure is ordered by declaration order; hidden exports
  follow declaration order.
- `typeof` never appears; M3 resolves it before the interface is written.
  An absent type or term is `_`, never an empty list.

## 8. Worked example

Module `geom/shapes.craft`, opened by a root-relative path, importing
`geom/util.craft` and exporting one struct, one constant and one function, with
one private helper. The helper is recorded as a hidden name.

```
(sci 3)
(@unit
  (unit "geom/shapes.craft" (src "9f2c1d7b5a4e0c3f8b6a2d1e4c7f0b9a3d5e8c1f2a4b6d7e9f0c3a5b7d8e1f2a") (provided no) (dynamic no))
)
(@config
  (config (hash "a1b2c3d4e5f60718293a4b5c6d7e8f90a1b2c3d4e5f60718293a4b5c6d7e8f90") (kv "cc" "family=gnu\nmacro=\nversion=13.2.0\n") (kv "fp-flags" "fp=strict\n") (kv "test" "no") (target "linux-x86_64") (test no) (dynamic no))
)
(@imports
  (import "geom/util.craft" (alias none) (found (root file) (rel "util.craft")) (sci "3c4d5e6f708192a3b4c5d6e7f8091a2b3c4d5e6f708192a3b4c5d6e7f8091a2b"))
)
(@decls
  (hidden helper fn)
  (struct pub Point (pragmas packed) (generics) (field pub x (ty (prim f32))) (field pub y (ty (prim f32))))
  (const pub SIDES (ty (prim i32)) (init 4))
  (fn pub area (generics) (params (param w (prim f32)) (param h (prim f32))) (ret (prim f32)) (flags))
)
```

The same module with a `comptime fn` quote would add, after the declaration
records, a `ctfn` for each reached `comptime fn` and a `hidden-export` for each
private item the quote names, for example:

```
  (ctfn pub doubled (params (prim i32)) (prim i32) (body (origin "geom/shapes.craft" 12 1) "comptime fn doubled(n: i32) -> i32 { return n * 2; }"))
  (hidden-export helper fn (sig (params (prim i32)) (prim i32)) (cname "__craft_ct_0123456789abcdef_helper"))
```

## 9. Implementation status

At this revision `sci_write` emits `@unit`, `@config`, `@imports`, `@decls`,
`@embeds` and `@cincs`, in that order, then one framed section per registered
kind that has a write callback. So a document can be regenerated whole:
`sci_write_doc(Sema *, const HirUnit *, const Sci *prev, FILE *)` in
`sci_write.c` rewrites the sections this compiler owns and copies every
section it does not own verbatim from the read document's `SexpSection.raw`.

- `@embeds` and `@cincs` are written as well as read, so the staleness rules
  that consume them (SW_EMBED, SW_CINC) have records to work with.
- `sci_ctfn_record`, `sci_const_record` and `sci_hidden_export_record`
  (`sci_write_ct.c`) produce the compile-time records, and `sci_write` appends
  them to `@decls`; `DK_CTFN` items are not written by the declaration writer.
- The unit path prefers `Module.rel` over `Module.path`, so the recorded path
  is deterministic.
- An interface is only as current as its source hash. A `.crafti` left next to a
  unit by an earlier run is used as-is when the hash matches, even if it was
  written by an older compiler; a fixture directory must therefore not keep a
  generated `.crafti` around when the writer changes.
