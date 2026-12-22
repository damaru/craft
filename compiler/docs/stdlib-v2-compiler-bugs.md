# Compiler Bugs Discovered During `std-prototype-v2`

Date: 2026-12-19
Worktree: `../craft-stdlib-2` (branch `stdlib-v2`)
Context: Implementing and `craft check`-ing all unblocked modules of `compiler/std/` per `docs/plans/std-prototype-v2.md`.

Each entry records the symptom, root cause, affected compiler files, and whether it was fixed locally in `stdlib-v2` or worked around.

---

## CB-001. Methods declared in flat unit scope (`E201` / `E209` collisions)

- **Status:** Fixed in `stdlib-v2`
- **Symptom:** Declaring two methods with the same name on different types in the same unit (e.g., `SliceReader.new` and `SliceWriter.new` in `std/rw.craft`, or `Cell.into_inner` and `RefCell.into_inner` in `std/cell.craft`) failed with `E201: 'new' is already declared`. Declaring a method sharing a prelude name (e.g., `Cell.replace`) failed with `E209: 'replace' is a prelude name`.
- **Root cause:** `src/sema/resolve_unit.c:predeclare` predeclared `NK_FN` items into the flat unit scope `u->scope` even when `item->a != NULL` (a method on a receiver type), and `src/sema/hir_build_item.c:hir_item` called `declare(s, sc, d)` for `DK_METHOD`. Methods are looked up on `u->defs` via `method_of` in `src/sema/method.c`, not in the flat unit scope.
- **Fix:** Skip `NK_FN` with `item->a != NULL` in `resolve_unit.c:predeclare`, and skip `declare(s, sc, d)` for `d->kind == DK_METHOD` in `hir_build_item.c:hir_item`.

---

## CB-002. Generic slice/array indexing rejected with `E512`

- **Status:** Fixed in `stdlib-v2`
- **Symptom:** Indexing `[]T` or `^[]T` inside a generic function (`fn copy(T: type, dst: ^[]T, src: []T) where Copy(T)` in `std/mem.craft`) failed with `E512: indexing is not allowed on the abstract type '^[]T'`.
- **Root cause:** `src/sema/index.c:index_check` called `tc_param_route(tc, e, PU_INDEX, base)` *before* `builtin_base(tc, base, &ib)`. `tc_param_route` peeled `TY_SLICE`/`TY_SLICE_MUT` down to `TY_PARAM T` and raised `E512` instead of dispatching to built-in slice indexing.
- **Fix:** Check `builtin_base(tc, base, &ib)` before `tc_param_route(tc, e, PU_INDEX, base)` in `src/sema/index.c:index_check`.

---

## CB-003. Multi-type-parameter `where` clauses fail `op_lookup` for 2nd+ type param (`E512`)

- **Status:** Fixed in `stdlib-v2`
- **Symptom:** Inside `fn copy_all(R: type, W: type, r: mut(R), w: mut(W)) where Reader(R), Writer(W)` (`std/rw.craft`), calling `Writer.write(w, ...)` failed with `E512: operation Writer.write is not allowed on the abstract type W` even while its own note printed `constraint in scope: Writer(W)`.
- **Root cause:** `src/sema/op_lookup.c:normalize_param` substituted `TY_PARAM` by positional index via `ty_subst`, but M3-elaborated `TY_PARAM`s carry their `DK_TPARAM` declaration pointer (`t->decl`) with per-decl index 0, so `W` mapped to parameter 0 (`R`) instead of parameter 1 (`W`).
- **Fix:** In `src/sema/op_lookup.c:normalize_param`, when `t->kind == TY_PARAM && t->decl != gen->owner` and `((HirDef*)t->decl)->kind == DK_TPARAM`, match by `pd->name == gen->params[i].name` to return `ty_param(g->tc, gen->owner, i)`.

---

## CB-004. `dyn_mut(a, R)` / `dyn_ref(a, R)` not implemented in `ty_elab` (`E399`)

- **Status:** Open (worked around in `std/fmt.craft` via manual 2-pointer fat pointer + `Held(a, u8)`)
- **Symptom:** `sink: dyn_mut(a, rw.Writer)` in `std/fmt.craft` fails with `E399: dynamic type constructor is not implemented yet`.
- **Workaround:** `Formatter(a)` uses an explicit `{ sink_ptr: ptr void, write_fn: (ptr void, []u8) -> Result(usize, rw.IoErr), _hold: Held(a, u8) }` with a `// TODO(M4c)` marker until M4c implements `dyn_*` elaboration.

---

## CB-005. `str.from_bytes(b)` missing in SIR call builder (`E399`)

