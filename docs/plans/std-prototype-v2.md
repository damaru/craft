# PRD: `std` Prototype v2 — Full `safec check`-Verified Standard Library (All Unblocked Modules)

Date: 2026-12-19
Status: **Draft plan**
Depends on: M1 (parser), M2 (modules, `.sci`, `comptime fn`/macros), M3 (core types, HM inference, `ADF_GC_CARRYING`), M4 (generics, requirements, `satisfy`, coherence, `dyn_ref`/`dyn_mut`/`dyn_own`, prelude), M5 (SIR, borrow checker, `Drop`, `Send`/`Sync`, `Cell`/`RefCell`/`Rc`/`Mutex`/`Atomic`/`JmpBuf`, `IN_SETJMP`), and `docs/plans/std-prototype.md` (v1: `std/error`, `std/encoding`, `std/target`, `std/meta`, `std/assert`).
Related: `spec/stdlib.md`, `spec/lib/*.md`, `spec/bindings.md`, `spec/memory.md`, `spec/errors.md`, `spec/concurrency.md`, `spec/dyn.md`, `spec/rules.md`.

---

## 1. Problem & Goal

M1–M5 are complete and M6 (`emit-build`) has just started. Five standard library modules already exist in `compiler/std/` (`assert.sc`, `encoding.sc`, `error.sc`, `meta.sc`, `target.sc`), leaving **33 modules** of the 38-module catalogue in `spec/stdlib.md` unwritten.

Because `safec check` runs full parsing, module resolution, `.sci` interface emission, HM type inference, generics/requirements/coherence, SIR construction, and borrow checking **without** needing M6 C99 lowering or M8/M9 C runtime archives, **31 of the remaining 33 modules** (plus completing `std/assert.sc`) can be implemented and checked with `safec check` right now.

**Goal:**
1. Implement all **31 unblocked modules** (and complete `std/assert.sc`) under `compiler/std/`, matching the public APIs in `spec/lib/<module>.md` and the C binding signatures in `spec/bindings.md`.
2. Pass `safec check` cleanly (exit 0, zero warnings) on every module and on cross-module import smoke fixtures, generating valid `.sci` interfaces.
3. Stress-test M4 (generics/coherence/`dyn_*`) and M5 (borrow checker/`Drop`/`Deref`/`Send`/`Sync`) across the full standard library surface early in M6.
4. Leave explicit, greppable **early-draft review banners** and **`TODO(M7-RULES)` / `REVISIT-M7-THEOREMS`** reference comments in every module so later agents (M6/M8/M9 runtime testing and M7 proofs/contracts) have an exact, zero-guesswork roadmap.

### Non-goals
- **No runtime execution / linking tests in this plan.** Modules are verified with `safec check` only; runtime testing happens as M6/M8/M9/M10 land.
- **No M7-blocked modules:**
  - `std/induct` (`spec/lib/induct.md`) — consists entirely of `theorem` proof definitions (`refl`, `rewrite`, `absurd`, `forall`); deferred to M7.
  - `std/derive` (`spec/lib/derive.md`) — depends on M7 generated `Eq` proofs (Q178) and full multi-item `-> decl` quote macros; deferred to M7/M10.
- **No silent spec divergence:** Any compiler bug or spec ambiguity uncovered while checking a module is logged as `SI-nnn` in `compiler/docs/spec-issues.md`.

---

## 2. Mandatory File Conventions (Required in Every Module)

Every `.sc` file created or updated under this plan **MUST** follow both rules below. A verification script (`s01`) checks these headers automatically.

### 2.1 Mandatory Early-Draft File Header
Every module file MUST begin with this banner at the top of the file:

```safec
// ============================================================================
// STATUS: EARLY DRAFT — verified with `safec check` only (NOT runtime-tested).
// This file MUST be reviewed, audited (especially `unsafe` blocks and C ABI
// signatures), and runtime-tested once M6/M8/M9/M10 lowering & bindings land.
//
// Spec:         spec/lib/<module>.md
// Bindings:     <none | spec/bindings.md §...>
// Revisit for:  M6/M8/M9 runtime tests; M7 contracts, laws, and theorems.
// ============================================================================
```

### 2.2 Mandatory Rules, Contracts & Theorems Reference Comments (For Later M7 Agent)
M7 (proofs, contracts, `decreases`, `law`/`theorem` verification) is not yet implemented. Rather than silently omitting contracts, laws, and theorems—or writing unchecked placeholders that fail today—**every agent implementing a module MUST**:

1. **Summarize M7 revisit items in the file header** under a `// REVISIT-M7-RULES:` block listing every `requires`, `ensures`, `decreases`, `satisfy` law line, and `theorem` specified by `spec/lib/<module>.md` or implied by `spec/rules.md`.
2. **Place inline `// TODO(M7-RULES):` comments immediately above each affected function, loop, or `satisfy` block**, giving the exact proposed Craft contract/law/theorem syntax as a reference for the later M7 agent. Example:

```safec
// TODO(M7-RULES): Revisit in M7 to attach contract and verify discharge:
//   requires(dst.len() >= src.len())
//   ensures((_) => true) by test(sample(64))
//   loop decreases(n - i)
pub fn copy(T: type, dst: ^[]T, src: []T) -> void where Copy(T) {
    ...
}

// TODO(M7-RULES): Revisit in M7 to attach requirement laws:
//   theorem eq_refl(a: &MyType) -> holds(a == a) by proof;
//   theorem eq_sym(a: &MyType, b: &MyType) -> (holds(a == b)) -> holds(b == a) by proof;
//   theorem eq_trans(...) by proof;
satisfy Eq(MyType) {}
```

3. **Do NOT delete or paraphrase spec invariants**—copy the exact semantic conditions (`len <= cap`, `UTF-8 maximal subpart`, `writer preference`, `no aliasing`, `sortedness`, `round-trip`, `overflow-free`, etc.) into the `// TODO(M7-RULES):` block so the M7 agent does not have to rediscover them.

---

## 3. Dependency-Ordered Stages

| Stage | Modules | Count | Depends on |
|---|---|---|---|
| **S0** | Check harness, header/comment linter, prelude audit | 0 | M5 |
| **S1** | `mem`, `rw`, `fmt`, `assert` (update), `utf8`, `cell` | 5 new + 1 update | S0 |
| **S2** | `slice`, `hash`, `num`, `rand` | 4 | S1 |
| **S3** | `vec`, `str`, `map`, `arena`, `errobj`, `path` | 6 | S1, S2 |
| **S4** | `atomic`, `rc`, `sync` | 3 | S1, S3 |
| **S5** | `setjmp`, `math`, `time`, `io` | 4 | S1, S3, S4 |
| **S6** | `os`, `fs`, `process`, `net`, `cli`, `log`, `test` | 7 | S3, S4, S5 |
| **S7** | `dyn`, `json`, close-out & `compiler/docs/stdlib.md` | 2 | S3, S5, S6 |
| **Total** | **31 new + 1 updated** (+ 5 existing = **36/38**) | **32 tasks** | — |

