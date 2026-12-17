# Spec issues

Every point where the specification is silent, ambiguous or contradicts
itself, and where the compiler had to make a choice, is recorded here. The
entry states what the spec says, what was implemented, and who decided it.
An entry that the spec later settles is kept and marked `resolved`, with the
decision-log row that settles it.

Entry format:

```
## SI-nnn. Title

Status: open | decided YYYY-MM-DD | resolved by Qnnn

Spec: file and section the issue comes from.

Reading implemented: what the compiler does.

Open: what the spec still has to say (for an open entry).
```

## SI-001. JSON shapes of `notes` and `fix`

Status: open

Spec: `spec/modules-and-tooling.md` §3 gives `"notes": [...]` and
`"fix": null` only; `spec/language.md` §15.1 says a diagnostic gives a fix
"where possible".

Reading implemented: a note is `{"message": "...", "span": {"file": "...",
"line": L, "col": C}}`. A fix is one replacement
`{"message": "...", "span": {...}, "end": {"line": L, "col": C},
"replacement": "..."}`; `span` is the start of the replaced range and `end`
its end. A multi-edit fix is not representable.

Open: the spec fixes neither the note object nor whether a fix may carry
several edits.

## SI-002. JSON for lints

Status: decided 2026-12-07

Spec: `spec/modules-and-tooling.md` §3 says a diagnostic has
`"code": "E001"`, but lints are "named warnings without codes".

Reading implemented: a lint record has `"code": null` and
`"lint": "NAME"`.

## SI-003. Lint set and defaults

Status: resolved by Q192, Q194

Spec: `spec/modules-and-tooling.md` §3 lists `implicit_drop` (`note`),
`unused_scope_result` (`warn`), `unwaited_child` (`warn`) and
`unreachable_code` (`warn`).

Reading implemented: M0 ships the first three in `base/lint.h`; the
`unreachable_code` row is added by the milestone that can detect it.

## SI-004. Trap line format

Status: open

Spec: `spec/language.md` §14.4 shows
`cat.sc:41:20: trap: index out of bounds` (Q172) and, a few lines later,
`cat.sc:41:20: trap: index 7 out of range for length 4` (Q160). Both are
examples.

Reading implemented: the trap line is `FILE:LINE:COL: trap: KIND...`; the
conformance runner matches `KIND` as a prefix, and takes "the exit status of
`abort`" as 134 under `sh` on Linux. Tests do not pin `LINE`/`COL`.

Reading implemented (p22, ISS-697): the native runtime actually prints
`safec trap: <message> at <file>:<line>:<col>` (runtime/safec_rt.c); a trap
written in a macro's quote reports the outermost call site in run-time code
(`trap_loc` via `node_call_pos`), so `std/assert`'s expansion names the
caller's line, as L-assert-2 requires.

Open: the exact message per trap kind needs one normative list.

## SI-005. Severity of a `deny` lint and `--lint` syntax

Status: decided 2026-12-07

Spec: `spec/modules-and-tooling.md` §3 gives the four levels and
`--lint NAME=LEVEL`.

Reading implemented: `deny` produces severity error and affects the exit
status; `allow` drops the diagnostic; with repeated `--lint` for one name
the last wins; `--lint=NAME=LEVEL` is not accepted.

## SI-006. Diagnostic output channel and exit codes

Status: decided 2026-12-07

Spec: silent on both.

Reading implemented (confirmed by the user): human-form diagnostics on
stderr; `--json` writes NDJSON to stdout; exit 0 (no errors), 1 (at least
one error, including a denied lint), 2 (usage or I/O failure). One function
in the pipeline selects the stream.

## SI-007. Long-form explanations

Status: open

Spec: `spec/language.md` §15.1 says each code has a long-form explanation
that the tool can print, but no flag is named.

Reading implemented: none yet; `--explain Ennn` would be the natural
spelling.

## SI-008. `--version` format

Status: decided 2026-12-07

Spec: not specified.

Reading implemented: `safec 0.1.0`, one line, exit 0.

## SI-009. Annex A numbering

Status: open

Spec: `spec/language.md` Annex A. Rows Q14 to Q17 and Q159 are absent: the
table has 200 `Q<n>` rows (Q1–Q205) plus `Q-P1`..`Q-P3`, 203 in all.

Reading implemented: `make qcheck` treats the rows present in the table as
the universe to cover. Named rows (`G.4.x`, `OI-n`, `TI`, `DYN`, ...) are
not tracked.

Open: whether the missing IDs are deliberate gaps or a lost row.

## SI-010. E604 and E605 both describe a misplaced splice

Status: decided 2026-12-11

Spec: `spec/language.md` §15.2 defines E604 as "splice `$name` whose name is
not a parameter or `const` of the enclosing `comptime fn`" and E605 as "quote of the
wrong syntax category for its declared refinement". §3.5 (Q152) adds that an
element of a sequence splice that does not parse in the list position's
category is E605 "naming the element's index".

Reading implemented: the two codes are disjoint by *cause*, not by *position*.

- **E604** is about the **name**: a `$name` that does not resolve to a
  parameter or `const` of the enclosing `comptime fn`, whatever the category. A
  splice outside a quote is also E604 (there is no enclosing quote, so no name
  can resolve).
- **E605** is about the **syntax**: the token run a splice stands for (or the
  quote body itself) does not parse in the category the *context* requires.
  The message names the required category, and for a sequence splice the
  element index.

So an item-position `$x` is E605 when `x` is a bound name and its tokens are
not an item; it is E604 when `x` is not bound at all. The position never
decides between them; the name resolution does.

Open: nothing; recorded so `e04`, `e20` and any later expansion work apply one
rule instead of rediscovering the ambiguity per task.

## SI-011. A type splice cannot be written yet

Status: open

Spec: `spec/grammar.md` type positions accept `$name`; `spec/language.md` §3.5
says a spliced type keeps the name resolution of where its tokens were
written.

Reading implemented: `quote { $T }` in a type position reports E605, because
M1's type parser (`parse_type.c`) has no `$name` production: a `$` in type
position ends the type. `quote { u32 }` parses normally, so the quote machinery
itself is fine; only the type grammar is short.

Consequence: type splices work only where a *value* expression is expected, and
`comptime fn id(T: type) -> quote { $T }` style macros cannot be expressed.

Open: either `parse_type.c` gains a `$name` production producing the existing
`NK_SPLICE` node (the honest fix, and it makes `ty_elab` handle the node it
already knows), or M2e's plan formally defers type splices to a later
milestone. Recorded after two independent task reports (`e02`, `e03`) hit it.

## SI-012. Forward references among top-level items

Status: decided 2026-12-15 (user, review R2-1)

Spec: `spec/language.md` §6.2 says a name is visible from its declaration to
the end of its block, §9.7 allows mutually recursive run-time functions, and
§3.2 says compile-time calls run in source order. The three do not agree on
whether an item may name one declared later.

Reading implemented: resolution of signatures and bodies sees the whole unit
(every item written in the source is declared in pass 0 of
`resolve_unit.c`); compile-time *evaluation* sees only items declared so far
in source order (`HirScope.seq` compared against the evaluation's
`seq_limit`). An E200 raised by compile-time code for a later item carries
the note "compile-time code sees items in source order".

Open: the spec sentence for §3.2/§6.2 is added by the spec-edit pass.

## SI-013. Constant values in the interface

Status: open

Spec: `spec/modules-and-tooling.md` §2.1 lists signatures and `fn @` bodies
as interface content but not the value of a `pub const`, which an importer
needs for array lengths and `when`.