- **Status:** Fixed in `stdlib-v2`
- **Symptom:** `str.from_bytes(b)` in `std/encoding.craft`, `std/utf8.craft`, `std/fmt.craft` failed `sir_verify` with `local _4294967295 out of range` (`E399`).
- **Root cause:** `sema/method.c:405` types `str.from_bytes(b)` directly without attaching a `HirDef` to `callee->def` (`callee->kind == HX_MEMBER`, `callee->def == NULL`), so `sir/build_call.c:lower_hx_call` fell through to an indirect call whose `fnval` had `place.id == SIR_NONE`.
- **Fix:** Handle `callee->kind == HX_MEMBER && !callee->def && name == "from_bytes" && nlist == 1` directly in `src/sir/build_call.c:lower_hx_call` as `RV_USE` of the evaluated slice operand.

---

## CB-006. Qualified `Req.op(...)` and abstract `TY_PARAM` method calls lowered as indirect calls in SIR (`E399`)

- **Status:** Fixed in `stdlib-v2`
- **Symptom:** Calling a qualified requirement operation (`Error.message`, `Reader.read`, `Writer.write`, `Format.format`) or a method on an abstract `TY_PARAM` (`r.read(...)`, `v.format(...)`) failed `sir_verify` with `local _4294967295 out of range` (`E399`), affecting `std/error.craft`, `std/rw.craft`, and `std/fmt.craft`.
- **Root cause:** `src/sir/build_call.c:lower_hx_call` fell through to `CL_INDIRECT` (evaluating `callee` via `bld_operand`, yielding `place.id == SIR_NONE`) whenever `callee->kind` was `HX_MEMBER`/`HX_QUAL` with `!callee->def` (or `callee->def->kind == DK_REQ`).
- **Fix:** In `src/sir/build_call.c:lower_hx_call`, lower abstract `HX_MEMBER`/`HX_QUAL` requirement calls as `CL_FN` (matching `lower_reqcall`) and mark `SO_MOVE` operands of `TY_MUT` type with `SOF_REBORROW`.

---

## CB-007. Imported module free function collides with method of the same name across `.crafti` (`E308`)

- **Status:** Fixed in `stdlib-v2`
- **Symptom:** Calling `fmt.write(^sw, lhs)` failed with `E308: 'fmt' is a type and cannot be used as a value`, even though `fmt` is a module alias (`use fmt = include(std/fmt.craft);`) and `pub fn write` is exported by `std/fmt.craft`.
- **Root cause:** `src/sema/exports.c:add_pub` and `make_stub` declared `DK_METHOD` items into the module's flat `exp->pub` and `exp->defscope` scopes, so `CountWriter.write` shadowed free function `pub fn write`.
- **Fix:** Skip `scope_declare` on `exp->pub` and `exp->defscope` when `d->kind == DK_METHOD` in `src/sema/exports.c` (methods remain registered on `unit->defs` for receiver-based method lookup).

---

## CB-008. Pre-existing v1 `std/encoding.craft` `E001` on `dst: slice_mut(a, u8)` reborrow

- **Status:** Fixed in `stdlib-v2`
- **Symptom:** `hex_encode_str`, `base64_encode_str`, `percent_encode_str` in `compiler/std/encoding.craft` took `dst: slice_mut(a, u8)` (immutable binding) and passed `dst` to `*_encode` then read `dst[0..n]`, failing M5's borrow checker with `E001: cannot exclusively borrow 'dst': it is not a mutable place`.
- **Fix:** Marked the parameter `var dst: slice_mut(a, u8)` in those three functions; both `craft check` and all 4 `stdlib/ok_std_encoding_*` runtime tests pass.

---

## CB-009. Generic slice/array range-slicing `s[lo..hi]` rejected with `E512`

- **Status:** Fixed in `stdlib-v2`
- **Symptom:** Range-slicing `s[lo..hi]` on `[]T` or `^[]T` inside generic functions (`std/slice.craft`) failed with `E512: indexing is not allowed on the abstract type '[]T'`.
- **Root cause:** Same as CB-002: `src/sema/range_idx.c` called `tc_param_route(tc, e, PU_INDEX, base)` before `classify(tc, base, &vi)`.
- **Fix:** Call `classify(tc, base, &vi)` first and only invoke `tc_param_route` when `base` is not a built-in slice/array/str.

---

## CB-010. Spec conflict: `std/rand.shuffle` vs. Q204 reserved primitive `shuffle` (`E209`)

- **Status:** Open (spec conflict; worked around in `std/rand.craft` as `shuffle_slice`)
- **Symptom:** Declaring `pub fn shuffle(...)` per `spec/lib/rand.md` fails with `E209: 'shuffle' is reserved for a future primitive` (from Q204 SIMD reservations in `spec/language.md`).
- **Workaround:** Named `shuffle_slice` in `std/rand.craft` with a `// TODO(SI-Q204)` note.

---

## CB-011. Missing `satisfy Eq(str)` in `compiler/prelude/laws.craft`