---

## 4. Detailed Steps Per Stage and Module

### Stage S0 — Verification Harness & Prelude Audit

| ID | Task | Done When |
|---|---|---|
| **s01** | Create `compiler/tests/stdlib-check/check_all.sh`: runs `compiler/build/safec check` on every `compiler/std/*.sc` in topological order, verifies exit 0 and zero warnings, and verifies every file created in v2 contains both `STATUS: EARLY DRAFT` and `REVISIT-M7-RULES` (or `REVISIT-M7-RULES: none`). | `sh compiler/tests/stdlib-check/check_all.sh` passes on existing 5 modules. |
| **s02** | Audit `compiler/prelude/{core,cmp,index,ints,floats,reqs}.sc` for any commented-out prelude traits (`Index*`, `Deref`/`DerefMut`, `AsSlice`/`AsSliceMut`/`AsStr`, `Iterator`/`IntoIter`, `PartialEq`/`Eq`/`PartialOrd`/`Ord`, `Hash` conflict with `std/hash`). Uncomment/fix or log `SI-nnn` in `compiler/docs/spec-issues.md`. | `sh compiler/tools/check_prelude.sh` and `make -C compiler test` pass. |

---

### Stage S1 — Tier 1 Core Primitives (`mem`, `rw`, `fmt`, `assert`, `utf8`, `cell`)

#### `s11` — `compiler/std/mem.sc` (`spec/lib/mem.md`)
- **Imports:** prelude only.
- **Implement:**
  - `pub struct AllocErr { pub size: usize }` + `satisfy error.Error(AllocErr)` (or import `std/error`).
  - Generic slice helpers: `copy(T, dst: ^[]T, src: []T)`, `copy_within(T, s: ^[]T, src_lo, src_hi, dst_lo)`, `fill(T, dst: ^[]T, val: T)`, `zero(T, dst: ^[]T)` (`where Zeroable(T)`), `equal(T, a: []T, b: []T)` (`where PartialEq(T)`).
  - Raw byte/pointer helpers (`unsafe`) if listed in `spec/lib/mem.md` (`size_of`, `align_of`, `transmute`/byte copy wrappers).
- **Rules & Theorems to document in `// TODO(M7-RULES):`:**
  - `copy`: `requires(dst.len() >= src.len())`, `ensures` elementwise equality `forall i < src.len(): dst[i] == src[i]`, loop `decreases(src.len() - i)`.
  - `copy_within`: `requires(src_lo <= src_hi && src_hi <= s.len() && dst_lo + (src_hi - src_lo) <= s.len())`, overlap-safe direction invariant.
  - `zero`: `ensures` all bytes zeroed.
- **Done when:** `safec check compiler/std/mem.sc` exits 0 with zero warnings.

#### `s12` — `compiler/std/rw.sc` (`spec/lib/rw.md`)
- **Imports:** `std/error`, `std/mem`.
- **Implement:**
  - `pub enum IoErrKind { NotFound, PermissionDenied, AlreadyExists, WouldBlock, Interrupted, TimedOut, UnexpectedEof, BrokenPipe, InvalidInput, OutOfSpace, Other, ... }` (exact variants from `spec/lib/rw.md`).
  - `pub struct IoErr { pub kind: IoErrKind, pub code: i32 }` + `IoErr.from_status(code: i32) -> IoErr` + `satisfy error.Error(IoErr)`.
  - `pub requirement Reader(T: type) { fn read(self: ^T, buf: ^[]u8) -> usize or IoErr; }`
  - `pub requirement Writer(T: type) { fn write(self: ^T, buf: []u8) -> usize or IoErr; fn flush(self: ^T) -> void or IoErr; }`
  - `pub struct SliceReader(a: lifetime)` + `satisfy Reader(SliceReader(a))`.
  - `pub struct SliceWriter(a: lifetime)` + `satisfy Writer(SliceWriter(a))`.
  - Generic free helpers: `read_exact`, `write_all`, `write_str`, `copy_all` (plus `dyn_mut(a, Reader)` / `dyn_mut(a, Writer)` support).
- **Rules & Theorems to document in `// TODO(M7-RULES):`:**
  - `Reader.read`: `ensures((n) => n <= buf.len())` (when `Ok(n)`).
  - `Writer.write`: `ensures((n) => n <= buf.len())` (when `Ok(n)`).
  - `SliceReader` / `SliceWriter`: cursor monotonicity `pos <= buf.len()`; `write_all` / `read_exact` termination `decreases(remaining)` (noting external `Reader`/`Writer` progress assumption).
- **Done when:** `safec check compiler/std/rw.sc` exits 0 with zero warnings.

#### `s13` — `compiler/std/fmt.sc` (`spec/lib/fmt.md`)
- **Imports:** `std/rw`, `std/mem`.
- **Implement:**
  - `pub struct Formatter(a: lifetime)` wrapping `dyn_mut(a, rw.Writer)` + width/precision/align/fill/radix/alternate flags per `spec/lib/fmt.md`.
  - `pub requirement Format(T: type) { fn format(self: &T, f: ^Formatter) -> void or rw.IoErr; }`
  - `satisfy Format(...)` for primitives (`bool`, `char`, `i8..i64`, `isize`, `u8..u64`, `usize`, `f32`, `f64`, `str(a)`).
  - Decimal/hex/octal/binary integer formatting and float formatting helpers into `Formatter` / `SliceWriter` (`format_buf`).
- **Rules & Theorems to document in `// TODO(M7-RULES):`:**
  - Radix bounds `requires(radix >= 2 && radix <= 36)` on internal integer-to-digits helpers.
  - Loop `decreases(v)` (`v = v / radix`) for digit extraction.
  - Fixed stack buffer bounds (`buf[64]` sufficient for 64-bit binary + sign).
- **Done when:** `safec check compiler/std/fmt.sc` exits 0 with zero warnings.

#### `s14` — Update `compiler/std/assert.sc` (`spec/lib/assert.md`)
- **Imports:** `std/meta`, `std/target`, `std/fmt`, `std/rw`.
- **Implement:**
  - Keep existing `assert`, `assert_msg`, `debug_assert`, `debug_assert_msg` intact.
  - Add `assert_eq`, `assert_ne`, `debug_assert_eq`, `debug_assert_ne` macros formatting both operands via `fmt.Format` into a fixed stack `SliceWriter` before calling `trap(...)` (evaluating each operand exactly once).
  - Add early-draft / `REVISIT-M7-RULES` header note distinguishing runtime `assert*` traps from M7 static `requires`/`theorem` obligations.
