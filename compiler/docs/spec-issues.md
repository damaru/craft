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
`cat.craft:41:20: trap: index out of bounds` (Q172) and, a few lines later,
`cat.craft:41:20: trap: index 7 out of range for length 4` (Q160). Both are
examples.

Reading implemented: the trap line is `FILE:LINE:COL: trap: KIND...`; the
conformance runner matches `KIND` as a prefix, and takes "the exit status of
`abort`" as 134 under `sh` on Linux. Tests do not pin `LINE`/`COL`.

Reading implemented (p22, ISS-697): the native runtime actually prints
`craft trap: <message> at <file>:<line>:<col>` (runtime/craft_rt.c); a trap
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

Reading implemented: `craft 0.1.0`, one line, exit 0.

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
(`__craft_ct_<hash>_<name>`) in `@decls`, and `exports.c` binds it only in the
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
it is found through a Craft search root) and `stale.c:cinсs_stale` compares
root, relative path and hash (SW_CINC). Headers that the header itself
includes are not hashed or checked.

Open: whether transitively included headers belong in the hash.

## SI-021. `cinclude` details: untranslated macro, `noreturn`, `static inline`, `long double`, `_Bool`

Status: open

Spec: `spec/language.md` Q67/Q74 name none of these mappings.

Reading implemented (`src/sema/cmacro.c`, `cmap_types.c`, `cmap_decls.c`):
naming a macro the translator refused is a codeless error naming the macro,
its header and the libcraft wrapper; a function marked `noreturn` is a plain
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
defs are recorded in the unit's HIR and dropped from `.crafti` by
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

Reading implemented: M2 writes the declaration skeletons `prelude/core.craft`
and `std/meta.craft`, `std/target.craft` (and the other prelude files `prelude_load`
in `src/sema/prelude.c` already lists); M4 edits `core.craft` and writes the
remaining prelude units.

## SI-029. Derived contracts in the interface

Status: open

Spec: `spec/modules-and-tooling.md` §2.1 says contracts are part of
signatures; propositions are M7 (`spec/rules.md`).