- **Status:** Fixed in `stdlib-v2`
- **Symptom:** `satisfy(a: lifetime) Hash(str(a))` failed with `E505: no satisfaction of Eq(str(a))` when `Hash(T)` had prerequisite `where Eq(T)` because `Eq(str)` and `Ord(str)` were still marked `blocked` in `compiler/tools/laws.tab`.
- **Fix:** Unblocked `Eq(str)` and `Ord(str)` in `compiler/tools/laws.tab`, regenerated `compiler/prelude/laws.craft` via `tools/gen_laws.sh`, verified `tools/check_prelude.sh`, and restored `where Eq(T)` on `Hash(T)` in `std/hash.craft`.

---

## CB-012. ASan stack-overflow in `traits.c:adt_gc` on recursive `own(Self)` structs

- **Status:** Fixed in `stdlib-v2`
- **Symptom:** Checking `std/errobj.craft` (`pub struct ErrObj { ..., pub cause: Option(own(ErrObj)) }`) crashed `craft` with an AddressSanitizer stack overflow in `src/sema/traits.c:488` (`adt_gc` <-> `gc_carry` <-> `variant_any` <-> `fields_any`).
- **Root cause:** `adt_gc` had no visited-set cycle guard for recursive ADTs through `TY_OWN` / `Option(own(Self))`.
- **Fix:** Added a bounded visited-decl stack (`seen[64]`) in `src/sema/traits.c:adt_gc` to break cycles cleanly.

### CB-013: Method call on `TY_PARAM` field receiver lowers as `SO_MOVE` instead of auto-borrowing `^field`
- **Status:** Open (worked around in `std/io.craft`)
- **Severity:** Medium
- **Symptom:** Calling `self.inner.read(buf)` inside `BufReader(R).read(self: ^BufReader(R), ...)` where `self.inner` has type `R` (`where rw.Reader(R)`) fails M5 borrowck with `E002: cannot move out of a place reached through a borrow`.
- **Root cause:** `src/sir/build_call.c:lower_hx_call` lowers the receiver of an abstract `TY_PARAM` requirement-method call using `lower_val` (`SO_MOVE`) rather than auto-borrowing (`SO_BORROW_MUT` / `SO_BORROW_REF`) according to the requirement operation's `self` parameter mode.
- **Workaround:** Call the requirement operation explicitly with an explicit borrow: `rw.Reader.read(^(*self).inner, buf_sl)`.

### CB-014: `spawn` is a reserved keyword (`E113`), conflicting with `std/process.Command.spawn`
- **Status:** Open (worked around in `std/process.craft`)
- **Severity:** Low (spec/lexer conflict)
- **Symptom:** `pub fn Command.spawn(...)` fails with `E113: 'spawn' is a reserved word`.
- **Root cause:** `spawn` is reserved in the lexer (`spec/grammar.md`), whereas `spec/lib/process.md` specifies `Command.spawn`.
- **Workaround:** Named `Command.launch` with `// TODO(CB-014)` comment.

### CB-015: `error` is a prelude name (`E209`), conflicting with `std/log.error`
- **Status:** Open (worked around in `std/log.craft`)
- **Severity:** Low (spec/prelude conflict)
- **Symptom:** `pub fn error(target: str, msg: str) -> void` in `std/log.craft` fails with `E209: 'error' is a prelude name`.
- **Root cause:** `error` is in the prelude namespace and cannot be shadowed by a top-level item in a module, even though callers would invoke it qualified as `log.error(...)`.
- **Workaround:** Named `log.err` with `// TODO(CB-015)` comment.

### CB-016: `null` is a reserved keyword (`E113`), conflicting with `std/dyn.Dyn.null`
- **Status:** Open (worked around in `std/dyn.craft`)
- **Severity:** Low (spec/lexer conflict)
- **Symptom:** `pub fn Dyn.null() -> Dyn` fails with `E113: 'null' is a reserved word`.
- **Root cause:** `null` is a reserved keyword in the lexer, whereas `spec/lib/dyn.md` specifies `Dyn.null()`.
- **Workaround:** Named `Dyn.nil` with `// TODO(CB-016)` comment.

### CB-017: Bare `include(std/test.craft)` fails to parse because `test` is a keyword (`E114`)
- **Status:** Fixed in `stdlib-v2`
- **Severity:** Medium (syntax/stdlib conflict)
- **Symptom:** `use m_test = include(std/test.craft);` failed with `E114: expected ), found /`.
- **Root cause:** `src/syntax/parse_import.c` only accepted `TK_IDENT` segments in bare `include(...)` paths, whereas `test` is lexed as `TK_KW`.
- **Fix:** Extended `import_path` in `src/syntax/parse_import.c` to accept `TK_KW` path segments (via `kw_name`) in bare `include(...)` paths; `use m_test = include(std/test.craft);` now parses cleanly.