Reading implemented: `sci_write_ct.c:sci_const_record` writes `(val V)`
when the constant is compile-time evaluable; a constant with no value is
written with its type only. `exports.c` reads the value back and an
importer's constant therefore folds without the source.

Open: whether the value is normative interface content.

## SI-014. Private helpers of a `pub fn @`

Status: open

Spec: `spec/modules-and-tooling.md` §2.1 exports public declarations; but an
importer runs a `pub fn @` body, so it needs the `fn @`s and constants that
body reaches, public or not.

Reading implemented: the whole transitive closure (the "ct closure") is in
the interface (`sci_write_ct.c`); the private members stay invisible to
importers by name (E204).

Open: the spec does not say the closure is part of the interface.

## SI-015. Free names in an imported quote

Status: decided 2026-12-15 (user, review R2-2)

Spec: `spec/language.md` §3.5 says a name written in a quote "resolves at the
definition site" and is silent on privacy.

Reading implemented: any item of the defining unit is reachable. A private
one becomes a hidden export: `sci_write_ct.c:sci_hidden_export_record` writes
`(hidden-export NAME KIND SIG (cname "…"))` with an unnameable mangled C name
(`__safec_ct_<hash>_<name>`) in `@decls`, and `exports.c` binds it only in the
definition-site scope of the imported macro. Importers still cannot name it
(E204). M6 gives hidden exports external linkage.

## SI-016. Locals that equal a prelude name, or an own item that equals an unqualified imported name

Status: resolved by ISS-685

Spec: `spec/language.md` Q128 gives one namespace and no shadowing; E209 is
for items only.

Reading implemented: a local, parameter or pattern binder may shadow a
prelude name (ISS-685, proposal
`spec/proposals/prelude-shadowing-for-locals.md`): the prelude is an outer
ambient scope, so the binder wins by ordinary scope lookup in
`hir_build_pat.c:bind_pat`, and new prelude additions cannot break user
locals. Primitive scalar type names (`i8`..`u64`, `isize`, `usize`, `f32`,
`f64`, `bool`, `char`, the `c_*` types, `void`) stay unshadowable (E201);
`str`/`vec` and other prelude names may be shadowed. Shadowing an own-unit
item, a module qualifier, an unqualified import or an enclosing local is
still E201, and an own item colliding with a name an unqualified import
makes visible is still E201. Spec amended under ISS-685: `spec/language.md`
§6.2 (new shadowing bullet and the Q128 namespace bullet), §13.1 (prelude
names and the task-names bullet) and the Q128 row record this reading.

Open: none for the compiler reading. `prelude.<name>` qualification for a
shadowed prelude item is proposal text only and is not implemented.

## SI-017. Codes for a method named like a field, a method on a builtin constructor outside the prelude, an unimplemented intrinsic and a missing `include` file

Status: open

Spec: `spec/language.md` §6.7, §6.8, §15.2 and `spec/modules-and-tooling.md`
§5 name none of these four cases.

Reading implemented: a method named like a field of the same type is E201;
a method on a builtin constructor outside the prelude is E209; an intrinsic
declaration with no implementation is a codeless error naming the intrinsic
(`src/ct/expand_call.c`, "has no implementation"); a `missing` include file
is E200 naming the path and every directory tried (`src/sema/modules.c`).

Open: codes for the last two in particular.

## SI-018. Fuel: default budget, scope and frame limit

Status: open

Spec: `spec/language.md` §3.2 requires a deterministic budget but fixes
neither the number, the scope nor the call-depth limit, nor whether the
budget belongs in the configuration hash.

Reading implemented: 1,000,000 steps per outermost evaluation (an item-level
call, a `when` condition, a constant, an `eval`), 256 nested interpreter
frames, both in `src/ct/fuel.c`; `--fuel=N` changes the budget; neither
number is part of the configuration hash.

Open: whether the fuel limit affects reproducibility enough to be hashed.

## SI-019. `cinclude` flags

Status: open

Spec: `spec/language.md` Q67 says the preprocessor sees the C compiler's
flags but not which `-std=` or feature macros the C output is built with.

Reading implemented: exactly the flags given by `--cc`, `--cc-flag`, `-D`,
`-U` and `-I`, through `src/sema/cinc_pp.c` and M6's `cc_run`; the resulting
predefined-macro set is hashed into the record's `macros` field.

Open: whether the C output's own `-std=` is supposed to be included.

## SI-020. `cinclude` staleness and header hashes

Status: open

Spec: `spec/modules-and-tooling.md` §5 lists the compiler identity and the
macro hash for a C header but not the header contents.

Reading implemented: `CincRec.sha` records the header file's SHA-256 (when
it is found through a SafeC search root) and `stale.c:cinсs_stale` compares
root, relative path and hash (SW_CINC). Headers that the header itself
includes are not hashed or checked.

Open: whether transitively included headers belong in the hash.

## SI-021. `cinclude` details: untranslated macro, `noreturn`, `static inline`, `long double`, `_Bool`

Status: open

Spec: `spec/language.md` Q67/Q74 name none of these mappings.

Reading implemented (`src/sema/cmacro.c`, `cmap_types.c`, `cmap_decls.c`):
naming a macro the translator refused is a codeless error naming the macro,
its header and the libsafec wrapper; a function marked `noreturn` is a plain
function; a `static inline` body is skipped and the function is declared; a
`long double` makes the declaration opaque and unusable; `_Bool` maps to
`bool`.

Open: codes and mappings still need normative text.

## SI-022. Names of private items in the interface

Status: open

Spec: the interface format (`spec/modules-and-tooling.md` §2.1) does not
mention private names.

Reading implemented: `@decls` carries `(hidden NAME KIND)` records for
private top-level items, needed only to tell E204 from E200 across units.
The record layout (`sci_write.c`, `exports.c`) is an implementation detail.

Open: whether the format must keep them at all.

## SI-023. `test` items

Status: open

Spec: `spec/modules-and-tooling.md` §5 says a test item is compiled only in
test mode and never appears in an interface.

Reading implemented: `HirUnit.test_mode` (from `--test-mode`), `DK_TEST`
defs are recorded in the unit's HIR and dropped from `.sci` by
`sci_write.c`'s declaration filter; `--test-mode` is a key of the
configuration hash (`@config` "(test yes|no)").

Open: nothing; recorded so the reading is fixed.

## SI-024. A module qualifier used as a value

Status: open

Spec: `spec/language.md` §6.2 does not say what `io` alone means.

Reading implemented: E200 "module `io` is not a value".

Open: whether E200 is the intended code.

## SI-025. Layout of tagged enums, closures and trait objects in compile-time `sizeof`

Status: resolved by review R2

Spec: `spec/language.md` §3.2 requires compile-time `sizeof`/`alignof` to
match the emitted layout, and `spec/lib/meta.md` does not say how the
compile-time evaluator knows it.

Reading implemented: M2e runs after M6a and `src/ct/hir_layout.c` uses M6's
`layout_type` (through `src/sema/layout_ops.h`) for every type, so the
compile-time layout is the emitted one.

## SI-026. `when` inside `fn @` bodies

Status: open

Spec: `spec/language.md` §3.4 says the untaken branch is not parsed;
`spec/lib/meta.md` §5.8 uses `when` on an interpreter local.

Reading implemented: `src/ct/expand_when.c:ct_when_branch` evaluates the
condition when the `when` is processed during the build (item, statement and
expression positions), selects the taken branch, and that branch alone is
resolved; the untaken branch is not resolved. Two limits differ from the
plan's wording: M1's parser parses both branches eagerly (so the untaken
branch is an AST block, not kept as tokens), and a condition that depends on
a `fn @` parameter is E511 "has no compile-time value" because the body is
expanded before the interpreter binds the parameter. There is no cache per
`(when, side)`.