Reading implemented: contracts are kept on the AST (`NK_FN`'s `list2`) and
protocol operations keep them as opaque HIR (`src/sema/reqs.h`); the M2
`.crafti` records signatures (params and result) only and do not yet write a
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

Spec: `spec/modules-and-tooling.md` §5 calls `FILE.crafti` conventional but a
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

## SI-033. Unknown `.crafti` version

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

## SI-036. `std/setjmp.craft`

Status: decided 2026-12-15 (user, review R2-10)

Spec: `spec/modules-and-tooling.md` §5 names `std/setjmp` a compiler-provided
unit but no milestone owns writing it.

Reading implemented: M6 writes and lowers `std/setjmp.craft`; M2 only treats it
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
with `craft build` (no `-I`), runs it and compares stdout, stderr and
exit/trap status. `tests/run.sh` discovers it, `make test-conf`/`test` runs
it, `ci.sh` runs it in the release pass, and fixtures carry `// q:` tags.

## SI-040. `std/error` errno shim and the errno code constants

Status: decided 2026-12-16 (ISS-690, ISS-702)

Spec: `spec/lib/error.md` names `sc_errno_get`/`sc_errno_set` and the C99
`EDOM`, `ERANGE`, `EILSEQ` messages; `spec/bindings.md` §1.4 (Q172) has no
`c_errno` capability and C `<errno.h>` is not one of the translated headers.

Reading implemented: the two shim functions live in
`compiler/runtime/craft_platform.{c,h}` (not a binding header: no capability
macro, always available), are built into `libcraft.a` by the runtime glob and
tested in `tests/unit/test_rt.c`. `std/error.craft` uses the common C99
`EDOM` = 33 and `ERANGE` = 34 and selects `EILSEQ` from `std/target.OS` with
`when` (Linux/OpenBSD 84, macOS 92, FreeBSD 86, NetBSD 85, Windows/UCRT 42;
freestanding/other fall back to 84), so `std/error` imports `std/target`, a
compiler-provided intrinsic unit with no runtime or allocator dependency. It
uses no `strerror` or allocation.

The bound implementation helpers `cancelled_message` and `own_message` stay
`pub`: cross-unit dispatch lowers to a visible named function (a private
helper fails method lookup with E204, and an inline function literal in the
`implement` does not lower across units). They are documented in the source
as implementation helpers. `tests/stdlib/ok_std_error.sh` covers errno round
trips (zero, negative, large), `EDOM`/`ERANGE`/platform `EILSEQ`/unknown
messages, `Error` dispatch for `Errno`, `Cancelled` and a user error,
cross-target builds exercising each OS `EILSEQ` branch, and a check-only
`Error(own(Errno))` fixture (see SI-042).

## SI-041. Toolchain std units with runtime definitions, and imported protocol signatures

Status: decided 2026-12-16 (ISS-692, ISS-702)

Spec: `spec/modules-and-tooling.md` §5 describes the toolchain std directory
and interfaces, but P0 kept every std unit compiler-provided (no run-time
emission), and `interface-format.md` §4.4.7 wrote protocol operations as
`(op NAME KIND)` with no signature.

Reading implemented:
- a std unit is still compiler-provided (intrinsics and E214 exemption), but
  `cmd_build` emits and links one that has run-time definitions; the prelude
  and interface-only units stay unlinked; its foreign declarations emit their
  prototypes;
- a protocol operation record carries `(generics ...) (params ...)
  (ret TYPE) (flags ...)` after the leading `(op NAME req-op)`; the reader
  accepts the old three-element form with a NULL signature, and
  `collect_imported` rebuilds the operation's `TY_FN` with the protocol's
  parameters keyed to the protocol declaration;
- on-demand type definitions (generic instantiations, slice/array/tuple
  definitions, prelude non-generic ADTs) are deduplicated across a multi-unit
  build's shared header by one shared once-table.

## SI-042. Lowering gaps deferred from P1

Status: open (ISS-701)

Spec: nothing in `spec/` forbids generic function lowering; it is the M6
handoff item ("no generic function/struct lowering").

Reading implemented: P1's shipped units are non-generic except the checked
`Error(own(T))` implementation; a `where Error(T)` function that calls
`e.message()` checks (with SI-041's imported operation signatures and the
`method.c` implementation lookup fix) but a call to it fails at build with
`E600-slice: call to generic function ... is not lowered yet`. The stdlib
fixture for that form is check-only until M6.

Update from the `std/error` survey: ordinary `where Error(T)` generic calls
now build and run (`ok_std_user_error_where`), but a by-value `own(T)` generic
parameter still miscompiles: for `fn is_ilseq(F: type, f: F)` instantiated
with `F = own(Errno)`, `&f` lowers to a `T**` cast of the `T*` parameter
instead of a pointer to a box slot, so `Error(own(Errno))` dispatch and
`ErrFrom(own(ErrObj), own(Errno))` check but segfault at run time. The
`std/error` own-error fixture (`ok_std_error_own.craft`) is therefore
check-only until that lowering is fixed.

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
part, which the intrinsic evaluates as values). `std/meta.craft` declares the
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
`Plain(T)` prelude protocol to be declared "alongside `Copy`/`Zeroable`/
`Send`/`Sync`" in `prelude/reqs.craft`/`laws.craft`.  In the current tree the
operation-free marker requirements (`Copy`, `Zeroable`, `Integer`, `Send`,
`Sync`, `AtomicValue`) are declared in `compiler/prelude/core.craft`; `reqs.craft`
holds only the requirements with operations.  `Plain` is therefore declared
in `prelude/core.craft` as `pub protocol Plain(T: type) where Copy(T) { }`
with `RQ_COMPILER_ONLY` (compiler-owned domain: user `implement Plain` is
E506, unlike `Send`/`Sync`, which admit `unsafe implement`), and answered by
`req_builtin`/`req_builtin_domain` through `wf_union_field_violation` (the
same predicate as the untagged-union field rules) plus `ty_is_plain` for
the level-0 host and `PQ_PLAIN` for the ParamOracle.  No semantic conflict
with the proposal; only the file location and the `where Copy(T)`
prerequisite (which the proposal's "equivalent" definition implies) differ
from its wording.

## SI-047. Q156 implied bounds on function signatures and Q154 lifetime subsumption in `implement` (ISS-683)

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
M4's `(owner, position)` parameter key) and, recursively, to an implementation's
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
a)`.  The parser already admits a *protocol application* as a type
argument (`R(P)`, grammar `path [ "(" type_arg_list ")" ]`), and M3's
`TY_DYN` carries type arguments and `test_ty_print.c` prints `Req(i32)`; the
spec does not say whether a written payload `P` is accepted in a trait-object
type.  M4c's `ty_ctor_dyn` accepts it: `dyn_ref(a, R)` keeps `TY_DYN`'s type
arguments empty and `dyn_ref(a, R(P))` stores `[P]` from the written
protocol application, checks `P` as a written type with
`wf_note(..., WF_DYN)` (Requirement 15, Q156), and the type is still erased
for dispatch (coercion and `dyn_vtable` use the payload from the coercion
source).  `tests/generics/err_e505_wf_dyn_payload_wf.craft` writes the payload
this way (`Talk(Cell(own(i32)))`) so that the payload's `where` clause is
observable.

Also unspecified, and chosen by M4c: the three constructors are registered as
contextual `dyn_ref`/`dyn_mut`/`dyn_own` type constructors in the prelude
scope (like `vec`/`mask`); a `+ X` bound must be the prelude `Send` or `Sync`
protocol (any other protocol is E300), while `+ static` is the static
lifetime bound; a protocol-level `const` parameter or a second lifetime
bound is rejected (E505 / E300); `dyn_own(R)` without a lifetime bound has the
`static` region in `TY_DYN.rg`; and a bound list (`+ Send`, `+ a`) is accepted
on all three constructors, not only `dyn_own` (the `DB_SEND`/`DB_SYNC` bits and
the region live in `TY_DYN` for all kinds).

## SI-049. Trait objects over compiler-implemented or assumed requirements and the static `dyn_own(R)` obligation (ISS-309, M4c C05/C06)

Two points `spec/generics.md` §5 leaves open:

- `dyn_object_safe` accepts any protocol with one type parameter and
  receiver-only operations, including the operation-free prelude markers
  (`dyn_ref(a, Copy)` is accepted at type formation), but `dyn_vtable` builds
  a `Vtable` only from an implementation record (`RES_FOUND`).  A compiler-
  implemented protocol (`RES_BUILTIN`) and an abstract payload whose `R(T)`
  is only an environment assumption (`RES_ASSUMED`) therefore have no vtable
  and `dyn_coerce` answers `DCO_NO_SAT`.  The spec does not say whether a
  trait object over a marker or assumed protocol may be formed.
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
the protocol and the access mode (it uses `Q` from the source), so a
mismatch is accepted; recorded as MC-3 in `docs/reviews/m4c-dyn.md` for the
decision of M4d's checker (the likely outcome is `DCO_MODE` at the type
level).

## SI-051. Declaration-level error codes (ISS-323, M4d D16; decision R3-2)

The spec says "an error at the declaration" for a proposition or lifetime
outlives constraint in a type's `where` (Q156), a generic union without
`Copy(T)` or with a lifetime parameter (generics.md §3), a prerequisite cycle
(rules.md B.3), a missing `law` line (B.5), a parameter not occurring in the
argument list (B.5), a user `implement Copy`/`Zeroable`/`Integer` (G.4.0) and an
explicit lifetime argument at a call (borrow-checker.md §10.6).  M4 uses E505
for the `where`, union and cycle cases; E506 for compiler-provided requirements
and a plain `implement Send`/`Sync`; E508 for a missing law line and a parameter
not in the arguments; E308 for an explicit lifetime argument at a call
(provisional; §15.2 numbers may replace them).

## SI-052. Prelude units as one unit and where laws live (ISS-323, M4d D16; R3-3)

All `prelude/*.craft` units count as one unit for H.3 place 1 and for G.4.0, and
each imports the earlier ones so C1 sees every implementation.  The unit list of
modules-and-tooling.md §5 is extended accordingly (`c99.craft` stays M2/M6's).
B.9 is read literally: every prelude item that states a law (`Eq`/`Ord`
requirements, implementations with law lines, the B.9 entries) lives in
`prelude/laws.craft`, generated from `tools/laws.tab`; `reqs.craft` and the other
files state none.

## SI-053. Implied bounds for a wrapped first argument (ISS-323, M4d D16; Q156)

Q156 says implied bounds hold "in implementations whose first argument is
`S(params)`".  Implementations such as `IntoIter(ref(a, Vec(T)), …)` have
`ref(a, S(T))`.  Reading: literal — only a first argument that is exactly
`S(params)`; the wrapped form restates the constraint.  Widening later is
compatible, as Q156 notes.  (ISS-683 later widened the function-signature half
of Q156; the reading here is the implementation half.)

## SI-054. `Index*` are not determining (ISS-323, M4d D16; R3-4)

Only the six requirements that carry `out` parameters (`Iterator`, `IntoIter`,
`Deref`, `DerefMut`, `AsSlice`, `AsSliceMut`) are determining (H.2 literally).
M3's index desugaring queries M4's implementation host, which takes the unique
candidate for `(T, K)` and reports E311 at the use when two exist; the element
type `V` is filled from the matched implementation's argument tuple.

## SI-055. Contract refinement identity (ISS-323, M4d D16)

B.5 discharges "at once" when the bound function's `requires` equals the
operation's after substitution, but `Map.get`'s `requires(self.has(key))` and
`Index.get`'s `requires(has(self, key))` differ syntactically (a method call
versus a protocol operation).  M4 stores both and checks nothing; M7 must
decide whether to normalise protocol operations to the implementation's bound
functions.

## SI-056. `spec/examples/map.craft` was corrected (ISS-323, M4d D16; R3-1)

`spec/examples/map.craft` did not type-check as first written.  Decision R3-1: the
spec file is corrected (`PartialEq`/`Eq` for `Key` with the three `Eq` laws,
the `equals` binding and the `consistent` law line).  D05 checks the corrected
file; `tests/generics/err_map_missing_eq.craft` keeps an E505 test for a missing
prerequisite.

## SI-057. Trait objects over requirements with several parameters (ISS-323, M4d D16)

`dyn_bound = path {+ path}` has no argument list, and object safety speaks of
one `T`.  Reading: only a single-type-parameter protocol is allowed in
`dyn_*`; any other is E505 "multi-parameter protocol".

## SI-058. Tuple arity of prelude implementations (ISS-323, M4d D16)

generics.md §4 says "tuples per arity" with no bound.  Reading: arities 2–8 in
`prelude/cmp.craft` and `laws.craft`; a larger tuple has no implementation.  (M4d's
unblocked `cmp.craft` provides PartialEq/PartialOrd for 2..8.)

## SI-059. Unqualified protocol operations from two constraints (ISS-323, M4d D16)

generics.md §4 allows the unqualified name only "when no other name in scope
has that spelling"; two constraints that both declare, say, `write`, are not
covered.  Reading: ambiguity asks for the qualified form (E512 with that hint).

## SI-060. No requirements for unary and bitwise operators (ISS-323, M4d D16)

generics.md §4 binds `+ - * / %`, `== != < <= > >=` only.  In a generic body
`-x`, `!x`, `~x`, `&`, `|`, `^`, `<<`, `>>` have no protocol and are E512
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

## SI-063. Forwarding implementation body (ISS-323, M4d D16)

`Iterator(mut(a, I), T)`'s bound function calls `next` through `mut(mut(a, I))`;
it must type-check in the prelude (`prelude/reqs.craft`) but its implicit reborrow
(language §9.8 Copy bullet) is a borrow-checker rule.  The prelude declares it
as an intrinsic (`fn iter_mut_next(I, T, it) -> Option(T) where Iterator(I, T);`)
and the implementation binds it; its body belongs to the library plan.

## SI-064. Trait objects and the checker: what M4d could and could not wire (ISS-334, ISS-335)

`ty_ctor_dyn` reports E505 for a non-object-safe protocol (including
`PartialEq`, an operation with own type/const parameters, and a multi-parameter
protocol) at type formation, and the three constructors and their bounds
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
  `IndexSet` implementation remains the method call it desugars to and borrows
  the base place as a whole; raw-pointer `p[k]` remains `*(p + k)`.
- `K` is the constant index of §4.3 (a literal or constant expression the
  compiler evaluates to an integer).  For `[N]T` bounds are static; for a
  slice `K` must be non-negative at compile time but the run-time
  `K < a.len()` check stays.  The proposal's open question (disjointness for
  slices) is answered yes, so `s[K1]` and `s[K2]` with `K1 != K2` are disjoint.
- A struct pattern in a `const`/`var` binder destructures by value only when
  every struct type it destructures has no `Drop` implementation of its own;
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
  `implement` only; on any other item it is the Q111 placement error **E206**
  (`'may_dangle' does not apply here`).  The implementation-specific failures
  use **E505** (as the proposal names): no arguments, a non-`Drop`
  implementation, a `implement` not declared `unsafe`, an argument that is not a
  type parameter of the implementation, and a parameter named in the
  implementation's `where` clause.  A second `may_dangle` on one implementation
  is the duplicate-pragma error **E207**.  A non-identifier argument is also
  E505.  This keeps Q111's E206 for placement and uses E505 for rule
  violations rather than adding a code.
- **Type parameters only.**  `may_dangle` names type parameters of the
  implementation.  A lifetime parameter of a `Drop` implementation is always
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
- **Bitmask shape and `.crafti`.**  Bit `i` is parameter `i` of the
  implementation's written `(generics ...)` list (all kinds, so a lifetime
  parameter before `T` shifts `T`'s bit).  The mask is written as
  `(may-dangle N)` in the `@decls` `(implement ...)` record (computed from the
  AST, so it is present even on the pre-generics interface path) and in the
  M4 `@sats` `(sat ...)` record; absent means 0, the conservative reading.
  Adding an optional child to existing records changes their grammar, so
  `SCI_VERSION` is bumped **2 -> 3** per `docs/interface-format.md` §5;
  goldens and version literals are updated.  The `(may-dangle N)` reader in
  `iface_sats.c` validates one integer with no extra children.
- **What M4 implements now.**  Parsing and validation of the pragma; the
  explicit and automatic masks on `HirDef.as.sat.may_dangle` and `Sat.may_dangle`;
  `unsafe implement` allowed for `Drop` beside `Send`/`Sync` (`check_sat.c`);
  serialization and reading of the mask in `.crafti`; documentation and
  fixtures.  No borrow checker exists yet, so no drop-liveness enforcement.
- **What M5 (`sir-borrowck`) must do.**  (1) Implement the Drop-Check Rule
  in Q192: at every drop point, compute the lifetimes a drop uses from the
  fields/elements recursively and from the `Drop` implementation's `may_dangle`
  mask, and check the loans they keep live against E017/E001.  (2) Populate
  the `may_dangle` bitmask in the `judge` core file (§10.12) and have
  `judge` apply the identical rule without inspecting drop bodies.  (3) Add
  the E017 fixtures (the proposal's `Audit` with `where Inspect(T)` is
  rejected; `Vec(ref(a, T))` with `may_dangle(T)` is accepted).  (4) Complete
  the imported-implementation path for `Drop`: `iface_sats_attach` still skips
  imported implementations whose argument tuple names an ADT (`TODO(B18)` in
  `iface_sats.c` rebuilds only primitives and protocol parameters), and
  the `@sats` section is filled only when a unit has been through
  `gen_prepare_unit`; until that is wired into the interface writer, a
  cross-unit `Drop` implementation's mask lives in `@decls` and is not in the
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
  protocol or a failed `Send`/`Sync` bound is E505.
- **Written payload (MC-3, SI-048/SI-050).** A written payload `R(P)` names the
  payload: coercing a source whose payload is `Q` is E300 unless `P` and `Q`
  are the same type (regions ignored, the `shape` equality used everywhere in
  M3/M4).  This is the outcome SI-050 recommended.
- **Dispatch.** `d.m()` on a `dyn_ref`/`dyn_mut`/`dyn_own` receiver resolves
  `m` as an operation of the object's protocol; `R.op(d, ...)` with a
  trait-object receiver of `R` is the same dispatch, while `R.op(x)` with a
  non-trait-object first argument stays M4's ordinary protocol-operation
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
- **Marker and assumed requirements (MC-4, SI-049).** A protocol answered by
  the compiler (`RES_BUILTIN`) or assumed by the body's environment
  (`RES_ASSUMED`) has no implementation record, but §5 does not exclude it from
  a trait object: `dyn_vtable` yields an empty table for an operation-free
  marker protocol (Copy, Zeroable, Integer, Plain, Send, Sync) and, for an
  assumed protocol over an abstract payload, one entry per operation with
  `fn == NULL`, which M6 instantiates from the concrete implementation.  The
  structural `Send`/`Sync` answer remains M5's hook; until that table is
  installed coercion to `R + Send`/`R + Sync` follows the permissive default
  exactly as a `where Send` predicate does.
- **Object-safety message (MC-5).** A protocol-level `const` parameter is
  reported as the protocol's own failure (`OBJ_REQ_CONST_PARAM`, "it has a
  const parameter"); an operation's own type/const parameters name that
  operation.  The code remains E505.
- **Obligation attribution (MC-2).** A `dyn_own(R + a)` coercion inside a
  non-generic body records its `DynOutlives` under the function M3 is checking
  (`Tc.fn`) when no generic `Env` is installed, instead of the NULL key.

## SI-069. Type-application receivers, stub/source declaration identity, and the Eq/Ord law lines in `map.craft` (ISS-704 MD-1; Q99, Q97, Q156, Q175)

Status: decided 2026-12-17 (ISS-704 MD-1)

Spec: `spec/language.md` §6.7 ("methods on generic types", lookup through a
type alias Q175), §6.2/§1.4 (prelude names Q86), §9.9 and `spec/rules.md` B.1,
B.2, B.5; `spec/generics.md` §1, §3, §4; `spec/lib/vec.md` §3; `spec/lib/hash.md`
§Requirements; `spec/examples/map.craft`; `docs/reviews/m4d-final.md` MD-1.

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
  `ty_elab`, the protocol collector, the item-type entry points, struct
  literals, variants and patterns use the canonical declaration.  Requirements
  and implementations are therefore keyed by one source declaration identity on
  both sides of the import (RS-1 `req_by_decl`), and `@sats` still does not
  need to rebuild ADT arguments (ISS-702 item 5 is avoided rather than only
  worked around).  The ParamOracle also normalises an operand's M3 parameter
  key by name to the environment's `(owner, index)` key, so a structural
  `Copy(Entry(K, V))` consults `where Copy(K), Copy(V)`.
- **`Hash` is not a prelude name.**  `spec/language.md` Q156 puts `Hash` in
  `std/hash`; the leftover M2 skeleton declaration in `prelude/core.craft` was
  removed (and `WK_HASH` with it), and the two Q156 fixtures that named `Hash`
  without an import declare a local stand-in protocol.  `SipHash13`'s
  `keyed`/`write`/`finish` are `pub` in the D04 stub, as `spec/lib/hash.md`
  writes them.
- **Eq/Ord law names.**  `spec/generics.md` §4 declares `Eq` with `reflexive`,
  `symmetric` and `transitive`, and `Ord` with `irreflexive`, `transitive`,
  `le_total` and `lt_equals`; `spec/examples/map.craft` lines all four of Eq's
  (three) and the code of `implement Eq(Key)`.  The law table had the
  implications commented out as blocked because `spec/grammar.md` §2.9 makes
  `prop_expr = expr` while rules.md B.1 spells implication `(P) -> Q` as a
  type.  Rules.md B.2 gives an equivalent spelling: hypothesis parameters
  `theorem symmetric(a: ref(T), b: ref(T), h: holds(equals(a, b))) -> holds(equals(b, a))`
  state the same proposition.  The Eq/Ord law entries and their prelude
  implementation lines in `tools/laws.tab` now use that spelling (the remaining
  generic-implementation blocks are M2-satgen's, not these); `prelude/laws.craft`
  is regenerated and `ok_reqs_dump.reqs` updated.  The grammar's missing
  expression form for `(P) -> Q` remains a front-end item for M7.
- **D03 stub field name.**  `spec/lib/vec.md` §3 names a private field `len`
  and §5.2 a method `Vec.len`; language §6.7 makes a method and a field of
  the same name an error at the declaration, and a field also wins over a
  method at a use (Q128).  The rule is kept; the D03 stub's private field is
  named `n` (its public API unchanged).  The library spec should not give the
  struct literal field the same name as its `len` method.

Also recorded: fixtures for the `map.craft` check (D05) and the transparent
alias test (D13) are in `tests/scripts/ok_map_check.sh` and
`tests/generics/ok_alias_hashmap.craft`.

## SI-070. Defer-copy expression origins lacked the exit-edge kind (ISS-406; Q79)

Status: decided 2026-12-17

Spec: `spec/borrow-checker.md` §10.3 (Q79: a diagnostic inside a copied
`defer` body is reported once, at the `defer`, naming the exit edge);
`compiler/docs/sir.md` "Origins" (`SirOrigin.defer` copy id and `edge` exit
kind).

Reading implemented: the M5a builder stamped the exit-edge kind on the
exit-sequence statements of a copy (`ST_STORAGE_DEAD`, scope drops) but
ordinary expressions inside the copied `defer` body had `edge == 0`. The
b16 diagnostic workaround therefore said only "on the exit edge" for those
expressions. b50 propagates the edge kind into the copy through
`Bld.exit_edge` (`build_core.c`, `build_scope.c`), so every statement and
terminator in a copied `defer` body carries the exit-edge kind (including
nested defer copies on the same edge). `own_diag.c` again names the exact
edge (`return`, `try`, `break`, `continue`, `goto`, `fall`). Affected SIR
goldens `tests/sir/ok_defer_lifo.sir`, `ok_defer_nested.sir`,
`ok_defer_err.sir` and the `.drops` goldens `ok_defer_lifo_drops.drops`,
`ok_defer_err_drops.drops` were refreshed; the changes are only the added
`/eN` suffix.

## SI-071. Guard read-only rule enforcement point (ISS-406; Q124, SI-066)

Status: decided 2026-12-17 (with an open M3/TyView cleanup)

Spec: `spec/borrow-checker.md` §10.2 (Q124): a guard sees each by-value
binding only as a shared borrow of the corresponding scrutinee part; a guard
may not move, `free` or `drop` any binding or the scrutinee (**E002**) and
may not form `^` on them (**E001**).

Reading implemented: M3 types a pattern binding once, by value, for the arm
and the guard, and `TyView` has no borrow-type constructor, so the M5a
`build_pat.c` `BA_SHARED` fallback cannot give the guard binding a
`ref(_, T)` local type; the guard view is an `RV_REF SB_SHARED` with loan
flavor `LV_GUARD` stored into the by-value local. The ownership dataflow
therefore saw a normal move of that local and did not reject `eat(v)` in a
guard. b50 enforces the Q124 rule in `src/sir/build_match.c`: after lowering
a guard (and before the arm body is lowered), the guard blocks are scanned
for moves, `free`, `drop`, `consume` and exclusive borrows (`SB_MUT` /
`SB_MUT_2PHASE`) of the guard binding locals or the scrutinee root, emitting
**E002** for move/free/drop/consume and **E001** for `^`. The fixtures
`tests/ownership/err_guard_move_binding.craft` and
`err_guard_excl_scrutinee.craft` assert the exact codes and lines;
`ok_match_guard.craft` covers the accepted guard shapes (including the
short-circuit guard fixed in SI-072).

Open: `^v` on an immutable pattern binding is rejected by M3 as **E003**
("cannot exclusively borrow an immutable place") before SIR, whereas Q124
names **E001**; `^o` on a mutable scrutinee reaches SIR and is E001. A
complete fix would let M3 type a guard binding as `ref(_, T)` (and add a
borrow-type constructor to `TyView`), after which the ordinary borrow rules
would handle both E002 and E001 without a builder-side scan. Until then the
builder check is the single enforcement point.

## SI-072. Short-circuit expression right operand temporaries at the join (ISS-406; Q140)

Status: decided 2026-12-17

Spec: `spec/language.md` §7.5 (Q140: temporaries have a statement/condition
scope and are dropped before the branch/join); `compiler/docs/sir.md`
"Points and numbering"/"Terminators"; `sir_verify` storage-state invariant.

Reading implemented: `build_agg.c`'s `agg_logic_into` lowered the right
operand of `a && b` / `a || b` in a branch block but left temporaries it
created in the enclosing scope. A comparison temp was therefore
`StorageLive` only on the right-operand edge and `StorageDead` only after
the join, so `sir_verify` rejected the body (`inconsistent storage state at
block entry`, `storage-dead of local ... that is not live`). This was the
root cause of the E399 builder-verification failures for short-circuit
conditions in guards (e.g. `Option.Some(v) if c && v.x > 0` and the same in
struct-pattern guards). b50 pushes a `BS_COND_TEMP` scope around the right
operand and pops it before the `GOTO` to the join, so its temporaries are
live and dead on that branch only. No golden changed; `ok_match_guard.craft`
now exercises this shape and builds/verifies.

## SI-073. E012 cannot be reached from a `.craft` fixture (ISS-406; §10.3)

Status: open (M3/M5 boundary)

Spec: `spec/borrow-checker.md` §10.3: `free` of a non-`own` value is
**E012**; `spec/language.md` §13.1 gives `free(p)` the parameter type
`own(T)`.

Reading implemented: M3's builtin typing of `free` rejects a non-`own`
argument with **E300** ("builtin 'free' expects an own(T) pointer") before
the borrow pass runs, so a conformance fixture cannot observe E012 through
`craft --check`. E012 is covered by the ownership unit tests
(`test_moves_impl.c`, `test_chk_moves.c`, hand SIR with `ST_FREE`/`IN_FREE`
on a `gc` or non-own local). Conformance fixtures cover the reachable
`free`/`drop` cases: move-after-free, double free, drop-after-move, and the
Q124 guard cases.

Open: either M3 should accept a wider `free` parameter type and let the
borrow checker classify E012, or the spec should say E012 is reachable only
through generic/FFI or hand SIR. This is an M3/M5 boundary decision, not a
change made by M5b.

## SI-074. M3 pattern checker rejects by-value binding of `own` fields (ISS-406; Q124, SI-066)

Status: open (M3 gap)

Spec: `spec/borrow-checker.md` §10.2 (Q124/SI-066): a by-value struct
destructure or `match s` moves non-`Copy` payloads, including `own` fields,
into fresh bindings; only a type implementing `Drop` may not be destructured.

Reading implemented: M3's `pat_check.c` rejects a pattern binder whose
scrutinee part has type `own(T)` with **E300** "cannot match an owned value;
match &x or ^x". Consequently the b39 SI-066 conformance fixtures use
`pragma(no_copy)` struct fields (which are move-only but not `TY_OWN`) for
the accepted whole-struct destructure and for the Drop-type E002; a struct
whose fields are directly `own(T)` cannot be destructured by value through
`.craft`. The builder and ownership pass do implement the SI-066 part moves
(`SOF_DESTRUCT`, `ST_CONSUME`, `DROP_UNBOUND`) and are exercised by the
`pragma(no_copy)` fixtures and hand SIR unit tests.

Open: M3 should permit a by-value binder for an `own(T)` part in a
by-value struct/variant destructure or `match` (and still reject binding a
`Drop` type by value with E002 in the borrow pass), so SI-066's `own`-field
case can be tested end to end.

## SI-075. M5b review notes: invariants, codes, and pre-existing failures (ISS-406)

Status: decided 2026-12-17

Spec: `spec/borrow-checker.md` §10.1-§10.7, §10.12; plan "Handoff to M6"
(I1-I7).

Reading implemented and verified:

- Ownership lattice and joins: `own_join` 4x4 table and move-site
  provenance are covered by `tests/unit/test_chk_own.c`; move transfer,
  loop fixed point, reassignment, E002/E012 cases by
  `tests/unit/test_chk_moves.c`; drop elaboration, deletion, critical-edge
  splitting, implicit entry edges, renumbering and post-elaboration
  `sir_verify` by `tests/unit/test_chk_elab.c`.
- Q82/Q137 elaboration and `--explain-drops`: ownership fixtures under
  `tests/ownership/` (44 tests, 17 `.drops` goldens) pass; inserted drops appear as `DROP_INSERTED`, `implicit_drop`
  notes are emitted, and `explain_drops` prints the documented format.
- Invariants after `check_fn`: **I1** every surviving `ST_DROP` is of an
  `Owned` local (unreachable blocks are vacuous); **I5** trap/diverging
  calls have no successors and no drop points; **I7** elaboration calls
  `sir_number` and `sir_verify`; the targeted suites (`ownership`, `flow`,
  `match`, `exhaust`, `sir`) pass 140/140.
- `make -C compiler hdrcheck`, `make -C compiler test-unit -j8` and the
  targeted conformance run pass.

Pre-existing, unrelated full-conformance failures recorded (not addressed
by M5b; mostly M5a builder verification E399 and M4 generic-body debt):
`aggregates/ok_array`, `builtins/ok_from_int`,
`demand/ok_array_len_type`, `demand/ok_const_init_out_of_order`,
`demand/ok_expr_width_reentrant`, `generics/ok_add_constraint`,
`generics/ok_for_iterator_next`, `generics/ok_generic_construct`,
`generics/ok_index_constraint_has`, `generics/ok_index_generic_types`,
`generics/ok_inst_no_typeof`, `generics/ok_iterator_next`,
`generics/ok_methods_generic_type`, `generics/ok_out_two_improve`,
`generics/ok_qualified_op`, `generics/ok_qualified_op_user_requirement`,
`generics/ok_sat_method_lifetime`, `generics/ok_smoke_generic_fn`,
`generics/ok_unqualified_req_op`, `goldens/ok_aggregates_ok_array`,
`meta/g_meta_strings`, `meta/ok_g_fields_of`, `meta/ok_g_include_via_I`,
`meta/ok_g_include_via_rel`, `meta/ok_g_params_of`,
`meta/ok_g_variants_of`, `methods/ok_str_result`,
`quote/g_foreach_hand`, `quote/g_foreach`, `scripts/ok_map_check`,
`stdlib/ok_std_user_error`, `typeof/ok_local_const_array_len`,
`types/ok_rec_adt_indirect`. Full suite: 1259 passed, 33 failed.

## SI-076. Loan region mapping is the destination local's slot-0 variable (ISS-430; §10.6, §10.12)

Status: decided 2026-12-17 (with an open destination-shape assumption)

Spec: `spec/borrow-checker.md` §10.6, §10.12 phase 4;
`compiler/docs/sir.md` "Region inference" item 7.

Reading implemented: `RegionCx` has no per-loan map. `loanscope.c` recovers
the region of a loan `l` by finding the `ST_ASSIGN` whose rvalue is
`RV_REF` with `rv->loan == l` and taking the slot-0 region variable of its
destination place's root local (`build_lvar`, `loan_region_var`,
`dst_place_var`). `slot0_var` maps a static first slot to variable 0 and a
named lifetime slot to its universal variable (`1 + id`); an elided slot
uses `local_var0[local]`. This matches every builder-produced borrow:
`build_borrow.c`, `build_call.c`, `build_closure.c`, `build_for.c`,
`build_defer.c` and `build_pat.c` all assign `RV_REF` into a fresh borrow
temporary or binding local whose first canonical slot is the loan's region.

Assumptions / gaps:

- The mapping takes slot 0 of the root local and ignores place projections.
  If a future builder assigns an `RV_REF` directly into a field or another
  slot of an aggregate local (slot index > 0), the loan would be mapped to
  the wrong region. Today no builder does so; a per-loan `RVar` table in
  `RegionCx` would remove the assumption.
- An `RV_REF` whose destination local has no region slot (notably a
  by-value guard binding in `build_pat.c`, SI-071, whose loan is
  `LV_GUARD`) maps to `SIR_NONE`; `region_has` then treats the loan as in
  scope at every point (conservative). This is compatible with Q124's guard
  rule but is not region-precise.
- The lookup is linear in the number of blocks and statements per loan;
  `build_lvar` is O(statements) once per `loanflow_compute`, while
  `loan_region_var` inside `loan_in_scope` re-scans the body on every
  query. Fine for the unit-sized bodies of M5; e33's stress test should
  measure it.

## SI-077. Loan points and immediate-loan activation (ISS-430; §10.4, §10.12)

Status: decided 2026-12-17

Spec: `spec/borrow-checker.md` §10.4, §10.12 phase 4; Q81;
`compiler/docs/sir.md` "Region inference" item 7 and "Terminators".

Reading implemented: `loanflow_compute` first resets `reserve`/`activate`
to `SIR_NONE` and fills them from the final `sir_number` numbering:

- `reserve` is the `RV_REF` statement's own point (`block.first + si`, the
  state before the statement executes);
- a two-phase loan (`SB_MUT_2PHASE` or `two_phase != 0`) gets `activate` at
  the `TM_CALL` terminator whose `activate[]` first lists it
  (`block.first + nstmt`); a reserved loan never activated keeps
  `activate == SIR_NONE`;
- an immediate loan has `activate == reserve`, i.e. both at its creating
  `RV_REF` statement point.

The flow sets a loan's in-scope bit after its `RV_REF` statement, sets the
active bit immediately for a non-two-phase loan, and sets it at the call
terminator for a two-phase loan (only if still in scope). A block entry
state is the state before the block's first point executes;
`loan_in_scope(rcx, lf, l, pt)` therefore reports whether the loan is in
scope *before* point `pt` executes.

Consequences: an immediate Mut loan's `FEV_MUT_LOAN` event and its
`activate` point are the creating statement point, consistent with
`facts.c`'s event scan; a two-phase loan's event is the call terminator as
Design requires. `loan_in_scope` replays only in-scope (not active) bits, so
e15 must consult `LoanFlow.active_entry` or replay activation itself when
it needs "is this reserved/activated loan active at `pt`"; there is no
public `loan_active_at` API yet.

## SI-078. Loan flow is a may-analysis with entry-only bitsets (ISS-430; §10.4, §10.12)

Status: decided 2026-12-17 (with an e15 interface note)

Spec: `spec/borrow-checker.md` §10.4, §10.12 phase 4;
`compiler/docs/sir.md` "Region inference" item 7.

Reading implemented: the forward dataflow over loan bitsets joins block
entries with bitwise OR, so a loan is in scope at a point if some path from
its creation that stays inside its solved region reaches the point without
being killed. A `PJ_DEREF`-prefixed assignment to a prefix of the loan's
place kills the loan and clears its active bit. The result is filtered by
the solved region value at every statement successor point and at each
successor's first point. This is what accepts
`r = &a; use(r); r = &b; ^a; use(r)` and makes a loan escaping across a
loop back-edge live on the back-edge path.

Notes:

- `LoanFlow` stores only the block-entry `in_scope_entry` and
  `active_entry` bitsets. `loan_in_scope` replays a single loan through
  one block; there is no per-point query for the active bit and no API that
  returns the in-scope set at a point. e15 may use the entry bitsets plus
  replay or add a helper; e12/e21 may need the same.
- Union at joins is deliberately a may-analysis; conflict checks must treat
  "in scope on any path" as a conflict candidate, and diagnostics name the
  path/provenance rather than an intersection.

## SI-079. `region_explain` is a greedy first-cause walk, not a proof chain (ISS-430; §10.5, §10.12)

Status: decided 2026-12-17

Spec: `spec/borrow-checker.md` §10.5, §10.12 phase 3;
`compiler/docs/sir.md` "Region inference" item 9.

Reading implemented: `region_explain(rcx, var, elem, id, diags)` walks
`RegionCx.cons` backwards from `var`, taking at each step the first
constraint (in recorded constraint order) whose `longer` is the current
variable, whose `shorter` already contains `elem` in the final solved
`val`, and whose `shorter` has not been visited. It stops at the variable
that has no such incoming constraint and prints the notes from that seed
outwards with each constraint's `reason` and source point, plus a seed note
(live local/point, universal lifetime/end marker, or `static`).

Limitations, accepted for M5 diagnostics:

- The walk is greedy and does not search for a shortest or unique chain.
  With multiple incoming constraints or a cycle it can reach a variable
  that still has an explanation but whose alternate incoming path was
  already visited; that variable is then described as a seed. The chain is
  therefore a valid derivation under the recorded `val`/`cons` for the
  common case, but not a guaranteed certificate.
- It ignores variance direction: it uses only solved containments, so it is
  sound as an explanation of containment but does not by itself prove that
  a particular variance rule fired.
- It reads the final `val` table and `cons` list, so it is deterministic
  and independent of solver iteration order, as required for diagnostics.
  `test_chk_regsolve.c` covers a linear chain and cycle termination.

## SI-080. Facts replay differs from the loan/region state (ISS-430; §10.12 phase 6)

Status: open (M5d/M5e integration)

Spec: `spec/borrow-checker.md` §10.12 phase 6; `compiler/docs/sir.md`
"--dump-facts"; plan Design "The M7 event interface", row e21.

Reading implemented: `facts.c` (d19) implements not only `facts_build`,
`facts_at`, `facts_body` but also `facts_state`, `facts_loan_live` and
`facts_loop_invalidated`, which the plan assigned to e21 (`facts_state.c`;
that file does not exist). Both state and loan sets are stored per block
entry and replayed by walking the block's statements from the entry.

Divergences found:

- `facts_loan_live` copies `LoanFlow.in_scope_entry[blk]` and replays only
  `RV_REF` creation and deref-prefix kills. It does not re-apply the
  per-point solved-region filter that `loanscope.c` applies, so a loan
  created inside a block can be reported live at later points of the same
  block after its solved region has ended. It also exposes in-scope status
  only; two-phase activation is available only through
  `SirLoanInfo.activate`.
- `facts_state` replays statement transfers only (whole-local assign,
  `SO_MOVE`/`RV_CLOSURE` operands, `ST_FREE`, `DROP_EXPLICIT`,
  `ST_CONSUME`). A call terminator's argument moves and destination write
  are already reflected in the entry state of successor blocks, so queries
  within a block are correct for state *before* each point; a query at a
  call terminator point sees the state before the call's own transfers,
  matching `State[P] before the point executes`.
- `facts_build(NULL, body, NULL, NULL)` is supported (zeroed entry tables,
  empty loan sets) and used by unit tests; it must not be treated as a full
  M7 fact set.

Open: e21 should reconcile facts replay with the loan flow (either replay
the region filter, store per-point loan sets, or document that M7 must
also consult `BodyFacts`/`SirLoanInfo`). No M5c conformance fixture depends
on facts yet.

## SI-081. `sig_alpha_equal` assumes non-region shape equality and pairs >8 free lifetimes by index (ISS-430; Q154, §10.6)

Status: decided 2026-12-17 (with an e22 precondition)

Spec: `spec/borrow-checker.md` §10.6, Q154; `spec/generics.md` (implementation
bound functions).

Reading implemented: `sig_alpha_equal(a, b)` compares receiver mode,
`diverges`/`unsafe`, parameter count and lifetime count; every canonical
slot of every parameter and of the result (`SG_STATIC` only with
`SG_STATIC`, `SG_TPARAM` with the same index, `SG_LIFE` under a consistent
bijection of lifetime indices); and exact equality of the declared and
implied outlives-bound sets under that bijection. It rejects subsumption
(`static` in place of a named lifetime, extra/missing bounds) and
out-of-range indices.

Assumptions / limits:

- **Shape precondition.** It compares slot sequences only; it does not
  compare the non-region type shape (element/pointee types, ADT identity,
  tuple/parameter counts, const arguments). Two signatures such as
  `fn(ref(a, i32)) -> ref(a, i32)` and `fn(ref(a, u32)) -> ref(a, u32)` have
  identical slots and compare equal. The caller (`unit_checks`, e22) must
  verify that the two callable types are equal modulo regions before
  calling this function. The c46 tests only exercise hand-built
  `SirSig` slot patterns, not shape mismatches.
- **Free lifetime search.** Lifetimes that appear only in bounds and not in
  a slot type are searched exhaustively up to 8 unmatched parameters; with
  more than 8 they are paired in index order and the bounds checked under
  that pairing. That can reject a signature that has some other valid
  renaming (false negative), and accepts only when the index-order pairing
  itself implements the bounds. A signature with >8 lifetime parameters
  occurring only in bounds is therefore treated conservatively.

## SI-082. Requirement-operation elision is tested through the hand-built fallback (ISS-430; Q154, §10.6)

Status: open (M5c/M5d-M4 integration)

Spec: `spec/borrow-checker.md` §10.6, Q154, SI-047; plan c13/c42.

Reading implemented: `sig_elide` handles `DK_REQ_OP` through `src_from_op`:
when a `GenCtx` protocol table is available it looks up the `Req` and
`ReqOp` by declaration, takes `rop->sig` as the `TY_FN`, `rop->self` as
the receiver mode, and the protocol's and operation's declared
`GParam` lifetimes/bounds (`fill_op_lifetimes`); otherwise it falls back to
the operation's own `TY_FN` and the receiver encoded in its first
parameter.

Unit coverage: `test_chk_elide.c::test_requirement_op_elision` builds a
`HirDef` with `kind = DK_REQ_OP` and a bare `TY_FN` while
`CheckCx.gen` points at a zeroed `GenCtx` (empty protocol table), so it
exercises only the fallback path (one elided lifetime, `SG_LIFE`/`SG_TPARAM`
slots, result ambiguity E010). The primary path through real M4 `Req`/
`ReqOp` records — protocol-level lifetime parameters, `rop->self`,
declared bounds, `ast_self_index` — has no unit or conformance test yet.
e22/e60 (or a real protocol-operation fixture) should add one before
relying on Q154 E300 in `unit_checks`. e60 update: the conformance fixtures
`tests/borrow/ok_requirement_lifetime_sig.craft` and
`err_requirement_lifetime_sig.craft` now exercise the real M4 protocol
operation path, and the unit fallback remains as recorded (SI-100).

## SI-083. Drop-Check profile: fixed-point cap and coverage (ISS-430; §10.4, Q192/Q207, SI-067)

Status: decided 2026-12-17 (with an M5e coverage note)

Spec: `spec/borrow-checker.md` §10.4, Q192/Q207, SI-067;
`compiler/docs/sir.md` "Region inference" item 3.

Reading implemented: `drop_slots` computes a per-declaration profile (one
bit per lifetime parameter, `NONE`/`REC`/`FULL` per type parameter) by a
monotone fixed point over fields and variant payloads plus the `Drop`
implementation (`dk_rule2`): a `Drop` implementation makes every lifetime
argument live and every type argument live unless the implementation's
`may_dangle` bit (in the implementation's full generics list, SI-067) says
otherwise; `own`/`gc` recurse (treat the argument as `may_dangle`);
`Held(a, T)` has no data and no drop; leaf borrows (`ref`, `mut`, slices,
`str`, `ptr`, `fn`) use no lifetime; `dyn_own` is fully live, `dyn_ref`/
`dyn_mut` not. A drop-bearing declaration whose `Drop` implementation is not
in the table is read conservatively (all slots live).

Coverage in `test_chk_slots.c`: `Vec(ref(a, T))` with `may_dangle(T)`
accepted; non-`may_dangle` `Audit(ref(a, T))` live; a guard `Scratch(a)`
and a wrapping struct; leaf borrow rows; `own(Audit(ref(a, i32)))`;
`Held`; recursive `Rec(a)`/`RecPlain(a)`; conservative missing table;
`may_dangle` bit offset (bit 1 after a leading lifetime vs bit 0). Also
`test_chk_liveness.c::test_dropck_leaf_borrows` checks drop-live slots.

Gaps:

- The fixed point runs at most 64 passes without checking convergence. The
  lattice height bounds the number of passes needed by a dependency chain
  longer than 64 declarations; such a chain would under-approximate
  silently (conservative in the wrong direction). No test reaches the cap.
- The `may_dangle` test ignores bits >= 32 (`pj->idx < 32`); an implementation
  with more than 32 generics treats higher type parameters as not
  may-dangle.
- No test covers `gc(T)` on drop, an implementation with const arguments, or
  mutual recursion through two drop-bearing types; there are no `.craft`
  conformance fixtures for `drop_slots` yet (the e4x ownership suites use
  hand SIR/mock types).

## SI-084. M5c review notes: invariants, verified tests, and stage boundary (ISS-430)

Status: decided 2026-12-17

Spec: `spec/borrow-checker.md` §10.4-§10.6, §10.12; plan Design
"Region inference" items 1-9, D10; `compiler/docs/sir.md` "Region inference".

Invariants verified by reading and the unit suites:

- **No region data in SIR.** Regions live only in `RegionCx`; `SirTy` is an
  M3 type seen through `TyView`, and `tyview_real.c` wires `slots` and
  `drop_slots` to `ty_slots`/`drop_slots` (c30, checked by
  `test_chk_slots.c::tyview_real_wiring`). A type parameter has no slots
  (D10).
- **Variable layout.** Variable 0 is `static` and contains every element;
  variables `1..nuniv` are universal lifetime parameters seeded with every
  body point plus their closure's end markers; then one chunk per local
  (`local_nslots[l]` = `ty_slots` count) then one scope variable per
  `IN_SCOPE_ENTER` terminator in block order (`test_chk_region_core.c`
  covers allocation and `regions_scope_var`/count; `test_chk_regsolve.c`
  covers universal seeding/justification and E010).
- **Liveness.** `live_compute` runs backward use-live and drop-live over
  the numbered CFG; `regions_liveness` adds every use-live point to all
  slot regions, and for drop-live-only locals only the slots selected by
  `drop_slots` (`test_chk_liveness.c` covers loops, joins, projected
  destinations, `ST_FREE`/`ST_CONSUME`/`ST_STORAGE_*`, drop-live, leaf
  borrows; `test_chk_slots.c` covers masks).
- **Solver.** `regions_solve` deduplicates constraints in place keeping the
  first occurrence, computes the least fixed point of `longer |= shorter`
  with a worklist, and ignores out-of-range ids; returns 1 only when
  variables exist without a value table (`test_chk_regsolve.c`: fixed
  point, duplicate dedup, cycles, universal regions, chain explanation).
- **Elision and slots.** `sig_elide` is the only elision pass and reports
  E010; `sig_of` caches positives and negative entries per declaration id;
  `sig_instantiate` allocates a fresh contiguous block per call and expands
  `SG_TPARAM` through the caller's type arguments
  (`test_chk_elide.c`, `test_chk_region_core.c`,
  `test_chk_variance.c` for variance tables and `Held`/`dyn_own`/
  recursion/interior invariance).
- **Stubs boundary.** `regions_run` and `conflict_run` remain no-ops
  (`stub_regions.c`, `stub_conflict.c`) as the stage plan requires ("No
  pass changes yet"). Consequently M5c has **no conformance fixtures**: all
  region, elision and loan coverage is unit-level over hand-built SIR and
  the mock `TyView` (`test_chk_variance`, `test_chk_slots`,
  `test_chk_elide`, `test_chk_regsolve`, `test_chk_liveness`,
  `test_chk_loanscope`, `test_chk_sigcmp`, `test_chk_region_core`).

Commands run at review time (branch `craft-m5-c50`, base `118bea7`):

- `make -C compiler -j8 build` — pass.
- `make -C compiler hdrcheck` — pass.
- `make -C compiler test-unit -j8` — 168 passed, 0 failed (includes all
  eight M5c unit binaries plus M5a/M5b/M5d unit tests).
- `sh compiler/tests/run.sh sir` — 32 passed, 0 failed.
- `sh compiler/tests/run.sh ownership` — 44 passed, 0 failed.
- `sh compiler/tests/run.sh -j 8` (full baseline, repeated after the
  comment fixes) — 1253 passed, 39 failed, 0 skipped, 0 xfail; the 39
  failures are pre-existing M5a/M5d/M4 debt recorded in SI-091,
  not M5c (no region pass is active). A first full run reported 1252/40
  because `native/ok_bounds` failed transiently; it passed in the rerun
  and in the isolated `native` area run.

Remaining M5c gaps (to be closed by e12/e13/e15/e21/e22/e33):

- `regions_run`/`conflict_run` are still stubs; no end-to-end `.craft`
  borrower diagnostics exist yet.
- No constraint generation consumes `sig_instantiate` / `CallInst` yet; no
  `IN_SCOPE_ENTER` scope-point fill; no loan-region constraint
  (`rl: dst_slot0`) is generated by a pass yet. The unit tests build
  `RegionCx` values directly.
- `loan_in_scope` has no active-bit query and uses O(body) lookups per
  call (SI-076, SI-078).
- `facts_loan_live` does not apply the region filter (SI-080).
- Requirement-op elision primary path untested (SI-082).
- `region_explain` is heuristic (SI-079); drop profile cap (SI-083).
- Closure child signatures carry no region slots (`build_closure.c`
  comment); M5c's slot code takes named declaration signatures.
- Stale comments fixed during review: `variance.c`/`tyslots.c`/`dropck.c`
  now name `check/slots.h` as the declaration header, `sigcache.[ch]`
  reference design item 4 (not the nonexistent item 17), `regvars.c` names
  the d12/e12 constraint pass, `check.h` states the three registered-pass
  phases and the actual `check_fn` order, and `build_expr.c`/`build_call.c`
  no longer claim the closure/goto/intrinsic accessors are unimplemented.

## SI-085. M5c header additions beyond the a03 scaffold (ISS-430)

Status: decided 2026-12-17

Spec: plan Interfaces "Headers owned by M5" (a03 scaffolds `check.h`,
`facts.h`, `region.h`, `sig.h`, `own.h`).

Reading implemented: the M5c tasks added private headers without editing
the a03 scaffold signatures: `check/slots.h` (variance/slots/drop_slots),
`check/sigcache.h` (`CallInst`, `sig_instantiate`), `check/regvars.h`
(`regions_new_vars`, `regions_slot_var`, `regions_scope_var`,
`regions_scope_count`), `check/univ.h`, `check/liveness.h` (`Live` API),
`check/intrin_rules.h` (d12) and `check/unsafe_setjmp.h` (d15). The public
entry points in `region.h`/`sig.h`/`check.h` match the plan's names and
signatures. `regions_new_vars` appends variables to the arena-owned
`RegionCx.val` table and keeps a process-global capacity side table keyed
by `(RegionCx *, val)`; this is single-threaded-compiler safe but is a
process-lifetime allocation, not per-body state.

## SI-086. M5a stage review: exit criteria and verified tests (ISS-383)

Status: decided 2026-12-17

Spec: `compiler/docs/sir.md`; plan Design "Position in the pipeline",
"Builder rules", "The M7 event interface", "Handoff to M6"; stage M5a exit.

Stage exit criteria status:

- **Every function of every `tests/sir` case lowers, verifies and dumps to
  its golden** — implemented: `sh compiler/tests/run.sh sir` reports 32
  passed, 0 failed (the a52-a58 suites cover straight/control/exits/defer/
  calls/assign/diverge/generic/global, and every `.craft` has its `.sir`
  golden).
- **The passes after the build are stubs** — true when a58 landed; at this
  review (base `118bea7`) M5b's diverge/moves/elab/explain and M5d's
  unsafe/goto/facts have replaced their stubs, M5c's `regions_run` and
  `conflict_run` and M5d's `sendsync_run`/`gcroots_run`/`unit_checks`/
  `ssapi` stubs remain as the plan's staged boundary requires.
- **`craft --check --dump-sir` works on the grammar-valid subset M3 types**
  — implemented for the typed subset exercised by `tests/sir` (mode
  `borrowck`; runner uses `craft --check --dump-sir` and compares the
  golden).
- **No `docs/plans` references in `compiler/src/` or `compiler/tests/`** —
  verified with a grep over both trees (no matches).

Tests run at review time (branch `craft-m5-c50`, base `118bea7`):

- `make -C compiler -j8 build` — pass.
- `make -C compiler hdrcheck` — pass.
- `make -C compiler test-unit -j8` — 168 passed, 0 failed (includes
  `test_sir_body`, `test_sir_dump`, `test_sir_hdrs`, `test_sir_closure`,
  `test_m5d_goto`, `test_m5d_facts`, all `test_chk_*`).
- `sh compiler/tests/run.sh sir` — 32 passed, 0 failed.
- `sh compiler/tests/run.sh ownership` — 44 passed, 0 failed.
- `sh compiler/tests/run.sh -j 8` (full baseline, final run) — 1253
  passed, 39 failed, 0 skipped, 0 xfail (see SI-091; not tackled by this
  review; an earlier run reported 1252/40 because of a transient
  `native/ok_bounds` script failure).
- The full `make -C compiler test` (which also runs test-cli and fragment
  tests) was not run in this review; the conformance baseline above is not
  green because of pre-existing debt.

## SI-087. User `Iterator`/`IntoIter` `for` silently lowers no loop body (ISS-383; Q85, Q185)

Status: open (M3/M5 boundary gap)

Spec: `spec/language.md` §8.5, Q85, Q185; `compiler/docs/sir.md` "Builder
rules" (`for` row).

Reading implemented: M3's `sugar_for.c` types a `for x in e` over a user
`Iterator(I, T)` or `IntoIter(C, I)` + `Iterator(I, T)` type and keeps it
as `HS_FOR` with `NK_FOR_IN`. The M5a builder `build_expr.c` dispatches
`HS_FOR` + `NK_FOR_IN` to `bld_for`, and `bld_for`'s `for_elem` only
handles built-in ranges, arrays, slices, `slice_mut` and `str`: for any
other iterable type it returns immediately (`build_for.c` line 423,
"user Iterator/IntoIter protocol"). No loop blocks, no `next()` calls and
no body are emitted; the function's remaining statements continue as if
the loop were not written.

Observed with a small probe (a `for x in it` over a `struct It` with an
`Iterator(It, i32)` implementation): `craft --check --dump-sir` exited 0 and
`main`'s SIR contained no loop, no `next` call and no body. The existing
`tests/generics/ok_for_*.craft` fixtures are check-only and do not dump SIR,
so this silent omission is not caught by them. Implementing the protocol
loop is not a small fix; it belongs with the protocol lowering (M4/M5e or
a follow-up SIR task). Until then, a user `for` loop has no SIR semantics.

## SI-088. `defer (e)` lowering workarounds and known gaps (ISS-383; Q79, Q81)

Status: open (sirbuild.h interface gaps)

Spec: `spec/control-flow.md` §1; `spec/borrow-checker.md` §10.3, §10.4
(Q79/Q81), §10.12 phase 1; `compiler/docs/sir.md` "Statements".

Reading implemented in `build_defer.c` (a30), with the workarounds recorded
in its header:

1. `BldScope.defers` stores only `const HirBlock *`, so an error-defer bit
   and its binder have no slot. `bld_defer` registers a private
   `ErrDeferBlock` (whose first member is the `HirBlock`) with a sentinel
   scope kind `DEFER_ERR_SCOPE_KIND` (real M2 scope kinds are small
   non-negative integers; the SIR builder never reads `HirBlock.scope`);
   `bld_defer_copy` recognizes it. A plain `defer` registers `s->then`.
2. `bld_defer_copy` is not told which exit edge it is lowering for and
   `sirbuild.h` has no `bld_defer_is_err` predicate, so the run-time tag
   switch (`SW_DEFER_ERR` on `_0`'s discriminant) is emitted on **every**
   copy of a `defer (e)`, including fall-through, `break`, `continue` and
   `goto` edges. Per `control-flow.md` §1 it must run only on `return`/`?`
   edges; on other edges `_0` is not the value being returned. `bld_exit`
   must skip the body on non-return edges (or the header must pass the
   `BldExitKind`/predicate).
3. `TyView` has neither a discriminant/tag type accessor nor a borrow-type
   constructor. `sir_verify` requires a non-NULL type on every rvalue and
   operand, so the discriminant read and switch operand borrow an existing
   no-drop scalar local's type when present and otherwise use the result
   enum type; the discriminant scratch local falls back to a NULL type so a
   drop-bearing enum is not made a drop owner. `build_match.c` needs the
   same tag type for enum decisions; a `TyView` tag hook resolves both.
4. The front end does not declare the `defer (e)` binder `e` in the body
   scope (M2/M3 reports E200 on a use of `e`), so `bld_defer_copy` emits the
   binding only when the front end has put a `DK_LOCAL` named `e` in the
   block's scope (typed `ref(_, E)`). The tag switch itself does not depend
   on it. The `e` borrow uses `LV_USER` (no defer-specific loan flavor
   exists); it is formed inside the copy so its loan lives only during the
   body (Q79: no loan at the `defer` statement).

Covered by the `tests/sir/ok_defer_lifo.sir`, `ok_defer_nested.sir` and
`ok_defer_err.sir` goldens and the M5b ownership defer fixtures; the
error-defer edge restriction remains an open M5a header gap.

## SI-089. Builder placeholders for constructs without SIR kinds (ISS-383; §7.1, Q146, §7.5)

Status: decided 2026-12-17 (M6/M7 follow-up)

Spec: `spec/language.md` §7.1/Q146, §7.5; `spec/borrow-checker.md` §10.4;
`compiler/docs/sir.md` "Rvalues"/"Places".

Reading implemented (recorded in the a35/a21/a32 headers):

- **`HK_VIEW` (range-index slice/str view)** has no SIR rvalue, builder or
  place representation. `build_expr.c` evaluates the base place and both
  bounds for their side effects and records an opaque constant of the view
  type, preserving the `HK_VIEW` node in `SirOrigin.hexpr` for M6.
- **Non-place item designator** (function or method used as a value) has
  no SIR rvalue; it lowers to an opaque constant of the function type with
  the designator in the origin.
- **`sizeof`/`alignof` in run-time position** lower to an opaque constant
  of type `usize` (`SO_CONST` with `k == NULL`); no TyView query reports
  layout. M6 lowers the concrete value from the origin.
- **Raw-pointer indexing** cannot carry an offset in `PJ_INDEX` while
  keeping `p[k]` out of the constant-index disjointness rule, so it is
  lowered to the loan place `*p` (`borrow-checker.md` §10.4: loan rules
  are those of `*p`) and the key is evaluated only for side effects.
- **Constant-index dump spelling**: `place.c` encodes a compile-time index
  as `PJ_INDEX` with `key == SIR_NONE` and `idx == K` (ISS-706);
  `dump.c` prints `[*]` for `key == SIR_NONE`, i.e. a constant index dumps
  as `[*]` and a run-time key as `[_k]`. This is the opposite of the
  intuitive spelling; the comment in `build_place.c` records it and the
  goldens encode the current output. Changing it is an M6/dump follow-up
  touching every golden with an index.
- **Place-forming calls and assignment order**: `build_assign.c` evaluates
  place operands, then the RHS, then the place-forming call, and has a
  `deferred_fallback` path for residual unsupported spines that lowers the
  target after the RHS. M3/M4 index desugaring is expected to eliminate
  those spines; the fallback keeps SIR valid when it is reached.

## SI-090. Builder interface workarounds around the a02 `sirbuild.h` (ISS-383)

Status: decided 2026-12-17 (header is frozen; workarounds documented)

Spec: plan Interface `src/sir/sirbuild.h`, D2 (shared scaffold headers are
not edited by code tasks); `compiler/docs/sir.md`.

Reading implemented:

- **No `in_unsafe` bit on `Bld`.** `build_ctrl.c` records the statement
  and block ranges emitted while lowering an `unsafe` block and stamps
  `SF_UNSAFE` on their statements and terminators afterwards, skipping the
  `ST_UNSAFE_BEGIN`/`ST_UNSAFE_END` markers. `build_call.c` leaves the
  `SF_UNSAFE` flag of call terminators 0 for the same reason; the M5d
  unsafe pass must therefore treat the marker ranges as the unsafe region
  (it does — `tests/unsafe` 28/28 in the full baseline).
- **No goto label table / scope serial on `Bld`.** `build_goto.c` reuses
  `Bld.labels` for label targets and a reserved key for its serial, and
  borrows `BldScope.brk` on non-loop scopes. `build_scope.c` exposes no
  "leave scope without popping" primitive, so the snapshot exit sequence
  repeats drop/retire order and reads the scope-depth tag stored in the
  high bits of `SirLocalDecl.flags` (bits 10..15) and the retired bit
  (bit 7) of `SirLocalDecl.scope_kind`.
- **M3 does not resolve `goto` labels or reject undefined labels.** An
  unresolved forward label leaves the placeholder trap and produces no
  diagnostic; a later sema pass should resolve labels (break/continue
  labels are resolved already).
- **Guard by-value binding type.** `TyView` has no borrow-type constructor;
  `build_pat.c` gives a by-value guard binder a copy for `Copy` parts or an
  `LV_GUARD` shared loan, and `build_match.c` enforces Q124 with a
  block-scan (SI-071 in covers the open M3/TyView fix).
- **Closure captures (M5d d10).** Borrow captures use `ref(_, V)`/`mut(_,
  V)` uniformly; the Q122 reborrow/deref-borrow shapes of capturing an
  `own`/`gc`/`mut`/`ref` variable are a known gap (the HIR still refers to
  the variable with its declared type). The child closure signature is
  built from its function type and has no region slots filled
  (`build_closure.c`), which is an M5c/M5d boundary note.
- **Match tag type.** `build_match.c` uses the same scratch-type workaround
  as `build_defer.c` for enum discriminants (no TyView tag accessor).

## SI-091. M5a stage conformance baseline at 118bea7 (ISS-383)

Status: decided 2026-12-17 (pre-existing debt; not addressed here)

Spec: `compiler/docs/testing.md`; SI-075 baseline; issue
ISS-406/ISS-430.

Reading implemented: the full conformance run
`sh compiler/tests/run.sh -j 8` at base `118bea7` reports **1253 passed,
39 failed, 0 skipped, 0 xfail** in the final run (per-area: `sir` 32/32,
`ownership` 44/44, `borrow` 14/14, `unsafe` 28/28; the remaining failures
are outside those areas). An earlier full run reported 1252 passed, 40
failed: the only difference was `native/ok_bounds` (`craft build` script),
which passed on the rerun and in the isolated `native` area (58/58); it is
a parallel-run timing/build flake, not a semantic failure.

33 of the 39 failures are exactly the pre-existing M5a/M4 debt listed in
SI-075 (`aggregates/ok_array`, `builtins/ok_from_int`,
`demand/*` 3, `generics/*` 14, `goldens/ok_aggregates_ok_array`, `meta/*`
6, `methods/ok_str_result`, `quote/g_foreach_hand`, `quote/g_foreach`,
`scripts/ok_map_check`, `stdlib/ok_std_user_error`,
`typeof/ok_local_const_array_len`, `types/ok_rec_adt_indirect`).

6 additional deterministic failures appeared after SI-075 was written,
all caused by M5d's `unsafe_run` (d14, merged in `118bea7`) reporting
**E400** on foreign and raw-pointer calls in tests that do not wrap them
in `unsafe`: `cinclude/g_cinclude_unqualified_skips_free`,
`cinclude/g_use_c_cinclude`, `quote/g_print`, `quote/g_print_types`,
`quote/ok_expr_macro`, `resolve/ok_unsafe_foreign`. They report "calling
an `unsafe` or foreign function requires `unsafe`" or "reinterpreting
memory through a pointer cast requires `unsafe`". These are outside
M5a/M5c scope and are left to the agent that owns M5a conformance debt.

## SI-092. M5a remaining gaps and pending integration (ISS-383)

Status: open

Spec: plan stages M5a-M5e; `compiler/docs/sir.md`.

- **User `Iterator`/`IntoIter` `for`** silently emits no body (SI-087).
- **`defer (e)`** tag switch fires on every exit edge and binder handling
  depends on front-end scope plumbing (SI-088).
- **Opaque SIR values** for `HK_VIEW`, item designators, `sizeof`/`alignof`
  and raw-pointer index places need M6 lowering (SI-089).
- **Frozen-header workarounds** (unsafe bits, goto table/serial, guard
  borrow type, match/defer tag type, closure capture shapes, closure child
  signature slots) remain until the headers and TyView are extended
  (SI-090).
- **Remaining stubs** at this review: `regions_run`/`conflict_run` (M5e
  e13/e15), `sendsync_run` (d17), `gcroots_run` (d18), `unit_checks` (e22)
  and `stub_ssapi.c` (d16); facts replay lives in `facts.c` rather than the
  planned e21 `facts_state.c` (see SI-080).
- **Pass order comment**: `check_fn.c` runs registered passes in three
  phases (`CP_AFTER_ELAB`, `CP_AFTER_CONFLICT`, `CP_AFTER_UNSAFE`); the
  `check.h` header comment was updated to match (the plan diagram lists
  only one registered-pass slot).
- **Full `make -C compiler test`** and the CLI/fragment suites were not
  re-run in this review; the conformance baseline remains red for the
  pre-existing failures in SI-091.
- Stale-comment fixes made during review: `build_expr.c`/`build_call.c`
  now state that the closure, goto and intrinsic-table accessors are
  implemented in their own files; `check.h` states the three registered
  pass phases and actual `check_fn` order.

## SI-093. M5d stage review: coverage, verified tests and residual baseline (ISS-454)

Status: decided 2026-12-18

Spec: plan Design items 20-26 and 33, rows d40-d50; `compiler/docs/testing.md`;
`compiler/docs/spec-issues.md` SI-075/SI-091/SI-036.

Implementation covered by the review:

- **Send/Sync (`sendsync.c`, `sendsync_check.c`, `tab/sendsync.def`).** The
  13 structural rows of concurrency.md §3 are represented in the table and
  exercised in `test_chk_sendsync.c` (every row, nested aggregates/arrays/
  tuples/enums/recursive ADTs, `Task(s,T)`, guards, `Cell`/`RefCell`/`Rc`,
  `dyn_*` bounds, explicit `unsafe implement Send/Sync` and its propagation
  through a containing aggregate/borrow, the M4 `GenHooks` installation and
  multiple E304 violations in one hand-built `IN_TASK_START`).
- **Unsafe boundary, target features and setjmp (`unsafe.c`,
  `unsafe_setjmp.c`, `unsafe_ops.def`).** `test_chk_unsafe.c` now exercises
  every operation class both outside and inside `unsafe`, including
  `SCK_BORROW_TO_RAW` and `SCK_OTHER` pointer reinterpretation, all
  `IF_UNSAFE` intrinsic rows, `var` global read/write/borrow vs `const`,
  unsafe markers carried across a terminator, the `target_features` target/
  caller-superset/in-unsafe cases, and an `unsafe fn` body proving that the
  body is not an unsafe region. The E407 position/transparent-unsafe/owner/
  `defer` rules are covered in `test_chk_unsafe.c` and in the new
  `tests/unsafe/` fixtures.
- **Facts (`facts.c`, `facts_dump.c`).** The new `test_chk_facts.c` covers
  two-phase Mut loan events at the activation call terminator, raw exposure
  from both `RV_CAST` and `raw_ptr`, unsafe enter/exit markers, closure and
  task capture Mut loans, CSR ordering, deterministic dump, block-entry
  replay of ownership and loans (including RV_CLOSURE moves and a deref
  kill) and natural-loop invalidation from statements and call terminators.
  The earlier `test_m5d_facts.c` remains as the d19/d20 dump/kill suite.
- **Conformance wave d43-d49.** New `tests/unsafe` fixtures cover review6
  R6-08 (3) and R6-14 call (2), E400 variants (extern call, unsafe-fn body,
  raw-to-owner conversion, union read, volatile write, reinterpret cast),
  E401 globals and Q143 drop behavior, E403 goto variants and goto exit
  drops, E407 setjmp forms, E400 vec-unchecked and target-features forms.
  New `tests/borrow` fixtures cover E013 (owner payload in `gc`), E320/E013
  arena calls and the drop-free accept side; `tests/borrow/*.pending` park
  the E304/scope cases with `// skip: needs M9`. New `tests/sir` closure
  goldens cover `ref`, `mut`, `own`, `gc` and a multi-entry capture list.

Commands run at review time (branch `craft-m5-d40`, base `4444bf8` plus the
task changes):

- `make -C compiler -j8` — pass (`-std=c11 -Wall -Wextra -Wpedantic -Werror`
  with ASan/UBSan; no leaks).
- `make -C compiler hdrcheck` — pass.
- `make -C compiler test-unit -j8` — **171 passed, 0 failed** (includes the
  new `test_chk_facts`, and the extended `test_chk_sendsync` /
  `test_chk_unsafe`).
- `sh compiler/tests/run.sh unsafe sir borrow` — **115 passed, 0 failed**
  (unsafe 58, sir 38, borrow 19).
- `sh compiler/tests/run.sh --selftest` — all nine runner selftests ok.
- `make -C compiler qcheck` — exit 0, no unknown rows (rows: 205 total,
  125 covered, 80 untested; the pre-existing `// q: Q143 Q401` typo in
  `tests/sir/ok_global_var.craft` was corrected to Q53 with the same header
  length so the SIR golden offsets stay unchanged).
- `sh compiler/tests/run.sh -j 8` — **1315 passed, 18 failed, 0 skipped,
  0 xfail**. The 18 residual failures are all pre-existing and outside M5d
  diagnostics (none is E304/E400/E401/E403/E407):
  - E399 SIR verification after the builder (M5a/b builder or generic-body
    lowering): `builtins/ok_from_int`, `generics/ok_for_iterator_next`,
    `generics/ok_index_constraint_has`, `generics/ok_iterator_next`,
    `generics/ok_out_two_improve`, `generics/ok_qualified_op`,
    `generics/ok_qualified_op_user_requirement`,
    `generics/ok_unqualified_req_op`, and `scripts/ok_map_check`
    (`spec/examples/map.craft` `slot_of`/`hash_key`).
  - E002 ownership false positives on generic bodies (M5b/M3 boundary):
    `generics/ok_add_constraint`, `generics/ok_generic_construct`,
    `generics/ok_index_generic_types`,
    `generics/ok_methods_generic_type`, `generics/ok_smoke_generic_fn`.
  - E010 lifetime inference in an M3 method body: `methods/ok_str_result`.
  - C-emission name collision and a where-body E399:
    `stdlib/ok_std_user_error`.
  - ASan stack overflow in recursive GC-carrying ADT classification:
    `types/ok_rec_adt_indirect`.
  Eight earlier E400 false failures (cinclude/quote/resolve tests calling
  foreign functions without `unsafe`) were fixed by wrapping the calls in
  `unsafe`, per §12.2.

## SI-094. `--target-key=K=V` was documented in M2's plan but not implemented (ISS-454; Q204, Q202)

Status: decided 2026-12-18 (driver gap fixed here)

Spec: `spec/memory.md` §3, `spec/modules-and-tooling.md` §5, Q158;
`docs/plans/compiler-m2-resolve-modules-ct.md` b21 lists
`--target-key=K=V` overrides; M5d d49 uses
`--target-key=features=avx2,fma`.

Reading implemented: `Options` in `src/driver/options.h` had `--ptr-bits`
but no `target_keys`, and no option row existed. `options.c` now has a
repeatable `--target-key=K=V` row, and `cmd_target_cfg` applies every
override through `tcfg_set` after the host defaults, `--release`,
`--freestanding`, `--test-mode` and `--ptr-bits`. A malformed key/value is
a usage error (exit 2). Because `tcfg_set` allocates lists/strings, all
three commands that build a `TargetCfg` (`check`, `compile`, `build`) and
the error paths of `cmd_target_cfg` now call `target_free`; this keeps the
ASan leak checks clean.

Assumption: the M2 plan's other target-file overrides named in SI-044
(`--endian`, `--usize-bits`, named binding options) remain unimplemented;
only `--target-key` is added because d49 requires it.

## SI-095. Imported compiler-provided unit stubs lost `provided`, so `std/setjmp` intrinsics became foreign calls (ISS-454; Q157, E407)

Status: decided 2026-12-18 (M2/M5 boundary bug fixed)

Spec: `spec/modules-and-tooling.md` §5, `spec/lib/setjmp.md`,
`spec/language.md` §3.1/Q147; plan `check/tab`, d15/d16.

Reading implemented: `exports_from_sci` builds `HirDef` stubs in a fresh
`HirUnit` but never copied `mod->provided` to `e.unit->provided`. A unit
imported from its `.crafti` therefore had `unit->provided == false` even when
`modules_load` had read `(provided yes)`. `build_call.c:def_intrin` tests
`d->unit && d->unit->provided || d->flags & DF_INTRINSIC`; a bodiless
`pub unsafe fn setjmp` has `DF_UNSAFE` but not `DF_INTRINSIC`, so the call
lowered as `CL_FN` (a foreign/unsafe call) instead of `CL_INTRINSIC
IN_SETJMP`. E407 checks never ran and the call carried the wrong lowering.
`exports.c` now sets `e.unit->provided = mod->provided`.

Notes:

- `std/setjmp.craft` itself is M6's unit (SI-036); M5d's E407 conformance
  fixtures use a test-local stub at `compiler/tests/lib/std/setjmp.craft`
  reached with `-I tests/lib -I compiler/tests/lib`. The current
  `mod_path_is_toolchain` heuristic classifies any path whose directory
  ends in `/std` or `/prelude` as provided; the stub relies on that
  heuristic. When M6 adds the real `compiler/std/setjmp.craft`, the fixtures
  can drop the test-local stub and flags.
- The same flag gap would affect any other intrinsic declaration imported
  from a compiler-provided unit through its interface; the one-line fix is
  in the shared export path, not in setjmp.

## SI-096. GC/arena conformance stand-ins and M3/M6/M8 boundary gaps (ISS-454; Q55, Q127, Q143)

Status: open (boundary notes for d44/d48/e60)

Spec: `spec/language.md` §11.4, `spec/memory.md` §1,
`spec/lib/arena.md`, `spec/lib/setjmp.md`.

Reading implemented and test coverage:

- `gc(own(i32))` and `gc(Holder)` with an owner field are E013 at the
  type use; `tests/borrow/err_gc_owner_payload.craft` asserts both. A
  drop-free `gc(i32)` shared borrow/read is accepted
  (`ok_gc_no_owner.craft`).
- M3 has no Q166 associated-function resolution for the builtin type
  constructor `gc` (`src/sema/builtin_ty.c` says `gc.new(x)` stops at E200
  before a builtin rule). Consequently the M5d conformance tests cannot
  construct a `gc(T)` value with `gc.new`/`gc.zeroed`/`gc.try_new`, and
  `gc.from_box` is likewise unreachable from `.craft`. The d48 tests use `gc`
  only as parameter/local types and for E013/E320 type-level checks; the
  value-level GC rules remain unit-tested (`test_chk_gcroots.c`).
- E012 (`free` applied to a `gc` value) still cannot be observed from a
  `.craft` fixture because M3 types `free` as taking `own(T)` and reports
  E300 first (the same boundary recorded for M5b in SI-073). The
  d48 E012 expectation is therefore covered by `test_chk_gcroots.c`, not
  by a conformance `err_e012_*` fixture.
- `std/arena.craft` is the real library unit's job (M8, currently blocked in
  `compiler/docs/stdlib.md`). The d48 arena fixtures use the test-local
  stub `compiler/tests/lib/std/arena.craft` with `-I tests/lib -I
  compiler/tests/lib`; `gcroots.c` recognizes `Arena.alloc`/`alloc_slice`
  by the qualified name and accepts the stub because its path contains
  `std/arena`. `alloc` E320 (`own(i32)`) and E013 (`gc(i32)`) are asserted,
  plus a plain `alloc(i32)` accept. `alloc_slice` first requires
  `Zeroable(T)` (E505 for `gc(T)`), so the GC arena E013 case is tested
  through `alloc`; an `Option(own(i32))` `alloc_slice` E320 case is not
  written because the allocator stub's body is `unreachable()` and the
  type is only needed at the call; the covered `alloc` E320 already
  exercises the same `needs_drop` predicate.

## SI-097. Facts replay remains entry-only and may over-report loans (ISS-454; §10.12 phase 6, SI-080)

Status: open (M5e e21 handoff)

Spec: `spec/borrow-checker.md` §10.12 phase 6; plan Design "The M7 event
interface"; SI-080.

Reading implemented: `facts_build` scans events and precomputes loop
invalidation from the final numbered SIR; `facts_state` and
`facts_loan_live` copy the block-entry tables from `OwnInfo`/`LoanFlow`
and replay statements to the queried point. `test_chk_facts.c` verifies the
event kinds, activation timing, capture loans, raw exposure, CSR ordering,
dump determinism, replay and loop roots.

Assumptions / gaps (unchanged from SI-080, now covered by new tests):

- `facts_loan_live` replays `RV_REF` creation and deref-prefix kills but
  not the per-point solved-region filter; a loan created inside a block can
  be reported live after its solved region ends. e21 must reconcile this
  (replay the region value, store per-point loan sets, or expose that M7
  must also consult `BodyFacts`/`SirLoanInfo`).
- `facts_build(NULL, body, NULL, NULL)` remains valid for unit tests and
  means "zero entry tables, empty loan flow", not a complete M7 fact set.
- `facts_state` replays assignment/move/free/drop/consume and `RV_CLOSURE`
  operands; call-terminator transfers are reflected in successor block
  entries, so a query at the call point sees the pre-call state. This
  matches "State[P] before the point executes".
- Loop invalidation collects the natural loop of back edges and includes
  call-destination assignments and activated Mut loans (the new
  `test_chk_facts.c` covers both); condition-provenance fields on SWITCH
  are populated by the builder and are not additional M5d fact events.

## SI-098. Unsafe/goto/setjmp review notes and remaining diagnostic gaps (ISS-454; §8.6, §12.2-§12.4, §15.2)

Status: decided 2026-12-18 (with open M3 gaps)

Spec: `spec/language.md` §8.6, §12.2-§12.4, §15.2; `spec/errors.md` §5;
`spec/control-flow.md` §1.

Reading implemented:

- **E400.** All `unsafe_ops.def` rows are reachable from hand-built SIR
  and the source fixtures: unsafe/foreign calls, raw dereference (also
  through indexing), pointer arithmetic, ordered pointer comparison,
  pointer-to-borrow/owner conversion, reinterpretation casts, union field
  read, volatile read/write, unchecked element access, asm, unchecked vec
  load/store and target-features calls. The body of an `unsafe fn` is not
  an unsafe region (unit test plus `err_e400_unsafe_fn_*`/`ok_e400_unsafe_fn_block`).
- **E401.** A `var` global read/write/borrow outside `unsafe` is E401; a
  `const` global is readable/borrowable in safe code; globals are never
  dropped at exit while an overwriting assignment to a `var` global drops
  the old value (`ok_global_never_dropped`, `ok_global_overwrite_drop`).
- **E403.** `goto` outside `unsafe` is reported by M3; the builder reports
  a forward jump into an owner's scope, forward/backward over a `defer`,
  backward over an owner declaration, and a jump to a sibling block's
  label. Leaving an inner block runs its owner drops/defer copies on the
  exit edge (`ok_goto_runs_drops.drops`).
- **E407.** `setjmp` outside the allowed controlling-expression/statement
  positions, an owner local or `defer` in the same function, and a
  non-transparent `unsafe` block are E407; transparent `unsafe { setjmp }`
  forms are accepted (`err_e407_setjmp_*`, `ok_setjmp_*`). The fixture
  stub is described in SI-095.
- **asm variant.** `asm(...)` parses (`grammar/ok_stmts.craft`) but lowering
  is M6 (E499 in `grammar/unsup_asm.craft`); the E400 asm row is covered by
  hand-built SIR in `test_chk_unsafe.c` only.

Remaining gaps (not closed by M5d tests):

- **Undefined `goto` labels.** M3 does not resolve labels or reject an
  undefined label; the builder leaves a structurally valid trap and reports
  no diagnostic (`test_m5d_goto.c` documents this). A later sema pass
  should report the unresolved label.
- **`goto` scope diagnostics depend on the builder's lexical notes.** The
  builder handles the shapes the unit tests cover, but M3 still does not
  resolve `goto` targets, so malformed label uses outside those shapes may
  silently fall back to the placeholder trap.
- **`longjmp` has no position rule of its own:** E400 covers calls outside
  `unsafe`, and the C99 position restrictions are for `setjmp`; the
  owner/defer ban is function-wide once any `setjmp` is present. Q186's
  `longjmp` preconditions remain caller obligations, not E407.

## SI-099. Send/Sync closure captures and top-level `const` Sync handoff (ISS-454; Q57, §10.9)

Status: open (e22 handoff; no M5d conformance E304 yet)

Spec: `spec/concurrency.md` §3, `spec/borrow-checker.md` §10.9;
plan Design item 23; d16/d17/d40.

Reading implemented: `sendsync.c` answers the structural table for types;
a non-GC closure type is accepted structurally because `TyView`/`Type`
carry only the signature, and `sendsync_run` checks every task capture
operand and the child/result value at `IN_TASK_START`. The unit tests cover
`ref`/`mut`/`own`/`gc` closure values, all table rows, explicit `unsafe
implement` and E304 naming value/type/reason.

Gaps:

- **Top-level `const` must be `Sync` (E304)** is a unit-level declaration
  obligation assigned to `unit_checks` (e22); at the M5d review `stub_unit.c`
  was still a no-op, so no `.craft` fixture could assert it yet. e22 implemented
  `unit_checks` and `tests/borrow/err_global_const_not_sync.craft` now asserts
  E304 (SI-100). The `sendsync_run` body check intentionally does not report
  it per referencing function.
- **Task surface is M9's.** M9 lowers `scope`/`start`/`spawn` to
  `IN_SCOPE_*`/`IN_TASK_START`; the E304 conformance cases are parked as
  `tests/borrow/*.pending` with `// skip: needs M9` (and are not enumerated
  by the runner until renamed to `.craft` by M9's G18). Until then E304 is
  covered by hand-built SIR in `test_chk_sendsync.c`.
- **GC binding Send/Sync override.** `tab/sendsync.def` has the
  `SS_F_GC_BINDING` flag, but no thread-aware binding override is modelled
  in the structural engine; a GC-carrying type is always `Send == false`,
  `Sync == false` unless explicitly implemented. This matches the default
  binding and Q55; a future binding-provided answer is not wired.
- **Closure capture modes inside nested closures.** The task capture check
  inspects the immediate `IN_TASK_START` operands; captures already
  flattened into the child closure's own capture list by M9 are not
  re-walked. Type-level non-GC closures still answer Send/Sync yes.

## SI-100. M5e final review: gate results, merged stage notes and residual failures (ISS-489)

Status: decided 2026-12-18

Spec: plan Requirements 25-34, stage exit criteria; `compiler/docs/testing.md`;
SI-070..SI-099.

Reading implemented: the M5 stage fragments (`m5a.md` SI-086..092, `m5b.md`
SI-070..075, `m5c.md` SI-076..085, `m5d.md` SI-093..099) are merged into this
file in numeric order and the `compiler/docs/spec-issues.d/` fragment
directory is removed. The merged entries keep their stage-review findings;
their open items remain as recorded there and are summarised here:

- M5b/M5c/M5d open boundary items still tracked: SI-071 (guard by-value
  binding typed by M3 as a value; the Q124 rule is enforced by the builder
  scan), SI-073/SI-096 (E012 is unreachable from a `.craft` fixture; GC/arena
  value-level forms are unit-tested), SI-074 (M3 rejects by-value binding of
  `own` fields), SI-076/SI-078 (loan-region assumption, entry-only loan
  bitsets), SI-079 (greedy `region_explain`), SI-080/SI-097 (facts replay is
  entry-only and may over-report live loans), SI-081 (`sig_alpha_equal`
  shape precondition and >8 bound-only lifetimes), SI-083 (drop-check fixed
  point cap), SI-088 (`defer (e)` edge rule), SI-089/SI-090 (M6 opaque values
  and frozen-header builder workarounds), SI-096/SI-098 (GC/arena stand-ins;
  unresolved `goto` labels; `longjmp` position), SI-099 (GC binding Send/Sync
  override and nested task capture flattening).
- SI-082's protocol-operation elision primary path is now exercised end
  to end by `tests/borrow/ok_requirement_lifetime_sig.craft` and
  `tests/borrow/err_requirement_lifetime_sig.craft` (E300 at the binding), in
  addition to the hand-built fallback unit test.
- SI-099's top-level `const` `Sync` obligation is implemented by e22's
  `unit_checks` and asserted by `tests/borrow/err_global_const_not_sync.craft`
  (E304).
- SI-087 (user `Iterator`/`IntoIter` `for` silently lowers no body) remains
  open; see SI-102.

Commands run at this review (branch `craft-m5-e60`, base `2fba330` plus the
e60 changes):

- `make -C compiler -j8 build` — pass (strict C11 `-Werror`, ASan/UBSan).
- `make -C compiler hdrcheck` — pass.
- `make -C compiler test-unit -j8` — **177 passed, 0 failed**.
- `sh compiler/tests/run.sh sir` — 38/38; `ownership` 44/44; `borrow`
  111/111; `unsafe` 58/58.
- `sh compiler/tests/run.sh --selftest` — all 9 runner selftests ok.
- `make -C compiler test-cli` — `cli: 93 passed, 0 failed`; `build: 18
  passed, 0 failed, 0 skipped`.
- `make -C compiler qcheck` and `make -C compiler qcheck STRICT=1 DUE=M5` —
  exit 0; rows 205 total, 126 covered, 0 waived, 79 untested; codes 28 of 123
  §15.2 codes have no `err_` test.
- `sh compiler/tests/run.sh -j 8` — **1407 passed, 18 failed, 0 skipped, 0
  xfail**. The 18 residual failures are non-M5-diagnostic debt carried from
  SI-093 (plus the one `generics/ok_inst_no_typeof` E399 case that the SI-093
  list omitted):
  - E399 SIR verification (builder/generic-body lowering): `builtins/ok_from_int`,
    `generics/ok_for_iterator_next`, `generics/ok_index_constraint_has`,
    `generics/ok_inst_no_typeof`, `generics/ok_iterator_next`,
    `generics/ok_out_two_improve`, `generics/ok_qualified_op`,
    `generics/ok_qualified_op_user_requirement`,
    `generics/ok_unqualified_req_op`, `scripts/ok_map_check`.
  - E002 ownership false positives on generic bodies: `generics/ok_add_constraint`,
    `generics/ok_generic_construct`, `generics/ok_index_generic_types`,
    `generics/ok_methods_generic_type`, `generics/ok_smoke_generic_fn`.
  - E010 lifetime inference in an M3 method body: `methods/ok_str_result`.
  - C-emission name collision / where-body E399: `stdlib/ok_std_user_error`.
  - ASan stack overflow in recursive GC-carrying ADT classification:
    `types/ok_rec_adt_indirect`.
- `bash book/verify.sh` — pass (book untouched).

## SI-101. Single-lifetime `ref(static)` variance flow was accepted (e48 follow-up; fixed)

Status: decided 2026-12-18 (fixed in e60)

Spec: `spec/borrow-checker.md` §10.6 ("Region subsumption", "Checking a body
against its signature"), `spec/language.md` Q76; SI-047/Q154.

Problem confirmed from the e48 report: a flow from a non-static lifetime to a
destination whose region is `static` (for example
`fn f(a: lifetime, x: ref(a, i32)) -> ref(static, i32) { return x; }`, the
same through a single-lifetime struct `S(a)`, or passing a body borrow where
`ref(static)` is required) was accepted when the enclosing body had exactly
one lifetime parameter, and with two or more lifetimes it reported a spurious
E010 naming an unrelated lifetime pair (`a` does not outlive `b`). The cause
was the `U: static` constraint: the solver propagated the `static` region's
value (all points and end markers) into `U`, and the universal check only
looked for end markers in universal regions, skipping `u == evar`; with one
lifetime there was no other end marker to observe, and with two the unrelated
one was blamed. The case through an aggregate temporary (`Wrap(_)`) was also
missed when the temporary's elided region absorbed the flow before the call.

Fix: `escape_run` (`src/check/escape.c`) scans the final constraint set for
any constraint `longer: static` (`shorter == 0`, `longer != 0`), walks the
constraint graph backwards to the universal lifetime(s) whose value reaches
that `longer`, reports **E010** at the flow point naming that lifetime and
`static` ("lifetime `a` does not outlive the `static` lifetime: a borrow of
lifetime `a` cannot be used where `static` is required"), and suppresses the
end-marker diagnostics for that universal (whose value was inflated by the
`static` propagation). A flow with no universal ancestor is a local loan and
is left to the existing **E017** loan-escape diagnosis, so existing E017
cases are unchanged. Added `tests/borrow/err_static_variance.craft` (ref,
single-lifetime struct, aggregate argument) and
`tests/borrow/ok_static_variance.craft` (static accepted where a shorter
lifetime is expected). No existing fixture changed; borrow area 111/111 and
unit tests 177/177 pass.

## SI-102. User `Iterator`/`IntoIter` `for` lowering gap remains open (carried from SI-087; Q85, Q185)

Status: open (M3/M5 boundary gap; carried into the M5 close-out)

Spec: `spec/language.md` §8.5, Q85, Q185; SI-087.

Reading implemented: unchanged from SI-087. An e60 probe of
`for x in it` over a user `struct It` with an `Iterator(It, i32)` implementation
still produces no loop blocks, no `next` call and no body in `main`'s SIR
(`--check --dump-sir` exits 0). M3 types the form (the `generics` area's
`ok_for_iterator_next` fixture exercises the protocol operation and fails
only at SIR verification E399); lowering the protocol loop belongs with the
protocol lowering follow-up (M4/M5e or a later SIR task), not e60. The M5
tests for built-in ranges/arrays/slices/str are unaffected.

## SI-103. M9-owned pending skips and the M5 Q-row due map (ISS-489)

Status: decided 2026-12-18

Spec: plan Requirement 27, Requirement 34, task d48/e60;
`compiler/docs/testing.md` §14.

Reading implemented:

- All `tests/**/*.pending` files were inspected. The only three are
  `tests/borrow/ok_scope_task_send.pending`, `ok_scope_borrow_join.pending`
  and `err_e304_task_not_send.pending`; each carries `// q: Q57` and
  `// skip: needs M9`, and each needs M9's `scope`/`start` lowering (E304 and
  scope-region cases, d48). They are M9-owned and are kept unchanged; no
  pending skip was removed.