- **Done when:** `safec check compiler/std/assert.sc` exits 0 with zero warnings.

#### `s15` — `compiler/std/utf8.sc` (`spec/lib/utf8.md`)
- **Imports:** `std/error`.
- **Implement:**
  - `pub struct Utf8Err { pub valid_up_to: usize, pub error_len: Option(u8) }` + `satisfy error.Error(Utf8Err)`.
  - `validate(bytes: []u8) -> str or Utf8Err`, `is_valid(bytes: []u8) -> bool`.
  - `decode(bytes: []u8) -> (char, usize) or Utf8Err`, `encode(c: char, dst: ^[]u8) -> usize` (or `Option(usize)` per `spec/lib/utf8.md`).
  - `pub struct Chars(a: lifetime)` (`Copy` iterator, Q184) + `chars(a: lifetime, s: str(a)) -> Chars(a)` + `satisfy Iterator(Chars(a), char)` (maximal-subpart U+FFFD replacement).
- **Rules & Theorems to document in `// TODO(M7-RULES):`:**
  - `encode` / `decode` round-trip theorem: `theorem utf8_roundtrip(c: char) -> ... by test(all())` (all Unicode scalars $\le 0x10FFFF$, excluding surrogates).
  - `encode` length invariant: `ensures((n) => n >= 1 && n <= 4)`.
  - `validate`: `valid_up_to <= bytes.len()`; `Chars.next` loop `decreases(rem.len())` (always advances by $\ge 1$ byte).
- **Done when:** `safec check compiler/std/utf8.sc` exits 0 with zero warnings.

#### `s16` — `compiler/std/cell.sc` (`spec/lib/cell.md`)
- **Imports:** `std/error`, `std/fmt`.
- **Implement:**
  - `pub struct BorrowErr {}` + `satisfy error.Error(BorrowErr)`.
  - `pub struct Cell(T: type) where Copy(T)` with `new`, `get`, `set`, `replace`, `swap` (using `unsafe` interior mutation; never `Sync`).
  - `pub struct RefCell(T: type)` with `new`, `borrow`, `borrow_mut`, `try_borrow`, `try_borrow_mut`, `into_inner`.
  - `pub struct Ref(a: lifetime, T: type)` and `pub struct RefMut(a: lifetime, T: type)` guards with `Drop`, `Deref`/`DerefMut` (respecting E321: no `self` methods on `Deref` types — associated functions `Ref.map`, `Ref.clone`, `RefMut.map` per `spec/memory.md` §2b).
- **Rules & Theorems to document in `// TODO(M7-RULES):`:**
  - Borrow-count state machine invariant: `state == 0` (unborrowed), `state > 0` (`state` shared guards), `state == -1` (exclusive guard); overflow check on shared borrow count.
  - Note per `spec/rules.md` §C.5 / E513: `Cell` and `RefCell` are interior-mutable and excluded from `by proof` / `requires` / `ensures`.
- **Done when:** `safec check compiler/std/cell.sc` exits 0 with zero warnings.

---

### Stage S2 — Tier 1 Algorithms, Hashing, Numbers & Random (`slice`, `hash`, `num`, `rand`)

#### `s21` — `compiler/std/slice.sc` (`spec/lib/slice.md`)
- **Imports:** `std/mem`.
- **Implement:**
  - Generic `sort(T, s: ^[]T) where Ord(T)`, `sort_by(T, s: ^[]T, cmp: &((&T, &T) -> Ordering))` (in-place, no allocator: e.g., heapsort/introsort/insertion sort).
  - `binary_search(T, s: []T, key: &T) -> Result(usize, usize) where Ord(T)`, `binary_search_by`.
  - `reverse(T, s: ^[]T)`, `find(T, s: []T, key: &T) -> Option(usize) where PartialEq(T)`, `contains`, `starts_with`, `ends_with`, `split_at`, `split_at_mut`, `chunks`, `windows`, `Iter(a, T)` (`Copy` iterator, Q184).
- **Rules & Theorems to document in `// TODO(M7-RULES):`:**
  - `binary_search`: `requires(is_sorted(s))`, loop `decreases(hi - lo)`, `ensures(Ok(i) => i < s.len() && s[i] == *key; Err(i) => i <= s.len())`.
  - `sort`: `ensures` sortedness + permutation of `old(s)` (dischargeable `by test(sample(N))` in M7).
  - `reverse`: involution theorem `reverse(reverse(s)) == s`, loop `decreases(hi - lo)`.
  - `split_at` / `split_at_mut`: `requires(mid <= s.len())`, disjointness contract (`Held` / Q205).
- **Done when:** `safec check compiler/std/slice.sc` exits 0 with zero warnings.

#### `s22` — `compiler/std/hash.sc` (`spec/lib/hash.md`)
- **Imports:** `std/mem`, `std/encoding`.
- **Implement:**
  - `pub requirement Hasher(H: type)` (`write_bytes`, `finish`).
  - `pub requirement Hash(T: type) { fn hash(H: type, self: &T, h: ^H) -> void where Hasher(H); }`
  - `pub requirement StrKey(T: type)` (Q163) for heterogeneous `str` lookup in `Map`.
  - `satisfy Hash` for primitives, `str(a)`, `[]T where Hash(T)`, tuples.
  - Concrete hashers: `Fnv1a64`, `SipHash24` (keyed, Q175), `Sha256` (streaming `update`/`finish` -> `[32]u8`), `ByteLog`.
- **Rules & Theorems to document in `// TODO(M7-RULES):`:**
  - `Hash` consistency law: `theorem hash_eq(a: &T, b: &T) -> (holds(*a == *b)) -> eq(u64, hash_one(a), hash_one(b))` (`by test` / `by proof` for primitives).
  - `Sha256`: padding length invariant (`(total_len + 9) % 64`), block loop `decreases(rem.len())`.
- **Done when:** `safec check compiler/std/hash.sc` exits 0 with zero warnings.

#### `s23` — `compiler/std/num.sc` (`spec/lib/num.md`)
- **Imports:** `std/error`, `std/fmt`.
- **Implement:**
  - `pub enum ParseErrKind { Empty, InvalidDigit, Overflow, Underflow, InvalidFloat }` + `pub struct ParseErr` + `satisfy error.Error(ParseErr)`.
  - `parse_i8..parse_i64`, `parse_isize`, `parse_u8..parse_u64`, `parse_usize`, `parse_int_radix` (generic or per-width per `spec/lib/num.md`).
  - Correctly-rounded locale-free `parse_f64(s: str) -> f64 or ParseErr`, `parse_f32(s: str) -> f32 or ParseErr` (Eisel-Lemire + fallback / decimal big-int fixed stack buffer).
  - `try_float_to_int` / `sat_float_to_int` (Q179).
