# M2: resolution, modules and compile-time evaluation

Architecture of milestone M2 for later maintainers: the passes, name lookup
and hygiene, demand and expansion, the compile-time interpreter, `std/meta`,
`embed`, `cinclude`, interfaces/staleness and the hooks a later milestone
plugs into. Where the spec is silent the reading implemented is recorded in
`docs/spec-issues.md` (SI-012 to SI-037); this file names the code that
implements it.

Related documents: `docs/architecture.md` (pipeline and driver rules),
`docs/interface-format.md` (`.crafti` sections), `docs/testing.md` (runner,
`--dump-*` goldens, Q rows), `docs/macros.md` (`std/meta` user view).

## Where M2 sits

M1 produces an immutable AST (`src/syntax/ast.h`); M2 resolves names on it
and builds the first HIR (`src/sema/hir.h`), runs the compile-time
interpreter (`src/ct/`), reads and writes interfaces (`.crafti`) and translates
C headers (`cinclude`). Types are M3's (`HirExpr.ty` stays `NULL` in M2),
C emission is M6's, proof checking is M7's.

```
src/driver/cmd_check.c, cmd_compile.c    the `check` and `compile` commands
        │  SemaOpts + SemaPlugin list (`ct`, then M3's `typeck`, ...)
        ▼
src/sema/sema.c          Sema: arena, interner, SrcMap, diags, options, tcfg,
        │                module table, hygiene table, hooks
        ├─ modules.c     search order, canonical path, include-once, cycles
        │    └─ build_order.c → interface.h / sci_read.c / sci_write.c /
        │         stale.c / exports.c   (.crafti records, staleness, Exports)
        ├─ resolve_unit.c  unit_process: imports, pass 0 names, items
        │    ├─ resolve_import.c   include / cinclude / use alias
        │    ├─ resolve_path.c     a.b rules, aliases, E200/E203/E204
        │    ├─ hir_build_*.c      AST → HIR
        │    ├─ demand.c           Q118 state machine, E606
        │    └─ scope.c            single namespace, hygiene keys
        ├─ ct/           interpreter over HIR, expansion, quotes, hygiene,
        │                std/meta intrinsics, embed/sandbox, layout, fuel
        └─ cinclude.c    cc -E, C declaration parser, type/macro mapping
```

The resolver never calls the interpreter directly; it calls `Sema.hooks`
(`src/sema/sema.h`). Plugins are installed by explicit registration
(`SemaPlugin { name, install }`): `ct_install` (`src/ct/ct_install.c`) fills
`eval_when`, `expand`, `eval_const`, `eval_len`; M3's `typeck_plugin` fills
`item_type`, `expr_width` and `dump_hir`. There are no weak symbols (decision
R2-9). `ct_install` also registers the `std/meta` and `std/target` intrinsics
(`src/ct/meta_*.c`, `intrinsic.c`, `ct_target.c`, `ct_builtin.c`).

## Driver entry points and flags

- `check` (`cmd_check.c`) loads the main unit, runs `unit_process` and the
  compile-time constant pass, then (unless `--stop-after`) M3's type check.
  `--stop-after=resolve|ct|check` stops after a stage; M2's test mode `check`
  passes `--stop-after=check`.
- `compile` (`cmd_compile.c`) does the same and writes `FILE.crafti` (or prints
  it with `--dump-sci`). `build`'s front end (`cmd_build.c:front_end`) uses
  the same calls.
- Options parsed in `options.c` and passed through `SemaOpts` include the
  search roots (`-I`, `--std-dir`), `--sci-dir`, `--prelude`, `-D`/`-U`,
  `--ptr-bits` and the other target overrides (`cmds.c:cmd_target_cfg`),
  `--fuel`, `--embed-allow`, `--embed-max`, `--no-rebuild`, `--test-mode`,
  `--trace-io`, `--stats`, `--dump-consts`, `--dump-expanded`,
  `--dump-layout-checks`, `--dump-cinclude`, `--dump-hir`, and the two
  compile-time limits: `--ct-eval-depth` (nested `meta.eval`, default 32,
  E616 in `src/ct/meta_eval.c`) and `--ct-nodes` (syntax nodes one outer
  expansion may emit, default 4x the fuel budget, `src/ct/expand_call.c`).