- `tests/qrows.d/m5.txt` is created. It declares `due M5` for Q36, Q37,
  Q41-Q43, Q75-Q79, Q81, Q82, Q84, Q86, Q122, Q124, Q133, Q137, Q140, Q143,
  Q149, Q154, Q155 (Requirement 27) and Q205 (Requirement 32/34); Q86 and
  Q154 keep their earlier M2/M4 due dates under qcheck's earliest-declaration
  rule. It also records the rows only observable later: `Q57 due M9`
  (Send/Sync task/scope end-to-end, the three parked cases), `Q202 due M3`
  (vec/mask) and `Q204 due M6` (target features), per Requirement 34. No
  `n/a` waiver is needed: every Q row named in the M5 plan is observable by
  the M5 suites. `make -C compiler qcheck` and
  `make -C compiler qcheck STRICT=1 DUE=M5` both exit 0 (rows: 205 total,
  126 covered, 0 waived, 79 untested).


## SI-104. Stdlib names conflicting with reserved keywords / prelude names (ISS-742, ISS-744, ISS-745, ISS-746)

Status: decided 2026-12-20

Spec: `spec/language.md` (Q204 reserved `shuffle`, prelude `error`), `spec/grammar.md` (reserved keywords `spawn`, `null`), `spec/lib/rand.md`, `spec/lib/process.md`, `spec/lib/log.md`, `spec/lib/dyn.md`.