- **Rules & Theorems to document in `// TODO(M7-RULES):`:**
  - `parse_int_radix`: `requires(radix >= 2 && radix <= 36)`, loop `decreases(s.len() - i)`.
  - Integer parse overflow check invariants (exact `max / radix` boundary).
  - Note per `spec/rules.md` §C.5: `parse_f64`/`parse_f32` and `float_to_int` touch floats and are discharged `by test` / `by assume`, not `by proof`.
- **Done when:** `safec check compiler/std/num.sc` exits 0 with zero warnings.

#### `s24` — `compiler/std/rand.sc` (`spec/lib/rand.md`)
- **Imports:** `std/error`.
- **Implement:**
  - `pub requirement Rng(R: type)` (`next_u64`, `next_u32`, `fill_bytes`).
  - `pub requirement EntropySource(E: type)` (`fill_entropy(self: ^E, dst: ^[]u8) -> void or ...`).
  - `pragma(no_copy) pub struct SplitMix64` + `seed`, `next_u64`, `split()` (Q184) + `satisfy Rng(SplitMix64)`.
  - `pragma(no_copy) pub struct Pcg32` + `seed`, `next_u32`, `next_u64`, `split()` (Q184) + `satisfy Rng(Pcg32)`.
  - Bounded uniform helpers: `range_u64(R, r: ^R, lo, hi)`, `range_usize`, `shuffle(T, R, s: ^[]T, r: ^R)`.
- **Rules & Theorems to document in `// TODO(M7-RULES):`:**
  - `range_u64`: `requires(lo < hi)`, `ensures((v) => lo <= v && v < hi)` (Lemire rejection loop — document termination as `by assume("rejection sampling terminates a.s.")`).
  - `SplitMix64` determinism: matches `spec/rules.md` §B.2 SplitMix64 constants verbatim.
- **Done when:** `safec check compiler/std/rand.sc` exits 0 with zero warnings.

---

### Stage S3 — Tier 2 Core Collections & Memory (`vec`, `str`, `map`, `arena`, `errobj`, `path`)

#### `s31` — `compiler/std/vec.sc` (`spec/lib/vec.md`)
- **Imports:** `std/mem`, `std/rw`, `std/slice`.
- **Implement:**
  - `pub struct Vec(T: type)` (raw `ptr(T)`, `len: usize`, `cap: usize`; GC-traced alloc when `T` is GC-carrying per `spec/memory.md` §2a via `extern "C"` `sc_gc_alloc_uncollectable` / `calloc` / `realloc` / `free`).
  - Methods: `new`, `with_capacity`, `len`, `cap`, `is_empty`, `push`, `try_push`, `pop`, `reserve`, `try_reserve`, `clear`, `truncate`, `insert`, `remove`, `swap_remove`, `as_slice`, `as_slice_mut`, `extend_from_slice`.
  - Satisfactions: `Drop(Vec(T))`, `AsSlice(Vec(T), T)`, `AsSliceMut(Vec(T), T)`, `Index`/`IndexRef`/`IndexMut`/`IndexSet`, `IntoIter(Vec(T), ...)` + `IntoIter(ref(a, Vec(T)), ...)` + `IntoIter(mut(a, Vec(T)), ...)`, `rw.Writer(Vec(u8))`.
- **Rules & Theorems to document in `// TODO(M7-RULES):`:**
  - Structural invariant: `len <= cap`, `cap == 0 => ptr == null`, `cap > 0 => ptr != null` and `ptr[0..len]` initialized.
  - `insert`: `requires(idx <= self.len())`; `remove`/`swap_remove`: `requires(idx < self.len())`.
  - `Drop(Vec(T))`: note `spec/proposals/drop-check-soundness.md` (`pragma(may_dangle(T))`) once adopted.
  - Growth capacity doubling overflow check (`cap <= usize.max_value() / 2`).
- **Done when:** `safec check compiler/std/vec.sc` exits 0 with zero warnings.

#### `s32` — `compiler/std/str.sc` (`spec/lib/str.md`)
- **Imports:** `std/mem`, `std/rw`, `std/fmt`, `std/hash`, `std/utf8`, `std/vec`, `std/error`.
- **Implement:**
  - `pub struct String` (wrapping `Vec(u8)`): `new`, `with_capacity`, `from_str`, `from_bytes`, `len`, `is_empty`, `push_byte`, `push_str`, `push_char`, `clear`, `as_str`, `as_bytes`, `into_bytes`, `format` (using `fmt.Formatter`).
  - Satisfactions on `String`: `Drop`, `AsStr`, `AsSlice(String, u8)`, `rw.Writer(String)`, `fmt.Format(String)`, `hash.Hash(String)`, `hash.StrKey(String)`, `PartialEq`/`Eq`/`PartialOrd`/`Ord`.
  - `pub struct CStr(a: lifetime)` & `pub struct CString` (`Drop`): `from_str` (checks interior NUL), `as_ptr`, `as_bytes`, `as_bytes_with_nul`, `as_str` (note `spec/proposals/cstr-as-str-utf8-consistency.md`), `comptime fn cstr(s: str) -> CStr(static)`.
  - Slice/string helpers: `split`, `trim_ascii`, `find`, `starts_with`, `ends_with`, `is_ascii_*`.
- **Rules & Theorems to document in `// TODO(M7-RULES):`:**
  - `CString` invariant: `bytes.len() >= 1 && bytes[bytes.len() - 1] == 0` and no interior `0` in `bytes[0..bytes.len()-1]`.
  - `Eq`/`Ord`/`Hash` laws on `String` (delegated to byte-slice `PartialEq`/`Ord`/`Hash` laws).
  - `trim_ascii`/`split` loop `decreases(hi - lo)`.
- **Done when:** `safec check compiler/std/str.sc` exits 0 with zero warnings.

#### `s33` — `compiler/std/map.sc` (`spec/lib/map.md`)
- **Imports:** `std/mem`, `std/hash`, `std/vec`.
- **Implement:**
  - `pub struct Map(K: type, V: type) where hash.Hash(K), Eq(K)` (open-addressing / Robin Hood or SwissTable over `Vec`/raw buffer; GC-traced when `K` or `V` is GC-carrying).
  - Methods: `new`, `with_capacity`, `len`, `is_empty`, `insert`, `try_insert`, `get`, `get_mut`, `get_str` (via `StrKey`), `contains_key`, `remove`, `clear`, `keys`, `values`, `iter`, `iter_mut`.
  - Satisfactions: `Drop`, `Index`/`IndexRef`/`IndexMut`/`IndexSet`, `IntoIter`.
  - `pub struct Set(K: type) where hash.Hash(K), Eq(K)` wrapping `Map(K, u8)` (or dedicated set per `spec/lib/map.md`).