- `--dump-cinclude` prints one `cinclude NAME FORM root=KIND rel=PATH
  sha=SHA macros=SHA` line per `HirUnit.cincs` record in source order (the
  same fields `@cincs` writes; `cinc_root_name` maps 0/1/2/-1 to
  `file`/`include`/`std`/`cc`). The bare flag is routed to `check` by
  `main.c`; `compile --dump-cinclude` prints the same lines. It refuses
  `--json` on stdout like the other plain-text dumps.
- `compile --report` writes the M2 slice of the build report: one `embed REL
  root=N len=N sha256=SHA` line per `HirUnit.embeds` record and one `header
  NAME FORM root=… rel=… sha256=… macros=…` line per cinclude record. The
  full build report (`spec/modules-and-tooling.md` §5) is M6's
  `src/driver/report.c` and was not present when M2 closed.

## Unit processing and demand

`resolve_unit.c:unit_process` is the entry for one parsed unit:

1. **Imports.** Each `NK_IMPORT` of the file is resolved by
   `resolve_import.c` before the unit's own items, so a unit's imports are
   available to its pass-0 declarations.
2. **Pass 0, names.** `predeclare` declares every top-level item written in
   the source in the unit scope (`DS_DECLARED`, AST attached, nothing built)
   and assigns its source-order `HirDef.seq`. Signatures and bodies therefore
   see the whole unit whenever they are demanded.
3. **Items in source order.** `hir_items` (`hir_build_item.c`) processes the
   AST list in order: item pragmas, `when` (`ct_when_branch`), item-level
   `fn @` calls (expansion), `cinclude`, and the items themselves. Items an
   expansion produces are processed at the position of the call that produced
   them.

Signatures, bodies, constant values and types are built on demand by
`demand.c:demand(sema, def, need, at)` with `Need` =
`NEED_DECLARED|NEED_SIG|NEED_BODY|NEED_VALUE|NEED_TYPE`. The state moves
`DS_DECLARED → DS_SIG_RESOLVING → DS_SIG_DONE → DS_BODY_RESOLVING →
DS_BODY_DONE` and, for constants, `DS_EVALUATING → DS_VALUE_DONE`. Meeting a
def in a `*_RESOLVING`/`DS_EVALUATING` state is E606; the diagnostic prints
`Sema.dstack`. M3 fills `NEED_TYPE` through `hooks.item_type`; a cycle that
passes through a `typeof` operand is E325 instead.

**Visibility (decision R2-1, SI-012).** Resolution sees every item of the
unit (pass 0) plus expansion results produced so far. Compile-time
evaluation sees only items declared so far: the interpreter looks names up
against `seq_limit`, the position of the outermost evaluation, and an E200
for a later item carries the "compile-time code sees items in source order"
note (Requirement 6).

`fn @` bodies are built when the declaration is processed, not when called,
so an unresolved name in a never-called `fn @` is still E200.

## Scopes and name resolution

`scope.h` / `scope.c` implement one namespace per scope. `HirScope`
(`hir.h`) is a parent pointer, a kind (`SK_PRELUDE`, `SK_UNIT` for items,
qualifiers and the unqualified-import table, `SK_FN`, `SK_BLOCK`,
`SK_MEMBERS` for variants/methods/fields, which is not in the lookup chain)
and a vector of `HirDef *`. `scope_lookup(sc, name, hyg, seq_limit)` walks
block, function, unit, imports, prelude and matches both `name` and the
hygiene stamp `d->hyg == hyg`; a def with `d->seq >= seq_limit` is invisible
unless `seq_limit` is `UINT32_MAX` (that is the source-order rule for
compile-time lookups). `scope_declare` returns the clashing def (same name
and same stamp) so the caller reports E201 with a note at the first
declaration; no-shadowing applies to the whole chain, including prelude
names for locals (SI-016).

`resolve_path.c` resolves `a.b` and `a.b(args)` with no fallback: a module
qualifier gives the `pub` item `b` (E200 absent, E204 private), a type gives
its variant, associated function or method (E200 none), a value gives a
member node deferred to M3. Aliases follow to `as.alias.head`. A module
qualifier used as a value is E200 (SI-024). A top-level item or foreign
declaration named like a prelude name is E209 outside compiler-provided
units, and an unqualified `cinclude` that declares a prelude name does not
bring that name into scope (`resolve_import.c`); `use c = cinclude(h)` makes
`c.free` resolve (Q86/Q181). A name declared both as `fn` and `fn @` is E210;
intrinsic declarations outside a compiler-provided unit are E116.