Reading implemented:

The language grammar and prelude reservations take precedence over draft stdlib names so that `E113` and `E209` remain uniform everywhere:
- `std/rand`: `shuffle_slice` (replaces `shuffle`, which is reserved by Q204 for a future SIMD primitive).
- `std/process`: `Command.launch` (replaces `Command.spawn`, which conflicts with reserved keyword `spawn`).
- `std/log`: `log.err` (replaces `log.error`, which conflicts with prelude name `error`).
- `std/dyn`: `Dyn.nil` (replaces `Dyn.null`, which conflicts with reserved keyword `null`).

All four `spec/lib/*.md` specs and `compiler/std/*.craft` modules are aligned to these names.


## SI-105. Const-generic stress gaps (E4/Q205) and unit `()` value

Status: decided 2026-12-20

Spec: `spec/language.md` §4.3c, §4.3d, §8.5, §9.8, Q83, Q126, Q205;
`spec/proposals/tensor-view-stress-test.md`; `compiler/docs/stdlib-v3-issues.md`
E4.

Reading implemented:

- **Legacy syntactic forms used by the stress sketch.** A generic parameter
  written `N: T` (where `T` is not `type`/`lifetime`) is accepted as the
  legacy spelling of `const N: T`; the type must still be an integer, `bool`
  or `char` type.  A curried call `f(C1, ...)(args...)` on a generic function
  whose inner list has exactly the function's type/const parameters is the
  flat call `f(C1, ..., args...)` (a normal call of a returned function value
  is unchanged).