- **Rules & Theorems to document in `// TODO(M7-RULES):`:**
  - Load-factor invariant: `len < cap` when `cap > 0` (guarantees probe loop terminates, `decreases(cap - probed)`).
  - Key uniqueness invariant: no two occupied slots satisfy `k1 == k2`.
  - `Drop`: note `pragma(may_dangle(K, V))` once drop-check proposal is adopted.
- **Done when:** `safec check compiler/std/map.sc` exits 0 with zero warnings.

#### `s34` — `compiler/std/arena.sc` (`spec/lib/arena.md`)
- **Imports:** `std/mem`.
- **Implement:**
  - `pub struct Arena` (chunk list, interior-mutable `ref(a, Arena)` allocation returning `mut(a, T)` / `slice_mut(a, T)`).
  - Methods: `new(chunk_size: usize)`, `alloc(T, a, self: ref(a, Arena), val: T) -> mut(a, T)` (rejecting `Drop` E320 and `gc` E013 per `spec/memory.md` §1), `alloc_slice(T, ...) where Zeroable(T)`, `try_alloc`, `try_alloc_slice`, `reset(self: ^Arena)`, `used(self: &Arena) -> usize`.
  - `satisfy Drop(Arena)`.
- **Rules & Theorems to document in `// TODO(M7-RULES):`:**
  - Alignment invariant: returned pointer aligned to `alignof(T)`, `cursor <= chunk_cap`.
  - Note per `spec/rules.md` §C.5 / E513: `Arena` is interior-mutable and excluded from `by proof` / `requires` / `ensures`.
  - Note `spec/proposals/arena-scratch-checkpoints.md` (`Scratch(a)` checkpoint extension) as a follow-up.
- **Done when:** `safec check compiler/std/arena.sc` exits 0 with zero warnings.

#### `s35` — `compiler/std/errobj.sc` (`spec/lib/errobj.md`)
- **Imports:** `std/error`, `std/str`, `std/fmt`, `std/meta`.
- **Implement:**
  - `pub struct ErrObj { pub code: i32, pub msg: str.String, pub at: meta.Location, pub cause: Option(own(ErrObj)) }` (exact fields per `spec/lib/errobj.md`).
  - `ErrObj.new`, `ErrObj.with_cause`, `ErrObj.chain_iter`.
  - `satisfy error.Error(ErrObj)`, `satisfy fmt.Format(ErrObj)`.
  - Generic `satisfy (F: type) ErrFrom(own(ErrObj), F) where error.Error(F)`.
  - `macro here(...)` / `comptime fn here(...)` capturing call-site `meta.Location`.
- **Rules & Theorems to document in `// TODO(M7-RULES):`:**
  - Cause-chain acyclicity (guaranteed structurally by `own(ErrObj)` tree ownership — no cycles possible).
- **Done when:** `safec check compiler/std/errobj.sc` exits 0 with zero warnings.

#### `s36` — `compiler/std/path.sc` (`spec/lib/path.md`)
- **Imports:** `std/str`, `std/vec`, `std/target`.
- **Implement:**
  - Pure textual path operations (no OS bindings): `join`, `join_all`, `dirname`, `basename`, `extension`, `stem`, `is_absolute`, `normalize`, `components` iterator.
- **Rules & Theorems to document in `// TODO(M7-RULES):`:**
  - `normalize` idempotence: `theorem normalize_idempotent(p: str) -> eq(..., normalize(normalize(p)), normalize(p)) by test(sample(128))`.
  - `dirname`/`basename` slice bounds `<= p.len()`.
- **Done when:** `safec check compiler/std/path.sc` exits 0 with zero warnings.

---

### Stage S4 — Concurrency Primitives & Reference Counting (`atomic`, `rc`, `sync`)

#### `s41` — `compiler/std/atomic.sc` (`spec/lib/atomic.md`)
- **Imports:** prelude only.
- **Extern `"C"` declarations:** `sc_atomic8_*`, `sc_atomic16_*`, `sc_atomic32_*`, `sc_atomic64_*`, `sc_atomic_fence` from `spec/bindings.md` §2.4.
- **Implement:**
  - `pub enum Ordering { Relaxed, Acquire, Release, AcqRel, SeqCst }`.
  - `pub struct Atomic(T: type)` (wrapping opaque storage bytes / `sc_atomic*`), `Atomic.new`, `load`, `store`, `swap`, `compare_exchange`, `fetch_add`, `fetch_sub`, `fetch_and`, `fetch_or`, `fetch_xor`, `fetch_min`, `fetch_max` (CAS loops per Q182), `is_lock_free()`.
  - `pub fn fence(ord: Ordering) -> void`.
  - `unsafe satisfy Send`/`Sync` per `spec/lib/atomic.md`.
- **Rules & Theorems to document in `// TODO(M7-RULES):`:**
  - Ordering validity preconditions (e.g., `load` forbids `Release`/`AcqRel`; `store` forbids `Acquire`/`AcqRel` — check `spec/lib/atomic.md`).
  - Note per `spec/rules.md` §C.5: `Atomic` is interior-mutable and excluded from `by proof`.
- **Done when:** `safec check compiler/std/atomic.sc` exits 0 with zero warnings.

#### `s42` — `compiler/std/rc.sc` (`spec/lib/rc.md`)
- **Imports:** `std/atomic`, `std/cell`, `std/mem`.
- **Implement:**
  - `pub struct Rc(T: type)`, `pub struct Weak(T: type)` (two-count layout: strong + weak, non-atomic).
  - `pub struct Arc(T: type)`, `pub struct ArcWeak(T: type)` (two-count layout using `atomic.Atomic(usize)`).
  - Associated methods (respecting E321 if `Deref` is satisfied, or `.get()` per `spec/memory.md` §2): `new`, `try_new`, `clone`, `downgrade`, `upgrade`, `strong_count`, `weak_count`, `try_unwrap`, `get_mut`.
  - `Drop` satisfactions for all 4 types; `unsafe satisfy Send(Arc(T)) where Send(T), Sync(T)` and `Sync(Arc(T)) where Send(T), Sync(T)` (likewise `ArcWeak`).
- **Rules & Theorems to document in `// TODO(M7-RULES):`:**
  - Reference-count invariants: `strong >= 1 => weak >= 1` (implicit weak held by all strong refs combined); deallocate payload on `strong == 0`, deallocate control block on `weak == 0`; overflow trap on `strong == usize.max_value()`.
  - `Acquire`/`Release` memory-ordering justification for `Arc.drop` decrement.
- **Done when:** `safec check compiler/std/rc.sc` exits 0 with zero warnings.

