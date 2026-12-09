
## Stage review (M6b, b50)

Reviewed against language.md §6.8 (mangling), §4.1/§4.8 (integer and float
conversion semantics), §7.1 (shifts), Q70, Q146 and Q161.

Decided and recorded here rather than left implicit:

1. **`cstr_bytes` emits a C string literal**, not a `{0x68, 0x69}` initialiser
   body. The header comment claimed the initialiser form while the code and
   `test_lw_cconst` implement the literal form. The literal form is what the
   emitter needs (a byte string of known length, splices into
   `sc_bytes(N, "...")` and string constants alike), so the header comment was
   corrected; no code change.
2. **`cw_line` and the layout-check machinery live in `cwriter.c`**, not in
   `lines.c`/`lchk.c` as the b15/b16 rows say. Functionality and
   `test_lw_cwriter` cover both; splitting them out would be churn. Keep the
   deviation; `lchk_classify` (C text to LayoutChk id) remains a genuine M6d
   task.
3. **`cname_reserved` returns true for every `sc_`-prefixed identifier.** That
   is the point of the prefix: a generated name can never be shadowed by a
   source name, and a `sc_`-prefixed source identifier is escaped. The b41 row's
   "mangled names are not reserved" is therefore not a property of this
   predicate; the real guarantee (no collision with keywords, C reserved
   identifiers or header names) is what `test_lw_cnames` asserts.
4. **`cint_get` lives in `layout_model.c`** (M6a) and is only declared in
   `cint.h`; `cint.c` provides `cint_lit` alone. Adding a second definition
   would be a duplicate symbol.
5. **Shift helpers are exercised at 8-bit kinds only** in
   `test_lw_chelp_conv`; every other helper family has wider-kind boundary
   coverage. Recorded as a coverage gap, not a defect.
6. Resolved during the stage: `cw_once`'s rehash walked a sparse array and broke
   past ~21 keys; `Cw` gained `cw_arena`/`cw_model`/`cw_set_model` so helpers do
   not fall back to a process-lifetime arena and host widths; cast helpers were
   given one arity; `cctest.h` scratch paths now include the pid so concurrent
   worktrees cannot collide in `$TMPDIR`.

Open for later stages: the emitter must call `cw_set_model(target)` once a
build stage exists, or `c_*`/`usize`/`isize` widths fall back to the host.