- **Const parameter values in run-time expressions (Q205).** An integer const
  parameter denotes an untyped integer constant available at the context's
  integer type: a run-time expression expects `usize` by default (the width
  used for array lengths and const arguments), and adopts an integer expected
  type from return/coercion/binary contexts (`axis < R`, `x + R`, `return R`,
  `0..R`).  `bool` and `char` const parameters keep their declared type.  This
  resolves the `const R: u64` vs `usize` width mismatch in the tensor sketch.
  A const-parameter expression is a compile-time constant for type arguments
  and `const` parameters, through `ConstTerm` sub-language (`CONST_PARAM`,
  polynomial/opaque `CONST_NEUTRAL`, and the new bindable `CONST_VAR`), so
  `R`, `R - 1`, `2 + 2` and mixtures are accepted and every expression node is
  type-checked for the HIR verifier.
- **Const inference and propagation.** `gcall_open` binds an omitted `const`
  parameter to a `CONST_VAR`; unification of `TY_ADT` const arguments and
  `TY_ARRAY`/`TY_VEC`/`TY_MASK` lengths binds it (a method receiver such as
  `TensorViewMut(a, f32, 2)` now infers `const R = 2`).  `ty_apply`/`ty_subst`
  rebuild const expressions under substitution, and `HirExpr` carries resolved
  const call arguments to `SirCallee`, where `mono_request` and the emitter
  substitute them (including `Box(N - 1)` and `[N]T` array lengths) and
  materialize const-parameter operands as their instance's value.  This also
  fixes the previous `C0E` mangling and zero placeholder for runtime const
  parameters.