#### `s43` — `compiler/std/sync.sc` (`spec/lib/sync.md`)
- **Imports:** `std/atomic`, `std/error`, `std/time` (or `u64` ms timeouts per `spec/lib/sync.md`).
- **Extern `"C"` declarations:** `sc_mutex_*`, `sc_rwlock_*`, `sc_cond_*`, `sc_chan_*` from `spec/bindings.md` §2.4.
- **Implement:**
  - `pub struct Mutex(T: type)` + `MutexGuard(a, T)` (`Drop`, `Deref`/`DerefMut`): `new`, `lock`, `try_lock`, `lock_nc`, `into_inner`.
  - `pub struct RwLock(T: type)` + `ReadGuard(a, T)` + `WriteGuard(a, T)`: `new`, `read`, `try_read`, `read_nc`, `write`, `try_write`, `write_nc`, `into_inner`.
  - `pub struct Condvar`: `new`, `wait`, `wait_timeout`, `notify_one`, `notify_all` + `Drop`.
  - `pub struct Channel(T: type)` + `ChanErr`: `new(cap)`, `send`, `try_send`, `recv`, `try_recv`, `close` + `Drop`.
  - `unsafe satisfy Send`/`Sync` per `spec/concurrency.md` §3 & `spec/lib/sync.md`.
- **Rules & Theorems to document in `// TODO(M7-RULES):`:**
  - `Mutex.lock_nc` / `RwLock.*_nc` caller obligation: must not block on cancellable operations while holding guard.
  - `Condvar`: permanently bound to first `Mutex` (mismatch traps); `wait` re-acquires non-cancellably.
  - `RwLock`: writer preference, non-reentrant reads.
- **Done when:** `safec check compiler/std/sync.sc` exits 0 with zero warnings.

---

### Stage S5 — Binding-Backed `setjmp`, `math`, `time`, `io`

#### `s51` — `compiler/std/setjmp.sc` (`spec/lib/setjmp.md`, SI-036)
- **Imports:** prelude only.
- **Implement:**
  - Compiler-provided intrinsic storage type `pub struct JmpBuf;` (already recognized by M5 `sendsync.c` and `unsafe_setjmp.c`).
  - `pub unsafe fn setjmp(buf: ^JmpBuf) -> c_int;` (intrinsic `IN_SETJMP`).
  - `pub unsafe fn longjmp(buf: ^JmpBuf, val: c_int) diverges;` (intrinsic `IN_LONGJMP`).
- **Rules & Theorems to document in `// TODO(M7-RULES):`:**
  - `REVISIT-M7-RULES: none` (strictly `unsafe`, excluded from contracts/proofs per `spec/rules.md` §C.5).
  - Note `spec/proposals/setjmp-auto-volatile-address-taken.md` for M6 lowering.
- **Done when:** `safec check compiler/std/setjmp.sc` exits 0 with zero warnings.

#### `s52` — `compiler/std/math.sc` (`spec/lib/math.md`)
- **Imports:** prelude only.
- **Extern `"C"` declarations:** `sc_math_sin`, `sc_math_cos`, ..., `sc_math_sqrt`, `sc_math_fma`, `sc_math_floor`, `sc_math_ceil`, `sc_math_round_even`, ... and `*f` twins from `spec/bindings.md` §5.
- **Implement:**
  - Mathematical constants (`PI`, `TAU`, `E`, `LN2`, `SQRT2`, etc.).
  - Wrappers for all f64/f32 transcendentals & exact ops from `spec/lib/math.md`.
  - Generic `min`, `max`, `clamp` (`where Ord(T)`), `is_nan`, `is_inf`, `is_finite`.
  - Deterministic reductions: `sum`, `dot`, `norm2` (8 interleaved accumulators + balanced tree, Q203), `sum_ordered`.
- **Rules & Theorems to document in `// TODO(M7-RULES):`:**
  - `clamp(T, x, lo, hi)`: `requires(lo <= hi)`, `ensures((r) => lo <= r && r <= hi)` (`by proof` for `Ord(T)`!).
  - `min`/`max`: `ensures((r) => r <= a && r <= b)` (`by proof` using `Ord` laws).
  - `dot`: `requires(a.len() == b.len())`.
  - Note per `spec/rules.md` §C.5: float transcendentals are excluded from `by proof` (tested against CORE-MATH golden corpus in M8).
- **Done when:** `safec check compiler/std/math.sc` exits 0 with zero warnings.

#### `s53` — `compiler/std/time.sc` (`spec/lib/time.md`)
- **Imports:** `std/error`, `std/rw`, `std/fmt`, `std/num`.
- **Extern `"C"` declarations:** `sc_time_monotonic_ns`, `sc_time_wall_ns`, `sc_time_cpu_ns` from `spec/bindings.md` §3.
- **Implement:**
  - Pure Tier-1 types: `pub struct Duration { ... }` (`from_secs`, `from_millis`, `from_micros`, `from_nanos`, `as_millis` -> `u64` for timeouts, checked/saturating arithmetic, `PartialEq`/`Eq`/`PartialOrd`/`Ord`, `fmt.Format`).
  - `pub struct DateTime` + RFC-3339 `format` into `rw.Writer` and `parse_rfc3339(s: str) -> DateTime or TimeErr`.
  - Binding-backed: `pub struct Instant` (`Instant.now`, `elapsed`, `duration_since`), `pub struct SystemTime` (`SystemTime.now`, `duration_since`), `cpu_time()`.
- **Rules & Theorems to document in `// TODO(M7-RULES):`:**
  - `Duration`: `nanos < 1_000_000_000` normalization invariant; `Eq`/`Ord` laws (`by proof`).
  - `DateTime`: `month in 1..=12`, `day in 1..=days_in_month(year, month)`, `hour < 24`, `min < 60`, `sec <= 60`; RFC-3339 parse/format round-trip (`by test(sample(256))`).
- **Done when:** `safec check compiler/std/time.sc` exits 0 with zero warnings.

#### `s54` — `compiler/std/io.sc` (`spec/lib/io.md`)
- **Imports:** `std/rw`, `std/fmt`, `std/str`, `std/vec`, `std/meta`.
- **Extern `"C"` declarations:** `sc_stdio_stdin`, `sc_stdio_stdout`, `sc_stdio_stderr`, `sc_stdio_read`, `sc_stdio_write`, `sc_stdio_flush`, `sc_fs_*` (for `read_file`/`write_file`/`append_file`) from `spec/bindings.md` §3.
- **Implement:**
  - `pub struct BufReader(R: type) where rw.Reader(R)` + `read_line`, `lines` + `satisfy rw.Reader(BufReader(R))`.
  - `pub struct BufWriter(W: type) where rw.Writer(W)` + `Drop` flush + `satisfy rw.Writer(BufWriter(W))`.
  - `Stdin`, `Stdout`, `Stderr` handles (`stdin()`, `stdout()`, `stderr()`) satisfying `rw.Reader`/`rw.Writer`.
  - Convenience helpers: `read_file(path: str) -> str.String or rw.IoErr`, `read_file_bytes`, `write_file`, `append_file`.
  - Variadic `macro print(...)`, `println(...)`, `eprint(...)`, `eprintln(...)`, `try_print(...)`, `try_println(...)` using Q167 rest params `args: ...expr` (if M2 rest-param limit hits >2 args, document in `SI-nnn` and implement the checkable subset).