`prelude.c:prelude_load` loads the toolchain prelude files (`core.craft`,
`reqs.craft`, `builtins.craft`, `ints.craft`, `floats.craft`, `cmp.craft`, `index.craft`,
`laws.craft`, `c99.craft`, and `std/meta.craft`, `std/target.craft`, ...), skipping
missing ones, and populates the prelude scope; `--prelude=FILE` overrides
the file list. `unit_is_compiler_provided` is `Module.provided`, set only
for the toolchain copies (`modules.c`: `m->provided = f->sys`), so a copy
found through `-I` is an ordinary unit (SI-034).

## Modules and search

`modules.c:modules_find` implements `spec/language.md` §3.3 once:
`ModFind { path, root, relpath, tried[] }`. A quoted path searches the
including file's directory, then `-I` in order, then the system directories
(toolchain `std` first); a bare path skips the first step. A file that is
not found is E200 naming the path and every directory tried. A module is
keyed by its canonical real path (`fs_realpath`): include-once is a no-op,
and an import cycle is E202 naming the cycle (`a.craft -> b.craft -> a.craft`).
`modules_import` gives the unit its qualifier and records an `ImportRec`
(alias, root, relative path, the hash of the interface compiled against).

`file()` (`src/ct/ct_builtin.c:bi_file`) returns the path the `SrcMap`
recorded for the call's file; `Module.rel` is the root-relative form the
interface and `--dump-sci` use. The driver passes search roots only; it has
no `file()` policy of its own (SI-030 records the discrepancy between the
two forms).

## Hygiene

Hygiene is a stamp derived from M1's `OriginId`s (Q58, Q152, Q113):

- Every expansion (a `fn @` call or a `when` branch) creates one `Origin`
  (`ast_origin_new`: quote span, call span, parent origin, macro name) and
  one `HygEntry` (`src/ct/hyg.h`, `src/ct/hyg.c`) keyed by that origin:
  `{ org, macro, defscope, root_pos, serial }`.
- Nodes copied from a quote template get the expansion's `org`; nodes that
  arrive through a splice keep their own origin. `hyg_of(sema, node)`
  (`hyg.c`) walks the origin chain and returns the serial of the first
  origin whose quote span contains the node's span; a node outside every
  quote span is ordinary source or caller-spliced code and has stamp 0.
  `hyg_key` (`hyg_stamp.c`) is the `(name, hyg)` scope key.
- `hyg_declare` keys a quote-written binder `(name, hyg)`; `hyg_lookup_use`
  (`hyg_stamp.c`) first looks for the same key up the scope chain, then, for
  a stamped name with no binder, resolves in the definition-site scope of the
  stamp's macro (`definition-site` plus prelude, never the call site's
  locals). A private item of another unit reached this way is a hidden
  export (SI-015): `sci_write_ct.c` writes it as `(hidden-export NAME KIND
  SIG (cname "__craft_ct_<hash>_<name>"))` and `exports.c` binds it only in
  the macro's definition-site scope.
- Identifiers spliced with `$name` or built with `meta.ident` keep their
  origin's stamp, so spliced binders and spliced uses match by spelling and a
  declaration with a call-site name binds in the calling unit. An item
  declared with a quote-written name gets `DF_HYGIENIC` and is unnameable
  from the caller.

The same stamp is what M5 reads as the Q58 safety context: `HirDef.hyg`,
`HirExpr.hyg`, `HirTy.hyg`, `HirPat.hyg` and `HirStmt.hyg` are filled from
`hyg_of` at build time (`hir_build_*.c`), and `sema_note_chain`
(`src/sema/sema.c`) attaches one note per expansion frame to a diagnostic
raised on expanded code.

## Quotes, splices and expansion

- `quote.c` parses a token tree into a template for a `ParseCat`
  (`ct_quote_template`, cached per `(quote node, category)`), producing
  `NK_SPLICE` nodes for `$name` and sequence positions. A parse failure is
  E605 naming the quote and the category.
- `splice.c` instantiates the template (`ct_splice_instantiate`): it scans
  the template for splice slots, binds each to a `CtVal` (`bind_value`,
  `bind_list`), and substitutes with M1's `ast_splice_subst`, stamping the
  copy with the expansion origin. A spliced `expr` argument is inserted
  untouched (its own ids and origin); a constant becomes a literal node; an
  `ident` becomes an identifier node; a `[]token` in a list position expands
  in place. `splice_seq.c` applies the sequence and empty-splice rules of
  §3.5; `multi_item.c` covers a `decl` quote with several items; `rest.c`
  binds a `name: ...C` rest parameter.