- **Unit value `()`.** `()` in expression position is the empty value of type
  `void` (the existing type elaboration of `()` already gave `void`, so
  `Result((), ())` is `Result(void, void)`); `return ();` is allowed in a
  `void` function, and a `void` payload variant accepts `Ok(())` as the
  canonical empty form while any other value remains E319.
- **Tests:** `tests/generics/ok_const_param_range_run.craft`,
  `ok_const_param_args_run.craft`, `ok_const_param_arith_run.craft`,
  `ok_unit_ok_run.craft`.

Open: `spec/language.md` §4.3d still says `()` is not a type and there is no
unit tuple; Q205's stress example uses `()`/`Ok(())`.  The implementation
treats `()` as the empty (`void`) value; a follow-up spec edit should state
that alias (or rewrite the tensor example to `void`/`Ok()`).


## SI-106. In-place drop through a raw-pointer dereference (`drop(*p)`)

Status: decided 2026-12-20

Spec: `spec/language.md` §10.2, §13.1; `spec/borrow-checker.md` §10.2,
Q36, Q37, Q75, Q137.

The borrow-checker rejects moves out of a dereference with E002, but the
library needs to drop live elements of a `Vec(T)` / `VecIntoIter(T)` in reverse
order without moving them out (Q137).  There is no specified by-place drop
primitive (`drop(x)` consumes an owner; `replace` needs a replacement value).