- **Rules & Theorems to document in `// TODO(M7-RULES):`:**
  - `BufReader` invariant: `pos <= filled && filled <= buf.len()`.
  - `BufWriter` invariant: `len <= buf.len()`.
- **Done when:** `safec check compiler/std/io.sc` exits 0 with zero warnings.

---

### Stage S6 — Binding-Backed OS, FS, Process, Net, CLI, Log & Test

#### `s61` — `compiler/std/os.sc` (`spec/lib/os.md`)
- **Imports:** `std/error`, `std/rw`, `std/str`, `std/vec`, `std/rand`.
- **Extern `"C"` declarations:** `sc_os_argc`, `sc_os_argv`, `sc_env_get`, `sc_env_iter_*`, `sc_os_cwd`, `sc_os_chdir`, `sc_os_exit`, `sc_os_abort`, `sc_sig_*`, `sc_os_entropy` from `spec/bindings.md` §3.
- **Implement:**
  - `args()`, `env_get(key: str) -> Option(str(static))`, `env_vars()`, `unsafe fn c_setenv`, `cwd() -> str.String or rw.IoErr`, `chdir`, `exit(code: i32) diverges`, `abort() diverges`.
  - Signal handling API per `spec/lib/os.md`.
  - `pub struct OsEntropy {}` + `satisfy rand.EntropySource(OsEntropy)`.
- **Rules & Theorems to document in `// TODO(M7-RULES):`:**
  - `REVISIT-M7-RULES`: `env_get` returns immutable `str(static)` from startup snapshot (`spec/bindings.md` §3.3); `exit`/`abort` marked `diverges` (Q149).
- **Done when:** `safec check compiler/std/os.sc` exits 0 with zero warnings.

#### `s62` — `compiler/std/fs.sc` (`spec/lib/fs.md`)
- **Imports:** `std/rw`, `std/str`, `std/vec`, `std/time`, `std/path`.
- **Extern `"C"` declarations:** `sc_fs_open`, `sc_fs_close`, `sc_fs_read`, `sc_fs_write`, `sc_fs_seek`, `sc_fs_flush`, `sc_fs_stat`, `sc_fs_mkdir`, `sc_fs_remove`, `sc_fs_rename`, `sc_fs_read_dir_*`, `sc_fs_canonicalize` from `spec/bindings.md` §3.
- **Implement:**
  - `pub struct File` (`Drop`, `satisfy rw.Reader(File)`, `satisfy rw.Writer(File)`), `OpenOpts`, `SeekFrom`, `Metadata`, `FileType`, `DirEntry`, `ReadDir` iterator (`Drop`).
  - Free functions: `open`, `create`, `stat`, `lstat`, `exists`, `mkdir`, `mkdir_all`, `remove_file`, `remove_dir`, `rename`, `copy`, `canonicalize`, `read_dir`.
- **Rules & Theorems to document in `// TODO(M7-RULES):`:**
  - `File` resource invariant: valid fd closed exactly once in `Drop`; `ReadDir` handle closed in `Drop`.
- **Done when:** `safec check compiler/std/fs.sc` exits 0 with zero warnings.

#### `s63` — `compiler/std/process.sc` (`spec/lib/process.md`)
- **Imports:** `std/rw`, `std/str`, `std/vec`, `std/map`, `std/time`.
- **Extern `"C"` declarations:** `sc_proc_spawn`, `sc_proc_wait`, `sc_proc_try_wait`, `sc_proc_kill`, `sc_proc_detach`, `sc_proc_pipe_*`, `sc_proc_shell` from `spec/bindings.md` §3.
- **Implement:**
  - `pub struct Command` (builder: `new`, `arg`, `args`, `env`, `cwd`, `stdin`, `stdout`, `stderr`, `spawn`, `output`, `status`).
  - `pub struct Child` (`Drop` detaches/cleans handle), `Stdio`, `ExitStatus`, `Output`, `ChildStdin`/`ChildStdout`/`ChildStderr` (`rw.Writer`/`rw.Reader`).
- **Rules & Theorems to document in `// TODO(M7-RULES):`:**
  - `Child` drop contract: dropping without `wait` calls `sc_proc_detach` (no handle leak).
- **Done when:** `safec check compiler/std/process.sc` exits 0 with zero warnings.

#### `s64` — `compiler/std/net.sc` (`spec/lib/net.md`)
- **Imports:** `std/rw`, `std/str`, `std/vec`, `std/fmt`, `std/num`, `std/time`, `std/error`.
- **Extern `"C"` declarations:** `sc_net_listen`, `sc_net_accept`, `sc_net_connect`, `sc_net_read`, `sc_net_write`, `sc_net_close`, `sc_net_udp_*`, `sc_net_resolve` from `spec/bindings.md` §3.
- **Implement:**
  - Pure Tier-1/2 address types: `Ipv4Addr`, `Ipv6Addr`, `IpAddr`, `SocketAddr`, `parse_ip`, `parse_socket_addr`, `fmt.Format`, `PartialEq`/`Eq`.
  - Binding-backed: `TcpListener` (`Drop`), `TcpStream` (`Drop`, `rw.Reader`, `rw.Writer`), `UdpSocket` (`Drop`), `resolve(host: str, port: u16) -> vec.Vec(SocketAddr) or rw.IoErr`.
- **Rules & Theorems to document in `// TODO(M7-RULES):`:**
  - `Ipv4Addr`/`Ipv6Addr` `parse` / `Format` round-trip (`by test(sample(256))`).
  - `TcpStream`/`TcpListener`/`UdpSocket` cancellation-point annotations for `scope timeout(...)`.
- **Done when:** `safec check compiler/std/net.sc` exits 0 with zero warnings.

#### `s65` — `compiler/std/cli.sc` (`spec/lib/cli.md`)
- **Imports:** `std/str`, `std/vec`, `std/map`, `std/rw`, `std/fmt`, `std/os`, `std/io`, `std/error`.
- **Implement:**
  - Pure parser: `Cmd`, `Flag`, `Opt`, `Arg`, `Matches`, `CliErr` (`error.Error`), `Cmd.parse(args: []str) -> Matches or CliErr`, `Cmd.write_help(w: ^dyn_mut(rw.Writer))`.
  - Binding-backed: `Cmd.parse_or_exit(self: &Cmd) -> Matches` (calls `os.args()`, writes to `io.stderr()`, calls `os.exit` on error — ensuring `parse` stays pure for freestanding/E214!).