- `expand_call.c:ct_expand_call` is the one entry for all positions (item
  list, statement list, expression, type, pattern, block). It binds
  arguments by parameter kind (`bind_args`), runs the macro body
  (`run_ctfn`) or an intrinsic (`call_intrinsic`), checks the result's
  category against the position (E310 when a call's result is a syntax node
  of the wrong kind, E605 for quote/splice categories) and builds the HIR
  (`build_expr/type/stmts/items`). `expand_main` wraps one outer expansion;
  `charge_expansion` enforces the `--ct-nodes` budget (E600 by default,
  naming the function and the limit). After an error the expansion yields
  `HX_ERR` or no items and the unit continues.
- `expand_when.c:ct_when_branch` evaluates a `when` condition with the
  interpreter and returns the taken branch; the branch is spliced in the same
  scope and resolved then. The untaken branch is not resolved. There is no
  lazy token-level parse and no per-side cache (SI-026).
- `ct_api.c` exposes the C-level entries `ct_splice_source` (parse source
  text for a category and evaluate it as a splice value, in `ct_defsite`),
  `ct_parse_text` (`ct_int.h`; the parser behind `meta.parse` and
  `meta.eval`), `ct_gensym`, `ct_eval_u64`, `ct_eval_const`, `ct_call` and
  `ct_fold_float`. `meta_eval.c` enforces `--ct-eval-depth` (E616).

## The compile-time interpreter

`src/ct/value.h` defines `CtVal`: `void`, `int` (width 0 = untyped, 8/16/32/64,
`usize`/`isize`, `c_*` widths from `tcfg`, signedness), `bool`, `char`,
`str`, `bytes`, `array`, `tuple`, `struct`, `enum`, `slice` (a view), `type`
(an `HirTy *`), `token`, `prop`. `src/ct/arith.c` implements wrapping
arithmetic at the declared width and traps; `interp_expr.c`,
`interp_stmt.c`, `interp_call.c` walk HIR with explicit frames and fixed
local slots. `calltrace.c` formats the frame notes (`in @f (file:line)`).
`fuel.c` charges one step per HIR node evaluated plus the library costs of
`spec/lib/meta.md` §5.7/§5.8 (one per call plus one per 64 bytes); running
out or a 257th frame is E600 naming the function and the steps used.
`--fuel=N` changes the budget (SI-018). Traps (division by zero, `MIN / -1`,
out-of-range shift/index/cast) are E601 with the call path.

`T.min_value()` and `T.max_value()` of the primitive integer types fold in
`interp_expr.c` (Q179, SI-035). Float constant folding is not the
interpreter: `ct_fold_float` (`fold_float.c`) implements Q119 with IEEE
round-to-nearest-even and is called by M3 for float `const`/`var`
initializers and by `cinclude` for float macros; a float reaching the
interpreter is E603.

`std/meta` intrinsics are registered by unit and name (`intrinsic.c`,
`ct_register_intrinsic`; an intrinsic is legal only in a compiler-provided
unit, E116 otherwise, and an unimplemented one is a codeless error naming the
intrinsic):

| file | functions |
|---|---|
| `meta_types.c` | `kind_of`, `type_name`, `fields_of`, `variants_of`, `params_of`, `uses_param`, `underlying_of` |
| `meta_typeof.c`, `meta_tok.c`, `meta_str.c`, `meta_cat.c` | `type_of`, `token_kind`, `text_of`, `concat`, `to_text`, `to_hex`, `bytes`, `from_bytes`, `ident`, `ident_text`, `literal_text`, `category`, `fits` |
| `meta_parse.c`, `meta_eval.c`, `meta_try.c` | `meta.parse`, `meta.eval`, `eval`, `try_eval` |
| `meta_assert.c`, `ct_builtin.c` | `static_assert`, `error`, `line`, `file` |
| `ct_target.c`, `intrinsic.c` | `std/target` constants |

`fields_of`/`variants_of`/`params_of` apply the `meta.md` §5.2 visibility rule
judged by the unit of the call site (SI-027). Type equality in the
interpreter is structural on `HirTy` after alias expansion; M3 replaces it
with `Type` identity through a hook.

`ct_materialise.c` turns a computed `str` or `[N]u8` that reaches run-time
code into `HX_CTBYTES` (a static byte array); compile-time-only values
(`Field`, `Variant`, `Param`, `type`, `token`, `prop`) are E608 at run time.