Reading implemented: inside `unsafe`, `drop(*p)` where `p` is a raw `ptr(T)`
drops the pointee in place (running `Drop(T)` and aggregate glue) and leaves
the pointee uninitialized; it does not move the pointer.  A dereference of a
borrow (`ref`/`mut`) still reports E002, as does any other move out of `*p`.
This is what `vec_drop`, `vec_into_iter_drop`, `Vec.clear` and `Vec.truncate`
use via raw-pointer indexing.  A follow-up language edit should state the
in-place drop form explicitly.


## SI-107. Bounds-check elimination, hoisting and guard report positions

Status: decided 2026-12-21

Spec: `spec/language.md` §4.3, §15.3.

The emitter runs a conservative bounds proof at the SIR/emitter boundary for
straight-line unsigned induction loops (`for i in 0..n`, `while i < n` with
the counter starting at 0, one preheader and one latch).  It proves `s[i]`
when the bound equals `s.len` (or is a constant no larger than a fixed array
length), and hoists a guard for an arbitrary unsigned bound (`count > len`) or
a stable base (`base > len || count > len - base`, with `base` tested before
the subtraction).  A projection whose check is eliminated is marked
`PJF_UNCHECKED` in SIR; the checked form stays the default.

A hoisted guard is emitted in the loop preheader, skipped when the bound is
zero so an unexecuted loop cannot trap, and reports the loop condition's
source position with the first out-of-range index.  Signed counters, negative
checks, loops with calls/drops/trapping arithmetic or mutable slice headers,
and non-straight-line bodies keep their per-access checks.  The obligation
report records the number of eliminated checks and hoisted guards and states
that bounds semantics remain checked.