- **Rules & Theorems to document in `// TODO(M7-RULES):`:**
  - `Cmd.parse` loop `decreases(args.len() - i)` (must advance index on every flag/option/positional).
- **Done when:** `safec check compiler/std/cli.sc` exits 0 with zero warnings.

#### `s66` — `compiler/std/log.sc` (`spec/lib/log.md`)
- **Imports:** `std/rw`, `std/fmt`, `std/str`, `std/time`, `std/sync`, `std/io`, `std/meta`.
- **Implement:**
  - `pub enum Level { Trace, Debug, Info, Warn, Error }` (`PartialOrd`/`Ord`, `fmt.Format`).
  - `pub struct Record`, `pub requirement Sink(S: type)`, `Logger` (with customizable `Sink`, plus default stderr sink using `io.stderr()` + `sync.Mutex`).
  - Logging macros `trace!`/functions (`log.info`, `log.warn`, `log.error`, etc. per `spec/lib/log.md`).
- **Rules & Theorems to document in `// TODO(M7-RULES):`:**
  - `Level` ordering laws (`Trace < Debug < Info < Warn < Error`, `by proof`).
- **Done when:** `safec check compiler/std/log.sc` exits 0 with zero warnings.

#### `s67` — `compiler/std/test.sc` (`spec/lib/test.md`)
- **Imports:** `std/fmt`, `std/rw`, `std/str`, `std/io`, `std/meta`.
- **Implement:**
  - `pub struct TestCtx` / failure recorder (recoverable failures, distinct from `std/assert` traps).
  - `expect`, `expect_msg`, `expect_eq`, `expect_ne`, `expect_ok`, `expect_err`, `expect_some`, `expect_none` (macros/functions per `spec/lib/test.md`).
  - Test runner reporting helpers (binding-backed stderr/stdout summary).
- **Rules & Theorems to document in `// TODO(M7-RULES):`:**
  - `REVISIT-M7-RULES: none` (test harness API; distinguish `expect*` from M7 `by test(D)` law testing).
- **Done when:** `safec check compiler/std/test.sc` exits 0 with zero warnings.

---

### Stage S7 — Dynamic Data (`dyn`, `json`) & Close-Out

#### `s71` — `compiler/std/dyn.sc` (`spec/lib/dyn.md`, `spec/dyn.md`)
- **Imports:** `std/error`, `std/fmt`, `std/str`, `std/vec`, `std/map`, `std/cell`.
- **Extern `"C"` declarations:** `sc_gc_alloc`, `sc_gc_init` (per `spec/bindings.md` §4).
- **Implement:**
  - `pub struct Dyn` (`Copy`, `Zeroable`, `ADF_GC_CARRYING` recognized by M3/M5), `DynList`, `DynMap`, `HostObj`, `DynErr` (`error.Error`).
  - `pub requirement IntoDyn(T: type)`, `pub requirement FromDyn(T: type)` + primitive/`String`/`Vec` satisfactions.
  - Constructors (`Dyn.null()`, `Dyn.from(...)`, `Dyn.str_copy(...)`, `Dyn.list()`, `Dyn.map()`), type-checked accessors (`is_null`, `as_bool`, `as_i64`, `as_f64`, `as_str`, `as_list`, `as_map`), `Index`/`IndexRef` (omitting `IndexMut` per `spec/dyn.md` §2).
- **Rules & Theorems to document in `// TODO(M7-RULES):`:**
  - Note per `spec/rules.md` §C.5: `Dyn` is GC-carrying & interior-mutable (`RefCell`-backed `DynList`/`DynMap`) and excluded from `by proof`.
  - Note `spec/proposals/dynamic-dialect-unification.md` (Q196 `str(static)` spill to `DynStr` above $2^{32}-1$).
- **Done when:** `safec check compiler/std/dyn.sc` exits 0 with zero warnings.

#### `s72` — `compiler/std/json.sc` (`spec/lib/json.md`)
- **Imports:** `std/dyn`, `std/rw`, `std/str`, `std/num`, `std/utf8`, `std/error`.
- **Implement:**
  - `pub struct JsonErr` (`line`, `col`, `kind`) + `satisfy error.Error(JsonErr)`.
  - `parse(s: str) -> dyn.Dyn or JsonErr` (recursive-descent parser with max nesting depth guard).
  - `stringify(v: dyn.Dyn) -> str.String` and `write_json(v: dyn.Dyn, w: ^dyn_mut(rw.Writer)) -> void or rw.IoErr` (compact and pretty).
  - `macro lit(...)` (if M2 macro support suffices; otherwise leave a documented `TODO(M10)` stub and log `SI-nnn`).
- **Rules & Theorems to document in `// TODO(M7-RULES):`:**
  - Nesting-depth bound `requires(depth <= MAX_DEPTH)` + `decreases(MAX_DEPTH - depth)` for parser recursion termination.
  - String escaping / unescaping round-trip (`by test(sample(128))`).
- **Done when:** `safec check compiler/std/json.sc` exits 0 with zero warnings.

#### `s73` — Close-Out, Smoke Import Matrix & Status Docs
- Run `sh compiler/tests/stdlib-check/check_all.sh` across all **36** `compiler/std/*.sc` files.
- Add a multi-module import smoke test (`compiler/tests/stdlib-check/ok_import_all.sc`) that imports all 36 modules together (catching any cross-module coherence E506 or symbol-name collisions).
- Update `compiler/docs/stdlib.md` with the full 38-module table (`checked-draft` for the 31 new modules, `shipped-v1` for the 5 v1 modules, `blocked-M7` for `induct`/`derive`) and log every compiler bug or spec ambiguity discovered in `compiler/docs/spec-issues.md`.
- **Done when:** `sh compiler/tests/stdlib-check/check_all.sh` and `make -C compiler test` are 100% green.

---

## 5. Risks & Guardrails

1. **M4/M5 edge-case bugs uncovered by real generic stdlib code:** If a specific method or `satisfy` triggers a genuine compiler bug in M4/M5, fix small bugs directly with a regression test; if a bug is large, isolate the workaround with a `// TODO(SI-nnn):` comment and record it in `compiler/docs/spec-issues.md` rather than silently changing the public API.
2. **Binding signature drift:** Every `extern "C"` declaration in Stages S4–S7 MUST match `spec/bindings.md` verbatim so M6/M8/M9 runtime archives link without ABI mismatch.
3. **Unverified `unsafe` internals:** Because this plan runs `safec check` only (no execution), all `unsafe` blocks in `vec`, `str`, `map`, `rc`, `arena`, `cell`, `atomic`, `sync`, and `dyn` remain **untested for runtime logic bugs** until M6/M8/M9/M10 runtime test suites run—hence the mandatory `STATUS: EARLY DRAFT` header on every file.