## `embed`, the sandbox and layout

`embed.c` + `sandbox.c` resolve the roots in order: the directory of the file
holding the outermost run-time call, the `-I` directories, and the
`--embed-allow` entries; never the system directories. `sb_read` calls
`realpath`, requires a regular file inside a root, enforces `--embed-max`
(default 16 MiB, per file), reads the bytes, hashes them with SHA-256 and
records `EmbedRec { root_kind, rel, len, sha }` on `HirUnit.embeds` (Q145;
violations E610–E613). The bytes are never stored in the record or the
interface: `sci_write.c:embed_rec` writes path, root, length and hash, and
`stale.c:embeds_stale` re-reads the file through the same root (SW_EMBED).
The value is a `bytes` (or `str`) result with no per-byte fuel.

`sizeof`, `alignof` and `meta.offset_of` in compile-time positions go
through `hir_layout.c`, M2's `LayoutTypeOps` adapter over `HirTy` (the struct
is M3's, `src/sema/layout_ops.h`), passed to M6's `layout_type` with the
target's `LayoutModel`. Every type uses the emitted layout, including tagged
enums, closures and trait objects (SI-025); an abstract `T` is E609.

## `cinclude`

`cinclude.c` orchestrates: `cinc_pp.c` runs the configured C compiler
(`cc_run`, M6's) with the flags of SI-019 over a one-line temporary source
holding the include in the same form, twice: for declarations (`-E -P` with
line markers) and for macros (`-dM`, plus a probe file per candidate macro to
get its full expansion). `cdecl_*.c` is a small C declaration parser,
`cdecl_ice.c` an integer-constant-expression evaluator with the target's C
semantics, `cmap_types.c`/`cmap_decls.c` apply the §13.2/§13.3 mappings to
build foreign `HirDef`s (`DF_CINCLUDE`, exact C names), and `cmacro.c`
applies Q67. The compiler is identified only through M6's `cc_probe`
(`driver/ccdrv.h`), rendered by `target_cc_canon`; M2 has no probe or
process-spawning code of its own (decision R2-9).

`cinclude_fill_rec` fills `CincRec { name, quoted, root_kind, rel, sha,
macros }`: root 0 the unit's directory, 1 an `-I` directory, 2 the std
directory, -1 a header only the C compiler finds (`cc`); `sha` is the
header's SHA-256 when a Craft search root sees it, `macros` the predefined
macro-set hash. Details that the spec leaves open are SI-021. `cincs_stale`
(`stale.c`) compares root, relative path and header hash (SW_CINC); headers
included by the header are not checked (SI-020). The emitter's header order
is `CincRec` source order (`lower/emit_cinclude.c`).

## Interfaces, sections and staleness

`src/sema/interface.h`, `sci_write.c`, `sci_read.c`, `sci_hash.c`,
`sci_doc.h`: a versioned s-expression file of named sections. M2 writes
`@unit`, `@config`, `@imports`, `@decls`, `@embeds`, `@cincs`;
`iface_register_kind` lets a later milestone add a section (a reader keeps
unknown sections verbatim and writes them back). Records are ordered and
deterministic: relative paths, no absolute paths, no timestamps. The format
itself is `docs/interface-format.md`.

`Module` (`modules.h`) is the unit record: name, path, real path, root,
relative path, provided flag, state, `unit` (the HIR once loaded), `exp`
(the importer's view). `build_order.c:ensure_current` reads the `.crafti` of a
module, runs `stale.c:sci_stale`, and if stale (or missing) rebuilds the
module first, recursively and dependencies first, then re-reads the new
interface; `--no-rebuild` turns a stale interface into E404. `sci_stale`
reasons: `SW_VERSION` (unknown `.crafti` version, rebuilt per SI-033),
`SW_MISSING`, `SW_SRC` (source hash), `SW_IMPORT` (an imported interface
hash), `SW_CFG` (configuration hash), `SW_EMBED`, `SW_INCLUDE` (an include
resolves through a different root), `SW_CINC`. A malformed `.crafti` is E114;
with `--no-rebuild` it is E404 and never used.

`@config` hashes the target configuration (`iface_config_hash`, one
implementation), the C compiler identity, the macro-set hash and
`test_mode` (SI-023). `exports.c` builds the importer's `Exports`: `pub`
stubs, `DF_HIDDEN` stubs for private names (E204 vs E200, SI-022), the
definition-site scope and `ctfn` bodies for exported `fn @`s and their ct
closure (SI-014), constant values (SI-013). An importer never reads the
imported source; the source is opened only to hash it.

`cmd_compile.c:write_interface` writes through `iface_path_for`
(`build_order.c`): `--sci-dir` if set, else beside the source root (SI-031).

## Hooks a later milestone uses

- **M3 (types):** `SemaPlugin` `typeck` installs `hooks.item_type` (fills
  `NEED_TYPE` demands) and `hooks.expr_width` (an expression's integer width
  for the interpreter); `ct_fold_float`; `ct_materialise` results; the
  `HirExpr.ty`/`HirDef.ty` slots M2 leaves `NULL`. M3 never edits `hir.h`.
- **M4 (generics):** more `Need` states through the same `demand`, more
  `CtVal` kinds (`prop`), `hir_layout.c` and the prelude files it edits.
- **M5 (borrow/unsafe):** reads `HirDef.hyg`/`HirExpr.hyg` as the Q58 safety
  context and the expansion origin; `sema_note_chain` gives the diagnostic
  frame notes.
- **M6 (emit/build):** reads `.crafti` sections (and registers `@fnsum`,
  `@layout`, `@cexports` through `iface_register_kind`), emits `cinclude`
  headers from `HirUnit.cincs`, links hidden exports, and owns
  `src/driver/report.c` — the report lines M2 added in `cmd_compile.c` are
  the embed and header lines it must keep (SI-020, SI-036).
- **M7 (proofs):** `spec/rules.md` propositions; the interface record shape
  for contracts is still open (SI-029).

## Where the open questions were decided

`spec-issues.md` SI-012 to SI-037 record the twenty-six open questions of the
M2 plan, in the plan's order. Quick index:

| Plan # | Subject | Entry |
|---|---|---|
| 1 | Forward references (R2-1) | SI-012 |
| 2 | Constant values in the interface | SI-013 |
| 3 | Private helpers of a `pub fn @` | SI-014 |
| 4 | Free names in an imported quote (R2-2) | SI-015 |
| 5 | Prelude names as locals / imported names | SI-016 |
| 6 | Codes for methods, intrinsics, missing include | SI-017 |
| 7 | Fuel | SI-018 |
| 8 | `cinclude` flags | SI-019 |
| 9 | `cinclude` staleness and header hashes | SI-020 |
| 10 | `cinclude` details | SI-021 |
| 11 | Private names in the interface | SI-022 |
| 12 | `test` items | SI-023 |
| 13 | Module qualifier as a value | SI-024 |
| 14 | Compile-time layout of non-primitive types | SI-025 |
| 15 | `when` inside `fn @` bodies | SI-026 |
| 16 | Visibility judged by which unit | SI-027 |
| 17 | Prelude ownership | SI-028 |
| 18 | Derived contracts in the interface | SI-029 |
| 19 | `file()` root | SI-030 |
| 20 | Interface location | SI-031 |
| 21 | Diagnostic notes | SI-032 |
| 22 | Unknown `.crafti` version (R2-4) | SI-033 |
| 23 | Compiler-provided units found through `-I` (R2-3) | SI-034 |
| 24 | Q119 and Q179 (R2-8) | SI-035 |
| 25 | `std/setjmp.craft` (R2-10) | SI-036 |
| 26 | E310 | SI-037 |

## Maintaining it

- **A new `std/meta` intrinsic:** add its function in a `src/ct/meta_*.c`
  and register it with `ct_register_intrinsic(unit, name, fn)` from
  `ct_install`; declare it in `std/meta.craft`. It runs in compiler-provided
  units only.
- **A new compile-time category or splice position:** `expand_call.c`
  (`ct_cat_fits`, `want_cat`), `splice.c`/`splice_seq.c` and M1's
  `ParseCat`; E605 stays for categories, E310 for a call result of the wrong
  kind.
- **A new interface section:** `iface_register_kind` in the owning
  milestone; never edit `sci_write.c` to write another milestone's section.
- **A new `.crafti` record field:** update `sci_write.c` and `sci_read.c`
  together; `docs/interface-format.md` is the reference, and the round-trip
  (`write(read(write(u)))` byte-identical) is tested in `tests/unit`.
- **A new stale reason:** `sci_int.h`/`stale.c` and `build_order.c`'s
  reason text; `ok_stale_*.sh` scripts pin the message fragments.