## SI-108. Runtime `sc_str.ptr` uses `const char *` instead of `const uint8_t *`

Status: recorded 2026-12-22

Spec: `spec/language.md` §4.4 says `str(a)` lowers to
`{ const uint8_t *ptr; size_t len; }`, while the native runtime header
`compiler/runtime/include/craft_str.h` declares `sc_str.ptr` as
`const char *` (and the compatibility wrapper keeps the same layout).  The
field is only read through the runtime helpers or cast at the boundary, so the
ABI is unchanged; the C spelling differs.  `craft_str.h` should either gain a
`uint8_t`-typed accessor or switch the member spelling together with the
generated casts when touching the runtime header next.

## SI-109. `From` fallback for `?` and `TryFrom` conversion dispatch

Status: decided 2026-12-23

Spec: `spec/errors.md` §2.2, `spec/lib/convert.md`, `spec/proposals/try-error-conversion-and-from.md`.

`std/convert.craft` declares `From(T, U)` and `TryFrom(T, U, out E)`. The
proposal's suggested blanket implementation `implement(E, F) ErrFrom(E, F) where
From(E, F)` was not used because rules.md H.2 ignores `where` and it would
overlap every concrete `ErrFrom` implementation. Instead `?` tries `ErrFrom`
first and falls back to a visible `From(E, F)` implementation, emitting a call
to `From.from(f)`; when both are implemented `ErrFrom` wins. The identity case
still bypasses both. Requirement operation lookup for constraints was
extended so an operation parameter matching any input of a multi-input
protocol (`TryFrom`'s source type `U`) is found, and lowering infers the
protocol tuple from the operation result when an input appears only there.

`derive.Error` emits both `error.Error(T)` and the unique single-payload
`ErrFrom(T, P)` conversions; `derive.ErrFrom` emits only the latter. Payload
implementation is queried with the new `meta.implements(T, R)` intrinsic.
`Result.map_err` lives in the prelude; `with_context` is a module function in
`std/errobj` (not a `Result` method) because methods belong to the type's
unit under rules.md H.3.

## SI-110. Driver-level developer tooling (`fmt`, `doc`, `lsp`)

Status: decided 2026-12-23

Spec: `spec/proposals/developer-tooling-fmt-lsp-doc.md`,
`spec/modules-and-tooling.md` command-line section.

The formatter (`tools/fmt.c`) is token-based over the existing lexer and
recovers comments and blank-line gaps by scanning the source spans the lexer
skips; it does not require the not-yet-built `libcraft_syntax` library. It
formats with 4-space indentation, canonical token spacing, 100-column list
wrapping, trailing commas on wrapped/multiline lists, and leaves all tokens
and comments in source order. `craft doc` reads public items from Sema/HIR
and extracts `///`/`//!` docs and declaration heads from source spans; it
renders Markdown or searchable HTML with cross-links and implementation lists.
`craft lsp` is a stdio JSON-RPC server with in-memory document overlays and
live diagnostics via a temporary sibling file checked by `craft check
--json`; hover, definition, symbols, completion, references, rename, inlay
hints and formatting are answered from a source token index. The staged
`libcraft_syntax` C library plan remains a future implementation detail; the
CLI behavior is independent of it.

## SI-111. `std/derive` survey resolution: `derive_ord`, `derive_dyn`, field checks and proof gap

Status: implemented 2026-12-24

Spec: `spec/lib/derive.md` §§5.0-5.6, §6, §7.

The derive implementation now exports `derive_ord` and `derive_dyn` beside the
existing derives.  `derive_ord` writes `PartialOrd` + `Ord` (structs
lexicographically, enums by declaration variant order then payload, generic
bounds on used type parameters); it relies on the generated `implement Ord`
for the `Eq(T)` E505 prerequisite and on `ord_field_lt` for per-field
`Ord(F)` E505.  `derive_dyn` writes `IntoDyn`/`FromDyn`, checks
`std/target.HAS_GC` (E601 without a GC binding), encodes structs as maps,
payloadless variants as strings and payload variants as `{"tag": ..., "0": ...}`,
uses checked i64 conversion for `u64`, `usize` and 64-bit unsigned C types
(trapping with `derive_dyn: T.f: value N exceeds i64`), decodes with
`Dyn.at`/`try_as_*`/`checked_from` `DynErr` results, and rejects missing
`IntoDyn`/`FromDyn` field implementations with E505.

`derive_eq` now uses `eq_field` (a generic `where Eq(F)` helper) so a field
that lacks `Eq`, including `f64`, fails with E505 at the expansion; this is
also why the helper remains a runtime no-op call in the generated body.
`derive_partial_eq` keeps the PartialEq-only field protocol.  A plain enum
takes one explicit compiler E506 on the generated `implement`.  Direct
unsampleable field/payload kinds (ptr, own, gc, function, dyn object, union)
stop at E601 with the hand-written-mode hint for derives that state laws.
Generic type parameters get bounds only when `meta.uses_param` says a field
mentions them; declaration `where` clauses are honoured through the compiler's
implied bounds on the parameter type.

Known limits (remaining gaps against §5):
- `meta.Param` exposes no const value type, so `gdecls` emits const parameters
  as `const N: usize`; generic const function lowering also mangles a const
  argument as 0 in C (reproduced with a hand-written generic const function),
  so `ok_derive_const_check.craft` is check-only and const generic derives are
  not runtime-tested.
- Lifetime parameters still cannot be spliced into a standalone generic
  parameter fragment by `quote` (E200 on `lifetime`), so a lifetime-parameter
  declaration derive is not supported yet.
- Generated `Eq` proof defs and `lt_equals by proof` are not emitted:
  `std/induct.craft` does not exist and the proof checker has no library proof
  patterns yet.  Derived `Eq`/`Ord` laws stay `by test(sample(256))`; no
  `by assume` is emitted.  When `std/induct` lands, the value-type
  qualification and generated proof defs of §5.2/§5.2a can replace the test
  modes.
- `derive_error`/`derive_errfrom` uniqueness now compares both
  `meta.type_name` and type identity (`Q == P`), fixing the duplicate-payload
  E505 regression while retaining the old check.

## SI-112. `std/str` survey resolution: `NulErr.pos`, checked `as_str`, protocol impls and traps

Status: implemented 2026-12-24

Spec: `spec/lib/str.md` §§Types, Protocols, Functions and methods, Errors.

`NulErr` now has `pub pos: usize` and its `Error.message` returns the spec
literal `"string contains an interior NUL byte"`; all construction sites and
callers use `pos`.  `CString.as_str` and `CStr.as_str` return
`Result(str(a), Utf8Err)` via `utf8.validate`; the undocumented `as_utf8`
aliases were removed.  `CStr` now stores its `slice(a, u8)` view excluding the
trailing NUL (the pointer+length layout is unchanged and the NUL remains in
memory immediately after it), making `len`/`as_bytes` O(1) without arithmetic
and `from_bytes_with_nul` returns that view.  Added `CStr.to_cstring`,
`Index(String, usize, u8)`, `IndexRef(String, usize, u8)`, `PartialOrd`/`Ord`
for `String`, and `AsSlice(CString, u8)` / `AsSlice(CStr(a), u8)`.

Other survey fixes: `trim_ascii*` includes `\v`/`\f`; `split` and `split_once`
trap on an empty separator (the `requires` clause syntax is E499 in this
compiler, so the runtime trap is written explicitly as in `std/slice`'s
`chunks`/`windows`); `join` computes total capacity and allocates once;
`String.format` traps on a formatter error instead of discarding it.  The
existing extra helpers (`str.bytes`, `str.chars`, `String.iter/bytes/chars/
lines/split/from_bytes`, `String.from_utf8` already in spec) remain for
dependent modules; `cstr_lit` remains the compiler expansion target.

Dependent callers updated: `std/errobj.from_errno` and `std/os.Args.get`
match the checked `CStr.as_str` result, and `ok_std_review_fixes.craft`
matches `cstr(...).as_str()`.  New tests: `tests/stdlib/ok_std_str.sh` plus
`ok_std_str.craft` and trap fixtures for empty separators and String index
out-of-range.


## SI-113. `std/os` survey resolution: iterators, capability gates, signal layout and entropy errors

Status: implemented 2026-12-24

Spec: `spec/lib/os.md` §§4, 5, 6.1–6.7, 9.3.

Implemented the survey recommendations in `compiler/std/os.craft`:

- Added `Iterator(Args, str(static))` and `Iterator(EnvVars,
  (str(static), str(static)))`.  `EnvVars` is now the specified private
  `{ pos: usize }` snapshot cursor (no count field); `Args` is the specified
  `{ pos, n }` snapshot index, with the raw `args_from_raw` vector held in
  module-private `var` state so `Args` has no raw pointer field and its
  `Send`/`Sync` are structural (the two `unsafe implement`s were removed).
- Added `SignalSet`'s `PartialEq`/`Eq` implementation.  `Signals` matches the
  specified `{ set: SignalSet, id: usize }` layout, using `usize.max_value()`
  as the dropped sentinel.
- Wrapped every capability-gated item in `when (!target.HOSTED ||
  target.HAS_*)` (the `std/process` pattern): args `HAS_ARGS`, env_get
  `HAS_ENV_READ`, env_vars/c_setenv/c_unsetenv `HAS_ENV`, the host-query
  group `HAS_CWD`, Signals/functions `HAS_SIGNALS`, and `OsEntropy`
  `HAS_ENTROPY`; `Signal` has two variants when `HAS_SIGNALS_POSIX` is false
  (and the full nine on POSIX/freestanding).  `exit`/`abort` are gated by
  `HAS_C_STDLIB` (freestanding keeps declarations for E214).  A hosted
  `--os-binding=none` has all `HAS_*` false but `HOSTED` true, so it follows
  the selected-binding absence rule; freestanding keeps all declarations.
- `OsEntropy` is now the empty zero-state struct (`os.OsEntropy{}` works);
  `OsEntropy.new()` is documented as the convenience constructor kept for
  existing `std/fs`/`std/map` callers.  `OsEntropy.fill` takes
  `self: mut(OsEntropy)` (matching `rand.EntropySource`) and returns
  `rand.EntropyErr.Failed` on a binding failure.
- `Signals.wait_timeout` now treats a non-negative unknown variant as an
  `Other` error rather than `Ok(None)`; known pending variants still return
  `Ok(Some(s))`, and `-SC_E_TIMEDOUT` returns `Ok(None)`.
- Path/host queries grow their `Vec(u8)` buffer to the binding-reported
  `need` instead of failing at 4096 bytes, and the non-spec `chdir` wrapper
  was removed (`set_cwd` remains).  `cwd`/`hostname`/`exe_path` map binding
  failures through `IoErr.from_status(rc, 0)`.
- Refreshed the stale status/header comments.

Focused tests added: `tests/stdlib/ok_std_os_api.sh` (`ok_std_os_api.craft`,
`ok_std_os_signals.craft`) and `tests/stdlib/ok_std_os_caps.sh` with the
`ok_std_os_caps_*.craft` fixtures (posix pass, stdc E200 for env/cwd/entropy/
POSIX-signal variants, stdc pass for args/env_get/Signals basic, freestanding
declarations).


## SI-114. `std/time` survey resolution: f64 range, exact division, RFC-3339 years and capability gates

Status: implemented 2026-12-24

Spec: `spec/lib/time.md` §§4, 6.1–6.5, 7, 9.

Implemented in `compiler/std/time.craft`:

- `Duration.from_secs_f64` splits the f64 into integer seconds and a
  subsecond fraction before scaling by 10^9, so values above ~584 years up to
  the f64 predecessor of 2^64 are accepted (rejecting NaN, negatives, >= 2^64)
  and nearest-nanosecond ties-to-even rounding no longer loses precision for
  large seconds.
- `Duration.checked_div` now computes the exact residual quotient
  `(r_secs * 10^9 + nanos) / n` with a 32-bit-limb 128-bit multiply and a
  binary long division helper; no remainder is dropped on large operands.
- `std/target` gates: `Instant` and its API require `HAS_CLOCK_MONO`,
  `SystemTime.now`/`wall_resolution` require `HAS_CLOCK_WALL`,
  `SystemTime.local_offset_min` requires `HAS_LOCAL_TZ`, and `cpu_time`
  requires `HAS_C_TIME`.  The pure `SystemTime` type/arithmetic remains
  declared (so `DateTime.to_system_time`/formatting work on freestanding);
  clock-backed operations are absent with E200.  `cpu_time` obtains
  `CLOCKS_PER_SEC` from `<time.h>` via a conditional `cinclude` and computes
  exact nanoseconds, instead of hard-coding 1,000,000.
- Eq/Ord/Hash law discharge switched from `by assume` to `by test(sample(256))`.
- `parse_rfc3339` accepts the writer's extended negative-year form
  (`-YYYY-...`) so negative years round-trip; out-of-range hour/minute/second
  now report `InvalidDate` consistently with dates and offsets.
- `Duration.from_millis`/`from_micros`/`from_nanos`/`as_millis`/`as_nanos`
  are documented as compatibility aliases in `spec/lib/time.md` §6.1 (retained
  because existing tests/examples use them), and stale header/M7 comments
  were refreshed; unused `std/num` import removed.

Focused tests added: `tests/stdlib/ok_std_time_edges.sh`
(`ok_std_time_edges.craft` plus invalid-write trap fixtures) and
`tests/stdlib/ok_std_time_caps.sh` with `ok_std_time_caps_*.craft` fixtures
(posix/stdc/freestanding/c-time=0 capability matrix).