Open: whether the spec wants lazy token-level parsing and postponed
evaluation of a `when` on an interpreter local.

## SI-027. Visibility judged by which unit

Status: open

Spec: `spec/lib/meta.md` §5.2 says `fields_of` returns private fields "in the
unit that declares `T`".

Reading implemented: for a macro defined in unit A and expanded in unit B,
the unit judged is unit B, the unit whose output holds the expansion
(`src/ct/meta_types.c`).

Open: the spec sentence does not distinguish the two units.

## SI-028. Prelude ownership

Status: resolved by the reconcile

Spec: `spec/language.md` §13.1 lists the prelude names but no ownership of
the prelude files by milestone.

Reading implemented: M2 writes the declaration skeletons `prelude/core.sc`
and `std/meta.sc`, `std/target.sc` (and the other prelude files `prelude_load`
in `src/sema/prelude.c` already lists); M4 edits `core.sc` and writes the
remaining prelude units.

## SI-029. Derived contracts in the interface

Status: open

Spec: `spec/modules-and-tooling.md` §2.1 says contracts are part of
signatures; propositions are M7 (`spec/rules.md`).

Reading implemented: contracts are kept on the AST (`NK_FN`'s `list2`) and
requirement operations keep them as opaque HIR (`src/sema/reqs.h`); the M2
`.sci` records signatures (params and result) only and do not yet write a
`(contracts …)` field.

Open: the record shape for contracts and whether M2 or M7 writes it.

## SI-030. `file()` root

Status: open

Spec: `spec/language.md` Q153 says `file()` is "the path relative to its
search root (project root or the `-I` directory it came through), `/`
separators, never absolute", and the search-root sentence for a file in
another unit's quote is not explicit.

Reading implemented: `src/ct/ct_builtin.c:bi_file` returns the path the
`SrcMap` recorded for the file holding the call: for the main file the path
given on the command line, for an imported unit the path found by
`modules_find` (`m->path`, not relativised to the search root). For the main
file given on the command line that makes the root the directory of that
file. `m->rel` (the root-relative path used by the interface and
`--dump-sci`) is recorded beside it and is the value a later change would
return.

Open: whether `file()` must return `m->rel` instead of the SrcMap path.

## SI-031. Interface location

Status: open

Spec: `spec/modules-and-tooling.md` §5 calls `FILE.sci` conventional but a
read-only toolchain `std` directory cannot hold them.

Reading implemented: `--sci-dir` writes every interface below one directory
(a relative value is anchored to the working directory at parse time and may
not climb out of it); the default is beside the source root
(`build_order.c:iface_path_for`).

Open: whether the spec names the default directory.

## SI-032. Diagnostic notes

Status: resolved by the reconcile

Spec: `spec/modules-and-tooling.md` §3 gives a `notes` array but not how a
note stays attached to its error when diagnostics are sorted.

Reading implemented: M0b's `diag_note(d, id, pos, fmt, ...)` attaches each
note to its error's `DiagId`, so sorting never detaches it.

## SI-033. Unknown `.sci` version

Status: decided 2026-12-15 (user, review R2-4)

Spec: `spec/modules-and-tooling.md` §5 says an interface with an unknown
version is rebuilt; it does not say whether an unreadable file is an error.

Reading implemented: an unknown or newer version is stale and rebuilt from
source (`stale.c` SW_VERSION); exit 2 only when the source is missing or the
file is malformed.

## SI-034. Compiler-provided units found through `-I`

Status: decided 2026-12-15 (user, review R2-3)

Spec: `spec/modules-and-tooling.md` §5 lists the compiler-provided units but
not what a copy of the same name found elsewhere is.

Reading implemented: only the toolchain copies of `prelude/*`, `std/meta`,
`std/target` and `std/setjmp` are compiler-provided (`modules.c`
`m->provided = f->sys` and `unit_is_compiler_provided`); any other copy found
through `-I` or the project directory is an ordinary unit, and intrinsic
declarations in it are E116.

## SI-035. Q119 and Q179

Status: decided 2026-12-15 (user, review R2-8)

Spec: `spec/language.md` §3.2, Q119 and Q179 do not say which component owns
float constant folding and the integer `min_value`/`max_value` folds.

Reading implemented: M2 owns both: `src/ct/fold_float.c:ct_fold_float` (not
the interpreter) for Q119, and `src/ct/interp_expr.c`'s `T.min_value()` /
`T.max_value()` fold (for `i*`, `u*`, `isize`, `usize`) for Q179.

## SI-036. `std/setjmp.sc`

Status: decided 2026-12-15 (user, review R2-10)

Spec: `spec/modules-and-tooling.md` §5 names `std/setjmp` a compiler-provided
unit but no milestone owns writing it.

Reading implemented: M6 writes and lowers `std/setjmp.sc`; M2 only treats it
as compiler-provided (`unit_is_compiler_provided`), and the file does not
exist yet.

## SI-037. E310

Status: open

Spec: `spec/language.md` §15.2 defines E310 but no section says which errors
use it.

Reading implemented: M2's `src/ct/expand_call.c` raises E310 for a
compile-time call whose syntax result has the wrong kind for its position
(e.g. an `expr` result in item position); E605 stays for quote and splice
categories.

Open: whether a syntax-result category mismatch should stay distinct from
E605.

## SI-038. `std/...` resolution root and `std_dir` plumbing

Status: decided 2026-12-16 (ISS-687)

Spec: `spec/language.md` §3.3 and `spec/modules-and-tooling.md` §5 name the
toolchain std directory as a search root but not how a driver locates it
without `--std-dir`, nor how the `std/<name>.sc` spelling joins to it.

Reading implemented: `cmd_check`, `cmd_compile` and `cmd_build` populate
`SemaOpts.std_dir` from `Paths.std_dir` (an explicit `--std-dir` still wins).
`modules_search` joins a `std/...` name to `std_dir` with the prefix removed
(`rel` is the remainder); a relative or `-I` copy of the same name still
resolves first. A unit under a `/std/...` path keeps the compiler-provided
marking, so the std tree's intrinsics and test fixtures' private std copies
stay compiler-provided.

## SI-039. Standard-library test area and runner

Status: decided 2026-12-16 (ISS-688)

Spec: the testing convention describes conformance areas but not where the
runnable standard-library cases live.

Reading implemented: a new `compiler/tests/stdlib/` area in script mode,
modeled on `tests/native/`: each `*.sh` case calls `std_case` from
`tests/stdlib/lib.sh`, which builds a fixture under `tests/stdlib/fixtures/`
with `safec build` (no `-I`), runs it and compares stdout, stderr and
exit/trap status. `tests/run.sh` discovers it, `make test-conf`/`test` runs
it, `ci.sh` runs it in the release pass, and fixtures carry `// q:` tags.

## SI-040. `std/error` errno shim and the errno code constants

Status: decided 2026-12-16 (ISS-690, ISS-702)

Spec: `spec/lib/error.md` names `sc_errno_get`/`sc_errno_set` and the C99
`EDOM`, `ERANGE`, `EILSEQ` messages; `spec/bindings.md` §1.4 (Q172) has no
`c_errno` capability and C `<errno.h>` is not one of the translated headers.

Reading implemented: the two shim functions live in
`compiler/runtime/safec_platform.{c,h}` (not a binding header: no capability
macro, always available), are built into `libsafec.a` by the runtime glob and
tested in `tests/unit/test_rt.c`. `std/error.sc` writes the Linux/macOS/BSD
errno values (33, 34, 84) as private constants and uses no `strerror` or
allocation; a target with different values needs a `c_errno` target field or
shim accessors.

## SI-041. Toolchain std units with runtime definitions, and imported requirement signatures

Status: decided 2026-12-16 (ISS-692, ISS-702)

Spec: `spec/modules-and-tooling.md` §5 describes the toolchain std directory
and interfaces, but P0 kept every std unit compiler-provided (no run-time
emission), and `interface-format.md` §4.4.7 wrote requirement operations as
`(op NAME KIND)` with no signature.

Reading implemented:
- a std unit is still compiler-provided (intrinsics and E214 exemption), but
  `cmd_build` emits and links one that has run-time definitions; the prelude
  and interface-only units stay unlinked; its foreign declarations emit their
  prototypes;
- a requirement operation record carries `(generics ...) (params ...)
  (ret TYPE) (flags ...)` after the leading `(op NAME req-op)`; the reader
  accepts the old three-element form with a NULL signature, and
  `collect_imported` rebuilds the operation's `TY_FN` with the requirement's
  parameters keyed to the requirement declaration;
- on-demand type definitions (generic instantiations, slice/array/tuple
  definitions, prelude non-generic ADTs) are deduplicated across a multi-unit
  build's shared header by one shared once-table.

## SI-042. Lowering gaps deferred from P1

Status: open (ISS-701)

Spec: nothing in `spec/` forbids generic function lowering; it is the M6
handoff item ("no generic function/struct lowering").

Reading implemented: P1's shipped units are non-generic except the checked
`Error(own(T))` satisfaction; a `where Error(T)` function that calls
`e.message()` checks (with SI-041's imported operation signatures and the
`method.c` satisfaction lookup fix) but a call to it fails at build with
`E600-slice: call to generic function ... is not lowered yet`. The stdlib
fixture for that form is check-only until M6.

## SI-043. Writes through an exclusive slice view

Status: decided 2026-12-16 (ISS-702)

Spec: `spec/lib/encoding.md` writes into `dst: ^[]u8` while §9.1 says a
parameter is immutable unless marked `var`.

Reading implemented: a `slice_mut` (`^[]T`) view is an exclusive place like
`mut(T)`: `assign.c` and `index_set.c` allow `dst[i] = v` through a `^[]T`
parameter without `var`, so the library signatures keep the spec spelling.

## SI-044. `std/target` constants and the driver's target-option surface

Status: decided 2026-12-16 (ISS-695)

Spec: `spec/lib/target.md` §3 and §5 and `spec/modules-and-tooling.md` §5
describe one target configuration built from `--target=NAME|PATH` presets,
`--endian`, `--ptr-bits`, `--usize-bits`, `--freestanding`, `--release` and
the GC/thread/OS/math binding options.

Reading implemented: every `std/target` constant of target.md §3 is a
bodiless `pub const` of the compiler-provided unit, evaluated through
`target_const`/`target_cap` (`driver/target_caps.c`) from the `TargetCfg` in
the sema options; `ARCH`/`OS`/`ENDIAN` are `CV_ENUM` values over the declared
enums, `PTR_BITS`/`USIZE_BITS` are `u32`, the rest `bool`. The five old
function-style stopgaps (`ptr_bits`, `usize_bits`, `os_linux`,
`arch_x86_64`, `big_endian`) are removed and fixtures use the constants. The
driver applies `--ptr-bits`, `--release` (`DEBUG = false`) and the new
`--freestanding` (`HOSTED = false`) to `TargetCfg`; `--target`, `--endian`,
`--usize-bits` and the binding options are parsed into `Options` but not yet
copied into `TargetCfg` (the default host binding tables are used), so the
other target presets and custom binding paths do not yet change the
constants. No `HAS_GC`/`HAS_THREADS` runtime truth from M9 either.

Open: the driver should build `TargetCfg` through `target_load` and the
binding options so the remaining keys follow the spec.

## SI-045. Intrinsic refinement parameters: syntax versus evaluated values

Status: decided 2026-12-16 (ISS-696, ISS-658)

Spec: `spec/lib/meta.md` §5.7 declares `to_text(v: expr)`, `to_hex(v: expr)`,
`bytes(s: str)`, `from_bytes(b: expr)`, `embed(path: expr)`,
`embed_str(path: expr)` and `concat(parts: ...expr)`, and says their
arguments are evaluated with `eval`; the declaration convention (§2) says a
refinement parameter is received as syntax. It does not say how an intrinsic
whose registered C implementation consumes a value distinguishes the two.

Reading implemented: the CT arg boundary has two explicit tables next to the
existing syntax table in `ct/expand_call.c`: `ct_intrinsic_syntax_arg` (the
parameters a macro/intrinsic reads as syntax) and `ct_intrinsic_value_arg`
(`to_text`/`to_hex`/`from_bytes`/`embed`/`embed_str` and every `concat`
part, which the intrinsic evaluates as values). `std/meta.sc` declares the
signatures of meta.md (including `static_assert(cond: expr, ...)` and
`embed(path: expr) -> expr`); `offset_of(T, field: ident)` takes its field as
an `ident` syntax token and reads the layout model through `hir_offset_of`,
recording the Q146 layout check; a bare unresolved identifier handed to a
syntax parameter stays raw syntax rather than resolving as a name (so a field
name such as `offset_of(S, b)` is not E200). `file()`, `line()` and
`meta.column()` now denote the outermost call in run-time code of the
expansion (origin chain / frame call node, Q153).

Open: `meta.embed`/`embed_str` still do not lower at build when their value
is materialised as a static aggregate (the H1/M5 gap recorded in
`compiler/docs/stdlib.md`).


## SI-046. `Plain(T)` placement and flags (ISS-682)

`spec/proposals/generic-union-definition-site-checking.md` asks for the
`Plain(T)` prelude requirement to be declared "alongside `Copy`/`Zeroable`/
`Send`/`Sync`" in `prelude/reqs.sc`/`laws.sc`.  In the current tree the
operation-free marker requirements (`Copy`, `Zeroable`, `Integer`, `Send`,
`Sync`, `AtomicValue`) are declared in `compiler/prelude/core.sc`; `reqs.sc`
holds only the requirements with operations.  `Plain` is therefore declared
in `prelude/core.sc` as `pub requirement Plain(T: type) where Copy(T) { }`
with `RQ_COMPILER_ONLY` (compiler-owned domain: user `satisfy Plain` is
E506, unlike `Send`/`Sync`, which admit `unsafe satisfy`), and answered by
`req_builtin`/`req_builtin_domain` through `wf_union_field_violation` (the
same predicate as the untagged-union field rules) plus `ty_is_plain` for
the level-0 host and `PQ_PLAIN` for the ParamOracle.  No semantic conflict
with the proposal; only the file location and the `where Copy(T)`
prerequisite (which the proposal's "equivalent" definition implies) differ
from its wording.

## SI-047. Q156 implied bounds on function signatures and Q154 lifetime subsumption in `satisfy` (ISS-683)

Status: M4 half implemented 2026-12-16 (ISS-683, proposal
`spec/proposals/generics-implied-bounds-and-lifetime-subsumption.md`); the
named/elided lifetime comparison is M5's.

Spec: `spec/generics.md` §1 (Q156), §4 (Q154), `spec/rules.md` B.3 and
`spec/language.md` §9.8 / Q154 / Q156 amended per proposal §3.

Reading implemented (Q156): `env_add_implied_type` walks an elaborated type
and adds `S`'s `where` substituted with the arguments of every `S(args...)`
it finds, recursively through type arguments (`Option(Map(K, V))`) and
through the constructors that wrap an element (`ref`, `mut`, `own`, `gc`,
`ptr`, slices, arrays, `vec`, tuples, function types, `dyn`).  `gen_body_env`
applies it to a function's or method's parameter and return types (rekeyed to
M4's `(owner, position)` parameter key) and, recursively, to a satisfaction's
first argument; the existing method head application remains.  Struct, enum
and union fields and type expressions written only in a body (local
annotation, cast, explicit generic argument) do not imply bounds.

Reading implemented (Q154): `check_bound_sig` keeps exact region-erased
`shape` equality for the non-lifetime structure (E300) and adds
`sig_lifetime_ok`, which compares the bound function's instantiated signature
as a lifetime subtype of the substituted operation signature under the
variance rules of `borrow-checker.md` §10.6 where the region kinds alone
decide it (`static` outlives every region; nothing else outlives `static`);
a named/elided region pair is accepted and marked deferred.  `SatPair`
(`reqs.h`) carries two new fields for M5: `fn_sig` (the instantiated
bound-function signature the lifetime comparison reads against `op_sig`) and
`life_deferred`.

Carries for M5:
- named/elided lifetime pairs (including the proposal's `str(static)` against
  `str(a)` result and an elided receiver against `ref(a, T)`) are not solved
  in M4: `life_deferred` says the binding needs M5's variance solver;
- operation outlives bounds ("requires fewer outlives bounds than op", §2.2)
  are not compared in M4 (a `ReqOp` keeps no outlives list in this tree);
- a `const m = Type.method` binding has `SatBind.fn == NULL` in this tree
  (`collect_sat.c`'s `resolve_bound` does not resolve the member), so item 4's
  signature checks are skipped for method bindings, including the subsumption
  check; the proposal's §4 method example is therefore accepted without the
  check, and M5 (or a method-binding resolution fix) must compare it.

## SI-048. Trait-object payload argument and the trait-object bound list (ISS-309, M4c C08)

`spec/generics.md` §5 writes the trait-object forms `dyn_ref(a, R)`,
`dyn_mut(a, R)`, `dyn_own(R)` / `dyn_own(R + a)` / `dyn_own(R + Send + Sync +
a)`.  The parser already admits a *requirement application* as a type
argument (`R(P)`, grammar `path [ "(" type_arg_list ")" ]`), and M3's
`TY_DYN` carries type arguments and `test_ty_print.c` prints `Req(i32)`; the
spec does not say whether a written payload `P` is accepted in a trait-object
type.  M4c's `ty_ctor_dyn` accepts it: `dyn_ref(a, R)` keeps `TY_DYN`'s type
arguments empty and `dyn_ref(a, R(P))` stores `[P]` from the written
requirement application, checks `P` as a written type with
`wf_note(..., WF_DYN)` (Requirement 15, Q156), and the type is still erased
for dispatch (coercion and `dyn_vtable` use the payload from the coercion
source).  `tests/generics/err_e505_wf_dyn_payload_wf.sc` writes the payload
this way (`Talk(Cell(own(i32)))`) so that the payload's `where` clause is
observable.

Also unspecified, and chosen by M4c: the three constructors are registered as
contextual `dyn_ref`/`dyn_mut`/`dyn_own` type constructors in the prelude
scope (like `vec`/`mask`); a `+ X` bound must be the prelude `Send` or `Sync`
requirement (any other requirement is E300), while `+ static` is the static
lifetime bound; a requirement-level `const` parameter or a second lifetime
bound is rejected (E505 / E300); `dyn_own(R)` without a lifetime bound has the
`static` region in `TY_DYN.rg`; and a bound list (`+ Send`, `+ a`) is accepted
on all three constructors, not only `dyn_own` (the `DB_SEND`/`DB_SYNC` bits and
the region live in `TY_DYN` for all kinds).

## SI-049. Trait objects over compiler-satisfied or assumed requirements and the static `dyn_own(R)` obligation (ISS-309, M4c C05/C06)

Two points `spec/generics.md` §5 leaves open:

- `dyn_object_safe` accepts any requirement with one type parameter and
  receiver-only operations, including the operation-free prelude markers
  (`dyn_ref(a, Copy)` is accepted at type formation), but `dyn_vtable` builds
  a `Vtable` only from a satisfaction record (`RES_FOUND`).  A compiler-
  satisfied requirement (`RES_BUILTIN`) and an abstract payload whose `R(T)`
  is only an environment assumption (`RES_ASSUMED`) therefore have no vtable
  and `dyn_coerce` answers `DCO_NO_SAT`.  The spec does not say whether a
  trait object over a marker or assumed requirement may be formed.
- `own(T)` -> `dyn_own(R)` requires every lifetime in `T` static (§5), but the
  `DynOutlives` record M4 keeps for M5 (`reqs.h`/`generics.h`,
  `gen_dyn_obligations`) is described only for `dyn_own(R + a)`: `dyn_coerce`
  records an obligation when the object has a named lifetime bound, and none
  for `dyn_own(R)` (region `static`).  M5's region check of the static case
  needs either that obligation with a `static` bound or another hook; this is
  recorded as MC-1 in `docs/reviews/m4c-dyn.md`.

## SI-050. Written payload versus the coercion source payload (ISS-309, M4c C06)

If a trait object is written with a payload (`dyn_ref(a, R(P))`, SI-048),
`spec/generics.md` §5 does not say what happens when the coercion source's
payload type `Q` differs from `P`.  M4c's `dyn_coerce` currently compares only
the requirement and the access mode (it uses `Q` from the source), so a
mismatch is accepted; recorded as MC-3 in `docs/reviews/m4c-dyn.md` for the
decision of M4d's checker (the likely outcome is `DCO_MODE` at the type
level).

## SI-051. Declaration-level error codes (ISS-323, M4d D16; decision R3-2)

The spec says "an error at the declaration" for a proposition or lifetime
outlives constraint in a type's `where` (Q156), a generic union without
`Copy(T)` or with a lifetime parameter (generics.md §3), a prerequisite cycle
(rules.md B.3), a missing `law` line (B.5), a parameter not occurring in the
argument list (B.5), a user `satisfy Copy`/`Zeroable`/`Integer` (G.4.0) and an
explicit lifetime argument at a call (borrow-checker.md §10.6).  M4 uses E505
for the `where`, union and cycle cases; E506 for compiler-provided requirements
and a plain `satisfy Send`/`Sync`; E508 for a missing law line and a parameter
not in the arguments; E308 for an explicit lifetime argument at a call
(provisional; §15.2 numbers may replace them).

## SI-052. Prelude units as one unit and where laws live (ISS-323, M4d D16; R3-3)

All `prelude/*.sc` units count as one unit for H.3 place 1 and for G.4.0, and
each imports the earlier ones so C1 sees every satisfaction.  The unit list of
modules-and-tooling.md §5 is extended accordingly (`c99.sc` stays M2/M6's).
B.9 is read literally: every prelude item that states a law (`Eq`/`Ord`
requirements, satisfactions with law lines, the B.9 entries) lives in
`prelude/laws.sc`, generated from `tools/laws.tab`; `reqs.sc` and the other
files state none.

## SI-053. Implied bounds for a wrapped first argument (ISS-323, M4d D16; Q156)

Q156 says implied bounds hold "in satisfactions whose first argument is
`S(params)`".  Satisfactions such as `IntoIter(ref(a, Vec(T)), …)` have
`ref(a, S(T))`.  Reading: literal — only a first argument that is exactly
`S(params)`; the wrapped form restates the constraint.  Widening later is
compatible, as Q156 notes.  (ISS-683 later widened the function-signature half
of Q156; the reading here is the satisfaction half.)

## SI-054. `Index*` are not determining (ISS-323, M4d D16; R3-4)

Only the six requirements that carry `out` parameters (`Iterator`, `IntoIter`,
`Deref`, `DerefMut`, `AsSlice`, `AsSliceMut`) are determining (H.2 literally).
M3's index desugaring queries M4's satisfaction host, which takes the unique
candidate for `(T, K)` and reports E311 at the use when two exist; the element
type `V` is filled from the matched satisfaction's argument tuple.

## SI-055. Contract refinement identity (ISS-323, M4d D16)

B.5 discharges "at once" when the bound function's `requires` equals the
operation's after substitution, but `Map.get`'s `requires(self.has(key))` and
`Index.get`'s `requires(has(self, key))` differ syntactically (a method call
versus a requirement operation).  M4 stores both and checks nothing; M7 must
decide whether to normalise requirement operations to the satisfaction's bound
functions.

## SI-056. `spec/examples/map.sc` was corrected (ISS-323, M4d D16; R3-1)

`spec/examples/map.sc` did not type-check as first written.  Decision R3-1: the
spec file is corrected (`PartialEq`/`Eq` for `Key` with the three `Eq` laws,
the `equals` binding and the `consistent` law line).  D05 checks the corrected
file; `tests/generics/err_map_missing_eq.sc` keeps an E505 test for a missing
prerequisite.

## SI-057. Trait objects over requirements with several parameters (ISS-323, M4d D16)

`dyn_bound = path {+ path}` has no argument list, and object safety speaks of
one `T`.  Reading: only a single-type-parameter requirement is allowed in
`dyn_*`; any other is E505 "multi-parameter requirement".

## SI-058. Tuple arity of prelude satisfactions (ISS-323, M4d D16)

generics.md §4 says "tuples per arity" with no bound.  Reading: arities 2–8 in
`prelude/cmp.sc` and `laws.sc`; a larger tuple has no satisfaction.  (M4d's
unblocked `cmp.sc` provides PartialEq/PartialOrd for 2..8.)

## SI-059. Unqualified requirement operations from two constraints (ISS-323, M4d D16)

generics.md §4 allows the unqualified name only "when no other name in scope
has that spelling"; two constraints that both declare, say, `write`, are not
covered.  Reading: ambiguity asks for the qualified form (E512 with that hint).

## SI-060. No requirements for unary and bitwise operators (ISS-323, M4d D16)

generics.md §4 binds `+ - * / %`, `== != < <= > >=` only.  In a generic body
`-x`, `!x`, `~x`, `&`, `|`, `^`, `<<`, `>>` have no requirement and are E512
(language §9.8 says only constrained operators are allowed).  Library code that
needs them (`Wrapping`-style) is blocked; likely a future C-row.

## SI-061. Const-term equality in overlap (ISS-323, M4d D16)

H.2 uses G.5.2 equality for `[N]T`; the normaliser is M3/M7.  Until it exists
M4 compares by `term_eq` and treats other neutral pairs as unifying (a possible
overlap is reported, as H.2 says so).  A false E506 is possible for terms that
G.5.2 would separate.

## SI-062. `Send`/`Sync` structure and `dyn_own` lifetimes (ISS-323, M4d D16)

The structural rule (concurrency.md §3) and region constraints are M5's.  M5's
plugin installs `GenHooks.send_sync` through `gen_set_hooks`; `dyn_own(R + a)`
coercions are recorded as `DynOutlives` for M5.  M4 checks no region itself.

## SI-063. Forwarding satisfaction body (ISS-323, M4d D16)

`Iterator(mut(a, I), T)`'s bound function calls `next` through `mut(mut(a, I))`;
it must type-check in the prelude (`prelude/reqs.sc`) but its implicit reborrow
(language §9.8 Copy bullet) is a borrow-checker rule.  The prelude declares it
as an intrinsic (`fn iter_mut_next(I, T, it) -> Option(T) where Iterator(I, T);`)
and the satisfaction binds it; its body belongs to the library plan.

## SI-064. Trait objects and the checker: what M4d could and could not wire (ISS-334, ISS-335)

`ty_ctor_dyn` reports E505 for a non-object-safe requirement (including
`PartialEq`, an operation with own type/const parameters, and a multi-parameter
requirement) at type formation, and the three constructors and their bounds
elaborate.  Coercing `&x`/`^x`/`own(x)` into a `dyn_*` target, resolving a
method or qualified operation call on a `dyn_*` value through `dyn_vtable`,
and reborrowing `&d`/`^d` are NOT wired into M3's `coerce.c`/`method.c`/`call.c`
at M4d: M3's coercion and call paths know nothing of `TY_DYN`.  `tests/dynobj`
therefore covers the type-level and formation rules only; the coercion/call/
reborrow conformance (D11/D12 remainder) is open work.


## SI-065. Forward `goto` over `defer`: error code and scope (ISS-707, proposal #8)

The proposal (`spec/proposals/defer-lowering-blowup-control.md` §2.1) names
E006 or E407 for a forward `goto` that skips a `defer`.  E407 is the
`setjmp` rule and E006 is not a `goto` code in §15.2, while E403 is the
existing `goto` scoping/`defer` code (§8.6, §15.2).  The amendment therefore
uses **E403**.  "Forward over a `defer` to a later label" is read as: the
`defer` statement belongs to the block that holds the target label and lies
lexically between the `goto` and the label; skipping a `defer` of a block the
jump leaves is not an error, because leaving runs that block's executed
`defer`s.  The M5 SIR CFG/borrow stage enforces the rule (and the existing
backward-over-owner/`defer` rule, neither of which is in sema yet); M6 may
share LIFO cleanup ladders as an implementation-quality choice
(`spec/control-flow.md` §1).

## SI-066. Constant-index places and whole-struct destructuring moves (ISS-706)

Proposal `spec/proposals/conditional-moves-partial-moves-and-disjoint-indexing.md`
was accepted and written into `spec/borrow-checker.md` §10.1, §10.2, §10.7,
§10.12, `spec/language.md` §4.3a, §6.1 and `spec/grammar.md` §2.6, §2.7.
Details decided there:

- `pi[K]` is a place segment only for the built-in indexing of `[N]T`, `[]T`
  and `slice_mut(a, T)` (`language.md` §4.3).  Indexing through an `Index` /
  `IndexSet` satisfaction remains the method call it desugars to and borrows
  the base place as a whole; raw-pointer `p[k]` remains `*(p + k)`.
- `K` is the constant index of §4.3 (a literal or constant expression the
  compiler evaluates to an integer).  For `[N]T` bounds are static; for a
  slice `K` must be non-negative at compile time but the run-time
  `K < a.len()` check stays.  The proposal's open question (disjointness for
  slices) is answered yes, so `s[K1]` and `s[K2]` with `K1 != K2` are disjoint.
- A struct pattern in a `const`/`var` binder destructures by value only when
  every struct type it destructures has no `Drop` satisfaction of its own;
  this restriction is stated for by-value `match` struct patterns too
  (`borrow-checker.md` §10.2, E002).  The diagnostic note for an E002 use
  after a join-edge drop suggests `var opt = Some(x);` + `opt.take()`.

Implementation status at M4 (no borrow checker yet): the parser (`p_binder`,
`compiler/src/syntax/parse_pat.c`), HIR pattern builder
(`compiler/src/sema/hir_build_pat.c`) and type checker (`check_let_pat` in
`compiler/src/sema/let_pat.c` plus `pat_struct.c`) already accept
`const`/`var` struct-pattern binders, including `_`, `..`, qualified paths
and nested patterns, and reject refutable ones with E300.  C lowering of a
patterned `HS_LET` is still missing: `emit_let` in
`compiler/src/lower/emit_stmt.c` requires `lv_pat_def(lv_stmt_pat(s))` and
falls to `stmt_unsupported` for patterns (M6).  Constant-index places,
destructuring moves, the Drop restriction and the E002 note belong to M5's
SIR place model and borrow checker; none is implemented yet.


## SI-067. Drop-check soundness: `pragma(may_dangle)`, mask serialization, M4/M5 split (ISS-705; Q192, Q207)

The Drop-Check Rule (`spec/borrow-checker.md` §10.4), `may_dangle`
(`spec/generics.md` §4, `spec/language.md` §3.1/§9.8) and the interface mask
(§2.1) are normative as written.  The decisions the spec leaves to the
implementation, and what M4 does now versus what M5 must do:

- **Error codes.**  `pragma(may_dangle(...))` is an item pragma on a
  `satisfy` only; on any other item it is the Q111 placement error **E206**
  (`'may_dangle' does not apply here`).  The satisfaction-specific failures
  use **E505** (as the proposal names): no arguments, a non-`Drop`
  satisfaction, a `satisfy` not declared `unsafe`, an argument that is not a
  type parameter of the satisfaction, and a parameter named in the
  satisfaction's `where` clause.  A second `may_dangle` on one satisfaction
  is the duplicate-pragma error **E207**.  A non-identifier argument is also
  E505.  This keeps Q111's E206 for placement and uses E505 for rule
  violations rather than adding a code.
- **Type parameters only.**  `may_dangle` names type parameters of the
  satisfaction.  A lifetime parameter of a `Drop` satisfaction is always
  used (there is no `may_dangle(b)` for a lifetime argument); naming one is
  E505 (`not a type parameter`).  The proposal's "any lifetime argument `b`
  not marked `may_dangle(b)`" is therefore read as "every lifetime argument
  of `C` is used".
- **Automatic `may_dangle`.**  M4 computes the mask from the AST in
  `src/sema/dropck.c`.  The bound `drop` function is found in the same unit's
  top-level AST: `const drop = f;` names a top-level `fn`, and
  `const drop = C(T).m;` or `C.m` names the method `m` of `C` (`C(T).drop`
  is not writable because `drop` is a prelude name).  A body is safe when it
  is a block, the function is not `unsafe fn`, and an AST walk finds no
  `NK_UNSAFE` block (an `asm` node also counts).  When the body cannot be
  found in this unit (an imported function or an unusual binding
  expression), the parameter is **not** automatically `may_dangle`; the
  explicit pragma is always available.  Unsafe reached transitively through
  a call to another safe function is not detected (the proposal's
  parametricity assumption); a sound future extension could carry a
  per-function `uses_unsafe` summary.  These are conservative gaps, not
  unsoundness.
- **Bitmask shape and `.sci`.**  Bit `i` is parameter `i` of the
  satisfaction's written `(generics ...)` list (all kinds, so a lifetime
  parameter before `T` shifts `T`'s bit).  The mask is written as
  `(may-dangle N)` in the `@decls` `(satisfy ...)` record (computed from the
  AST, so it is present even on the pre-generics interface path) and in the
  M4 `@sats` `(sat ...)` record; absent means 0, the conservative reading.
  Adding an optional child to existing records changes their grammar, so
  `SCI_VERSION` is bumped **2 -> 3** per `docs/interface-format.md` §5;
  goldens and version literals are updated.  The `(may-dangle N)` reader in
  `iface_sats.c` validates one integer with no extra children.
- **What M4 implements now.**  Parsing and validation of the pragma; the
  explicit and automatic masks on `HirDef.as.sat.may_dangle` and `Sat.may_dangle`;
  `unsafe satisfy` allowed for `Drop` beside `Send`/`Sync` (`check_sat.c`);
  serialization and reading of the mask in `.sci`; documentation and
  fixtures.  No borrow checker exists yet, so no drop-liveness enforcement.
- **What M5 (`sir-borrowck`) must do.**  (1) Implement the Drop-Check Rule
  in Q192: at every drop point, compute the lifetimes a drop uses from the
  fields/elements recursively and from the `Drop` satisfaction's `may_dangle`
  mask, and check the loans they keep live against E017/E001.  (2) Populate
  the `may_dangle` bitmask in the `judge` core file (§10.12) and have
  `judge` apply the identical rule without inspecting drop bodies.  (3) Add
  the E017 fixtures (the proposal's `Audit` with `where Inspect(T)` is
  rejected; `Vec(ref(a, T))` with `may_dangle(T)` is accepted).  (4) Complete
  the imported-satisfaction path for `Drop`: `iface_sats_attach` still skips
  imported satisfactions whose argument tuple names an ADT (`TODO(B18)` in
  `iface_sats.c` rebuilds only primitives and requirement parameters), and
  the `@sats` section is filled only when a unit has been through
  `gen_prepare_unit`; until that is wired into the interface writer, a
  cross-unit `Drop` satisfaction's mask lives in `@decls` and is not in the
  `Sat` table.  M5's drop-check must read it from the imported interface
  (or finish B18) before cross-unit drop-liveness is enforced.  (5) Decide
  whether `Arena`/`Scratch` guards need any explicit mask (the spec already
  says their lifetimes are not `may_dangle`).

## SI-068. Trait-object coercion, dispatch and reborrow in the checker (ISS-334, ISS-335, M4d MD-2)

The spec sentences of `spec/generics.md` §5 leave several implementation
choices open; M4d wires the M3 checker to the M4c library (`dyn_coerce`,
`dyn_can_call`, `dyn_reborrow_type`, `dyn_vtable`) as follows.  This entry
answers SI-050's open case and closes SI-064's "not wired" status, and records
the resolution of carries MC-3, MC-4 and MC-5 of `docs/reviews/m4c-dyn.md`.

- **Coercion sites and mode.** `dyn_*` coercions run at every `tc_coerce` site
  (let/assignment initialiser, argument, return, struct field, array/tuple
  element, variant payload) and through the explicit `as` cast; the source
  expression's type fixes the access mode (`ref` -> `dyn_ref`, `mut` ->
  `dyn_mut`, `own` -> `dyn_own`).  A shared borrow coerced to `dyn_mut` is E300
  (Q27).  A `dyn_mut` value passed where `dyn_ref` is expected is **not** an
  implicit coercion (nor a `dyn_ref`/`dyn_own` value passed to `dyn_mut`): §5
  lists only the three borrow/own forms, and the shared view of an exclusive
  trait object is the explicit reborrow `&d`; the implicit call-argument
  reborrow of `spec/language.md` §9.8 applies only to a parameter of the same
  exclusive type.  The coercion is recorded as a `CO_DYN` coercion node (like `RQ_DYN`, a
  type-checker record only; C lowering of trait objects is M6's).  All
  other cases are E300 (including a non-borrow source); an unsatisfied
  requirement or a failed `Send`/`Sync` bound is E505.
- **Written payload (MC-3, SI-048/SI-050).** A written payload `R(P)` names the
  payload: coercing a source whose payload is `Q` is E300 unless `P` and `Q`
  are the same type (regions ignored, the `shape` equality used everywhere in
  M3/M4).  This is the outcome SI-050 recommended.
- **Dispatch.** `d.m()` on a `dyn_ref`/`dyn_mut`/`dyn_own` receiver resolves
  `m` as an operation of the object's requirement; `R.op(d, ...)` with a
  trait-object receiver of `R` is the same dispatch, while `R.op(x)` with a
  non-trait-object first argument stays M4's ordinary requirement-operation
  call.  The operation is checked against the object's mode with
  `dyn_can_call`: a `self: mut` operation through `dyn_ref` or a non-`var`
  `dyn_own` binding is E003; a `self: own` operation through a non-owning mode
  is the E300 cell of the receiver table.  The receiver is reborrowed when the
  call needs a different view (`dyn_mut`/`dyn_own` with `self: ref` -> dyn_ref,
  `dyn_mut` and `var dyn_own` with `self: mut` -> dyn_mut), and a `self: own`
  call records the move.  The call is rewritten to an `HK_REQCALL` node with
  the new flag `RQ_DYN`; its type arguments are left erased (there is no
  concrete payload in a trait object's type), so M6 resolves the operation
  through the vtable.
- **Reborrow.** `&d` on a `dyn_ref`, `dyn_mut` or `dyn_own` place yields
  `dyn_ref(b, R)` and `^d` on a `dyn_mut` place or a `var dyn_own` place yields
  `dyn_mut(b, R)`, via `dyn_reborrow_type`; `^d` on a `dyn_ref` place and on a
  non-`var` `dyn_own` place is E003.
- **Marker and assumed requirements (MC-4, SI-049).** A requirement answered by
  the compiler (`RES_BUILTIN`) or assumed by the body's environment
  (`RES_ASSUMED`) has no satisfaction record, but §5 does not exclude it from
  a trait object: `dyn_vtable` yields an empty table for an operation-free
  marker requirement (Copy, Zeroable, Integer, Plain, Send, Sync) and, for an
  assumed requirement over an abstract payload, one entry per operation with
  `fn == NULL`, which M6 instantiates from the concrete satisfaction.  The
  structural `Send`/`Sync` answer remains M5's hook; until that table is
  installed coercion to `R + Send`/`R + Sync` follows the permissive default
  exactly as a `where Send` predicate does.
- **Object-safety message (MC-5).** A requirement-level `const` parameter is
  reported as the requirement's own failure (`OBJ_REQ_CONST_PARAM`, "it has a
  const parameter"); an operation's own type/const parameters name that
  operation.  The code remains E505.
- **Obligation attribution (MC-2).** A `dyn_own(R + a)` coercion inside a
  non-generic body records its `DynOutlives` under the function M3 is checking
  (`Tc.fn`) when no generic `Env` is installed, instead of the NULL key.

## SI-069. Type-application receivers, stub/source declaration identity, and the Eq/Ord law lines in `map.sc` (ISS-704 MD-1; Q99, Q97, Q156, Q175)

Status: decided 2026-12-17 (ISS-704 MD-1)

Spec: `spec/language.md` §6.7 ("methods on generic types", lookup through a
type alias Q175), §6.2/§1.4 (prelude names Q86), §9.9 and `spec/rules.md` B.1,
B.2, B.5; `spec/generics.md` §1, §3, §4; `spec/lib/vec.md` §3; `spec/lib/hash.md`
§Requirements; `spec/examples/map.sc`; `docs/reviews/m4d-final.md` MD-1.

Reading implemented:

- **Type-application receivers and method values.**  The parser reads
  `Vec(usize)` in value position as a call of the type head.  `type_expr.c`
  recognises the call-shaped type application (`HX_CALL` of a type declaration
  with type/constant arguments) and elaborates it as a `HirTy` application.
  For a method call `Vec(usize).new(...)`/`Map(K, V).new()` (and the
  qualified form `Vec(usize).get(v, i)`), method.c looks the method up on the
  applied type and the M4 `type_app_call` hook binds the method's leading
  head parameters from the applied type's arguments (`gcall_apply_head`),
  then checks arguments and the method's `where` clause like any generic
  call.  A method referenced as a value through a type application
  (`const has = Map(K, V).has;`) is resolved to the method declaration in
  `collect_sat.resolve_bound` and `check_field`, and its value type is the
  method signature with the head parameters substituted (`type_app_value`);
  its own parameters, if any, stay abstract for the bound-function check.
  There is no receiver adjustment for a type-application receiver.
- **Stub and source declaration identity.**  Importing a module now resolves
  its parsed source unit when the interface is current (an interface already
  rebuilt by `ensure_current` is left alone), so the source declarations M4
  collects are present.  `genh_canon_def` maps the interface stub declarations
  (`exports_from_sci`) onto the source item with the same name and kind, and
  `ty_elab`, the requirement collector, the item-type entry points, struct
  literals, variants and patterns use the canonical declaration.  Requirements
  and satisfactions are therefore keyed by one source declaration identity on
  both sides of the import (RS-1 `req_by_decl`), and `@sats` still does not
  need to rebuild ADT arguments (ISS-702 item 5 is avoided rather than only
  worked around).  The ParamOracle also normalises an operand's M3 parameter
  key by name to the environment's `(owner, index)` key, so a structural
  `Copy(Entry(K, V))` consults `where Copy(K), Copy(V)`.
- **`Hash` is not a prelude name.**  `spec/language.md` Q156 puts `Hash` in
  `std/hash`; the leftover M2 skeleton declaration in `prelude/core.sc` was
  removed (and `WK_HASH` with it), and the two Q156 fixtures that named `Hash`
  without an import declare a local stand-in requirement.  `SipHash13`'s
  `keyed`/`write`/`finish` are `pub` in the D04 stub, as `spec/lib/hash.md`
  writes them.
- **Eq/Ord law names.**  `spec/generics.md` §4 declares `Eq` with `reflexive`,
  `symmetric` and `transitive`, and `Ord` with `irreflexive`, `transitive`,
  `le_total` and `lt_equals`; `spec/examples/map.sc` lines all four of Eq's
  (three) and the code of `satisfy Eq(Key)`.  The law table had the
  implications commented out as blocked because `spec/grammar.md` §2.9 makes
  `prop_expr = expr` while rules.md B.1 spells implication `(P) -> Q` as a
  type.  Rules.md B.2 gives an equivalent spelling: hypothesis parameters
  `theorem symmetric(a: ref(T), b: ref(T), h: holds(equals(a, b))) -> holds(equals(b, a))`
  state the same proposition.  The Eq/Ord law entries and their prelude
  satisfaction lines in `tools/laws.tab` now use that spelling (the remaining
  generic-satisfaction blocks are M2-satgen's, not these); `prelude/laws.sc`
  is regenerated and `ok_reqs_dump.reqs` updated.  The grammar's missing
  expression form for `(P) -> Q` remains a front-end item for M7.
- **D03 stub field name.**  `spec/lib/vec.md` §3 names a private field `len`
  and §5.2 a method `Vec.len`; language §6.7 makes a method and a field of
  the same name an error at the declaration, and a field also wins over a
  method at a use (Q128).  The rule is kept; the D03 stub's private field is
  named `n` (its public API unchanged).  The library spec should not give the
  struct literal field the same name as its `len` method.

Also recorded: fixtures for the `map.sc` check (D05) and the transparent
alias test (D13) are in `tests/scripts/ok_map_check.sh` and
`tests/generics/ok_alias_hashmap.sc`.
