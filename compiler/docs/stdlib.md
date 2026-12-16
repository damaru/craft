# Standard library status (`compiler/std`)

Status of the SafeC standard library against `spec/stdlib.md` (38 modules:
16 Tier 1, 18 Tier 2, 4 compile-time).  This table records what the compiler
ships today, what is only partially shipped, and what is blocked.

- **shipped** — the module of `spec/lib/<name>.md` is implemented in
  `compiler/std/<name>.sc` and exercised by `compiler/tests/stdlib/`.
- **partial** — part of the module ships; the deferred items and their
  blocker are named in the "Blocked by / deferred" column.
- **blocked** — no unit is added to `compiler/std` (no stubs, plan decision 5);
  the blocker that must land first is named.

Blocker keys (from the plan's §"Handoff — what blocks the rest"):

| Key | Blocker |
|---|---|
| H1 | Emitter/lowering gaps (M6 slice): generic function/struct lowering, inherent-method calls, `HK_REQCALL` operators, `?`, closures, struct patterns, user-`Iterator` `for`, `own`/`box`/`free`/`drop`/`unbox`, `gc.*`. |
| H2 | Prelude unblocks (M2/M4 defects): `index.sc` satisfactions, generic `PartialEq`/`PartialOrd` (`cmp.sc`), forwarding `Iterator`, `ints.sc`/`floats.sc` Q179 method tables (E201), `Hash` conflict between `core.sc` and `spec/lib/hash.md`. |
| H3 | M4c trait objects (`dyn_ref`/`dyn_mut`); for `std/fmt` also shortest-float formatting. |
| H4 | M5 ownership/drops + allocator/`box`/`gc` lowering. |
| H5 | M7 proofs/laws (and law checking in `Eq`/`Ord`/`Hash`, generated `derive_eq` proofs). |
| H6 | M8 bindings/runtime and target capabilities consumed by build (`sc_errno_*` aside, the binding families `sc_os_*`, `sc_fs_*`, `sc_net_*`, `sc_time_*`, `sc_proc_*`, `c_setjmp`, `c_stdio`, `c_time`, math binding, …). |
| H7 | M9 concurrency (thread-binding atomics, `SC_THREAD_PARALLEL`, `SC_HAS_CLOCK`, `SC_HAS_LOCK_FREE_ATOMIC64`). |
| H8 | M10 dyn/GC/test; `std/derive` also needs `-> decl` quotes and list splicing. |

## Module table

Every module of `spec/stdlib.md`:

| Module | State | Blocked by / deferred | Spec |
|---|---|---|---|
| `std/mem` | blocked | H1 (generic slice `copy`/`fill`/`zero` lowering) + H2 (prelude `index`/`AsSlice` satisfactions) | [spec/lib/mem.md](../../spec/lib/mem.md) |
| `std/atomic` | blocked | H7 (thread-binding atomics), H1 (generic `Atomic(T)` and methods) | [spec/lib/atomic.md](../../spec/lib/atomic.md) |
| `std/cell` | blocked | H1 (generic lowering, inherent methods) + H2 (`PartialEq`/`Index` prelude gaps) | [spec/lib/cell.md](../../spec/lib/cell.md) |
| `std/utf8` | blocked | H1 (generic `chars` iterator) + H2 (`PartialEq`/`Index` prelude gaps) | [spec/lib/utf8.md](../../spec/lib/utf8.md) |
| `std/error` | partial | Shipped: `Error` requirement, `Error(Cancelled)`, `Error(Errno)`, `Error(own(T))` satisfaction, `Errno`, `errno()`/`set_errno()`, `Errno.current`/`Errno.message`; `sc_errno_get`/`sc_errno_set` shim (SI-040, SI-041). Deferred: calling a `where Error(T)` generic function fails at build because generic function lowering is H1 (SI-042); errno numeric values are the Linux/macOS/BSD constants because no `c_errno` capability exists (SI-040). | [spec/lib/error.md](../../spec/lib/error.md) |
| `std/setjmp` | blocked | H6 (`c_setjmp` target capability and runtime lowering) | [spec/lib/setjmp.md](../../spec/lib/setjmp.md) |
| `std/slice` | blocked | H1 (generic `sort`/`sort_by`/`binary_search`/`find` lowering) + H2 (`PartialOrd`/`Index` prelude gaps) | [spec/lib/slice.md](../../spec/lib/slice.md) |
| `std/fmt` | blocked | H3 (trait objects; also shortest-float formatting), H1/H2 (generic lowering and prelude) | [spec/lib/fmt.md](../../spec/lib/fmt.md) |
| `std/rw` | blocked | H3 (trait objects `Reader`/`Writer`), H1 (generic lowering) | [spec/lib/rw.md](../../spec/lib/rw.md) |
| `std/time` | blocked | H6 (`sc_time_*` clocks, `c_time`), H1/H3 (formatting/parse through `std/fmt`) | [spec/lib/time.md](../../spec/lib/time.md) |
| `std/math` | blocked | H6 (math binding: `--math-binding`, default bundled fdlibm), H1/H2 (generic `min`/`max`/`clamp`) | [spec/lib/math.md](../../spec/lib/math.md) |
| `std/num` | blocked | H2 (`ints.sc`/`floats.sc` Q179 method tables, E201), H1 (generic lowering) | [spec/lib/num.md](../../spec/lib/num.md) |
| `std/hash` | blocked | H2 (`Hash` conflict between `core.sc` and `spec/lib/hash.md`; generic `PartialEq`), H1 (generic lowering) | [spec/lib/hash.md](../../spec/lib/hash.md) |
| `std/rand` | blocked | H1 (generic lowering), H6 (`EntropySource` reads `std/os` `OsEntropy`) | [spec/lib/rand.md](../../spec/lib/rand.md) |
| `std/assert` | partial | Shipped (p22): `assert`, `assert_msg`, `debug_assert`, `debug_assert_msg` as `comptime fn` macros over the prelude `trap`, guarded by `DEBUG_ASSERTIONS = target.DEBUG` (Q151, Q153). Deferred until `std/fmt`: `assert_eq`, `assert_ne`, `debug_assert_eq`, `debug_assert_ne` (the `fail_eq`/`fail_ne` helpers need `SliceWriter` over `std/rw` and `Format(T)`, H3). | [spec/lib/assert.md](../../spec/lib/assert.md) |
| `std/encoding` | shipped | — (p13; hex, Base64, percent, fixed-width LE/BE, `EncodingErr` satisfying `error.Error`) | [spec/lib/encoding.md](../../spec/lib/encoding.md) |
| `std/str` | blocked | H4 (allocator/`Drop` for `String`/`CString`), H1 (generic/inherent-method lowering), H2 (prelude `Index`/`PartialEq`) | [spec/lib/str.md](../../spec/lib/str.md) |
| `std/vec` | blocked | H4 (allocator/`Drop`), H1 (generic lowering), H2 (prelude `Index`/`PartialEq`) | [spec/lib/vec.md](../../spec/lib/vec.md) |
| `std/map` | blocked | H4 (allocator/`Drop`), H1 (generic lowering), H2 (`Hash`/`PartialEq`) | [spec/lib/map.md](../../spec/lib/map.md) |
| `std/errobj` | blocked | H4 (owned `ErrObj`, `Drop`, allocator), H1 (generic lowering) | [spec/lib/errobj.md](../../spec/lib/errobj.md) |
| `std/rc` | blocked | H4 (ownership/drops and allocator), H7 (`Atomic(usize)` counts in `Arc`) | [spec/lib/rc.md](../../spec/lib/rc.md) |
| `std/arena` | blocked | H4 (ownership/drops, allocator lowering) | [spec/lib/arena.md](../../spec/lib/arena.md) |
| `std/dyn` | blocked | H8 (M10 dyn/GC; `Dyn`, `HostObj` needs `gc`) | [spec/lib/dyn.md](../../spec/lib/dyn.md) |
| `std/json` | blocked | H8 (M10 dyn/GC for `Dyn` serialisation), H1/H4 (generic/allocator lowering) | [spec/lib/json.md](../../spec/lib/json.md) |
| `std/io` | blocked | H6 (OS binding and `c_stdio`), H3 (trait objects), H1 (generic lowering) | [spec/lib/io.md](../../spec/lib/io.md) |
| `std/sync` | blocked | H7 (M9 concurrency/thread binding), H1 (generic lowering) | [spec/lib/sync.md](../../spec/lib/sync.md) |
| `std/test` | blocked | H8 (M10 runner/GC), H6 (report streams), H3 (comparison/fmt helpers) | [spec/lib/test.md](../../spec/lib/test.md) |
| `std/fs` | blocked | H6 (`sc_fs_*` binding; `HAS_FS*` capabilities) | [spec/lib/fs.md](../../spec/lib/fs.md) |
| `std/path` | blocked | H4 (allocator/String), H1 (textual helpers lower only with generic support) | [spec/lib/path.md](../../spec/lib/path.md) |
| `std/os` | blocked | H6 (`sc_os_*` binding, `SC_HAS_*` capabilities), H3/H1 (formatting of errors) | [spec/lib/os.md](../../spec/lib/os.md) |
| `std/process` | blocked | H6 (`sc_proc_*` binding) | [spec/lib/process.md](../../spec/lib/process.md) |
| `std/net` | blocked | H6 (`sc_net_*` binding) | [spec/lib/net.md](../../spec/lib/net.md) |
| `std/cli` | blocked | H6 (`parse_or_exit` binding), H4/H1 (allocator/String) | [spec/lib/cli.md](../../spec/lib/cli.md) |
| `std/log` | blocked | H6 (stderr default sink), H3 (trait objects) | [spec/lib/log.md](../../spec/lib/log.md) |
| `std/induct` | blocked | H5 (M7 proofs/laws) | [spec/lib/induct.md](../../spec/lib/induct.md) |
| `std/meta` | partial | Shipped (p21, ISS-696): all type/structure queries (`kind_of`, `type_name`, `offset_of`, `fields_of`, `variants_of`, `underlying_of`, `params_of`, `uses_param`), `static_assert`/`assert`, `column`/`text_of`/`Location` at the call site, `concat`/`to_text`/`to_hex`/`bytes`/`from_bytes`/`ident` (Q168, ISS-658), token inspection (`token_kind`, `children`, `ident_text`, `literal_text`, `Cat`/`category`/`fits`/`cat_name`), `type_of`, `try_eval`/`last_error`, `parse`/`eval`/`eval_text`. Deferred: `embed`/`embed_str` build lowering (static byte-array/aggregate initialiser and `Drop` lowering, H1/H4); `-> decl` item quotes (need M2e quote/`decl` result lowering); `type_of(e) == T` in expression position (`E605`, bind via `const U: type` first); compile-time `str` indexing/slicing (ISS-658 part 2). | [spec/lib/meta.md](../../spec/lib/meta.md) |
| `std/derive` | blocked | H5 (generated `Eq` laws), H8 (`-> decl` quotes and list splicing, `derive_dyn` needs M10 dyn) | [spec/lib/derive.md](../../spec/lib/derive.md) |
| `std/target` | shipped | Intrinsic `pub const` items over `TargetCfg`/`target_const` (p20, SI-044): `Arch`/`Os`/`Endian`, `ARCH`, `OS`, `ENDIAN`, `PTR_BITS`, `USIZE_BITS`, `HAS_GC`, `HAS_THREADS`, `HAS_CLOCK`, `HAS_LOCK_FREE_ATOMIC64`, `HOSTED`, `DEBUG`, `HAS_C_*`, and the OS-binding `HAS_*` capabilities; work in `when`, array lengths, `const` initialisers, CT functions and patterns, and fold at run time. Caveat: the driver wires `--ptr-bits`, `--release` and `--freestanding` into `TargetCfg`; `--target=<preset|file>`, `--endian`, `--usize-bits` and the binding options are parsed but not yet applied (SI-044). | [spec/lib/target.md](../../spec/lib/target.md) |

## Notes

- `compiler/std` currently contains `error.sc`, `encoding.sc`, `meta.sc`,
  `target.sc` and `assert.sc`. The other 33 modules have no unit (plan
  decision 5: no stubs).
- Resolution: `include(std/<name>.sc)` finds the toolchain `compiler/std`
  without `-I`; a relative or `-I` copy still wins. Units under `std/` keep
  the compiler-provided marking (intrinsics and E214 exemptions).
- A std unit with run-time definitions (`std/error`, `std/encoding`) is
  emitted as its own C translation unit and linked; `std/meta`, `std/target`
  and `std/assert` are compile-time only and emit no runtime code.
- Tests live in `compiler/tests/stdlib/` (`sh compiler/tests/run.sh stdlib`);
  the per-module vectors are `ok_std_error.sh`, `ok_std_user_error.sh`,
  `ok_std_encoding_{base64,hex,int,percent}.sh`, `ok_std_meta.sh`,
  `ok_std_meta_macro.sh` and `ok_std_assert.sh`.
- Per-item checklists against each shipped spec (what is present, what is
  deferred, why) are in '## Review checklist (p31, ISS-700)' below.
## Review checklist (p31, ISS-700)

Item-by-item comparison of each shipped unit in `compiler/std` against its
`spec/lib/<m>.md` API section. State: **present** (exact signature matches
spec), **present, differs** (signature or behaviour differs; reason given),
**deferred** (named blocker). Behavioural rules of `spec/lib/encoding.md`
(no partial output, strictness, overflow handling) are checked against the
unit's implementation, not only its declarations. Compiler-chosen points are
recorded as `SI-nnn` in `compiler/docs/spec-issues.md`.

Counts below are public items (types, constants, functions, macros and
documented behavioural rules) of the spec's API section.

### `std/error` (`compiler/std/error.sc` vs `spec/lib/error.md`)

Verdict: shipped (12 present, 0 differs, 1 deferred): all API items present;
the one deferred item is a build-path limitation, not a missing declaration.

| item | state | note |
|---|---|---|
| `pub requirement Error(T: type) { fn message(...) -> str(a) }` | present | exact signature (`error.sc:16-18`) |
| `pub struct Errno { pub code: c_int }` | present | `error.sc:20-22` |
| `Errno`: `Copy`/`Zeroable`/`Send`/`Sync`, no drop | present | language-level derives; not written in the unit |
| `satisfy Error(Cancelled)` | present | `error.sc:72`; message `"cancelled"` |
| `satisfy Error(Errno)` | present | `error.sc:74`; `Errno.message` |
| `satisfy(T: type) Error(own(T)) where Error(T)` | present | `error.sc:82`; forwards to pointee |
| `pub fn errno() -> c_int` | present | `error.sc:34`; calls `sc_errno_get` |
| `pub fn set_errno(v: c_int)` (spec `;`, code `-> void`) | present | `error.sc:40`; calls `sc_errno_set` |
| `pub fn Errno.current() -> Errno` | present | `error.sc:46` |
| `pub fn Errno.message(a, self) -> str(a)` | present | `error.sc:50`; five static strings (see note) |
| `Errno.message` strings (`"no error"`, `"domain error"`, `"result out of range"`, `"illegal byte sequence"`, `"system error"`) | present | spec lists five (three C99 codes + fallback + zero); plan wording "four" is loose |
| C99 errno numeric values (`EDOM`/`ERANGE`/`EILSEQ` = 33/34/84) | present, differs | hardcoded Linux/macOS/BSD values; no `c_errno` capability (`SI-040`) |
| Freestanding availability | present | no allocator, no `std/str` |
| Calling a `where Error(T)` generic function at build | deferred | H1 generic-function lowering (`SI-042`) |

### `std/encoding` (`compiler/std/encoding.sc` vs `spec/lib/encoding.md`)

Verdict: shipped (49 present, 0 differs, 1 deferred): full API surface present
and exercised; the one deferred item is out of scope per the spec's own
`L-encoding-6`.

| item | state | note |
|---|---|---|
| `pub enum EncodingErr` (6 variants) | present | `encoding.sc:15-22` |
| `pub struct Base64Cfg { url_safe, pad }` | present | `encoding.sc:24-27` |
| `pub enum PercentSet` (4 variants) | present | `encoding.sc:29-34` |
| `BASE64_STD` / `BASE64_URL` / `BASE64_URL_NOPAD` | present | `encoding.sc:36-38` |
| `satisfy error.Error(EncodingErr)` | present | `encoding.sc:53` |
| `hex_encoded_len`, `hex_decoded_len` | present | `encoding.sc:92-102` |
| `hex_encode`, `hex_decode` | present | `encoding.sc:104-149` |
| `hex_digit` | present | `encoding.sc:82-88` |
| `hex_encode_str` | present | `encoding.sc:151-156` (L-encoding-4) |
| `base64_encoded_len`, `base64_decoded_max_len` | present | `encoding.sc:210-244` |
| `base64_encode`, `base64_decode` | present | `encoding.sc:246-415` |
| `base64_encode_str` | present | `encoding.sc:417-422` |
| `percent_encoded_len`, `percent_encode`, `percent_decode` | present | `encoding.sc:469-574` |
| `percent_encode_str` | present | `encoding.sc:576-581` |
| `u16/u32/u64_to_le`, `_to_be`, `_from_le`, `_from_be` (12) | present | `encoding.sc:585-667` |
| `get_u16/u32/u64_le/be` (6) | present | `encoding.sc:669-732` |
| `put_u16/u32/u64_le/be` (6) | present | `encoding.sc:734-802` |
| `bswap16`, `bswap32`, `bswap64` | present | `encoding.sc:804-818` |
| Destination untouched on error (validation before write) | present | all encoders/decoders/`put_*` |
| Strict Base64 (length, padding, canonical bits, capacity order) | present | `encoding.sc:293-387` |
| Percent `Form` space -> `+`, upper-case hex escapes | present | `encoding.sc:443-445,513-515` |
| `Base64Cfg` zero = standard alphabet, no padding | present | zero value of the struct |
| `EncodingErr` zero = `OutOfSpace` | present | first variant |
| Varint, byte cursors, Base32, streaming encoders | deferred | spec `L-encoding-6` (out of scope for v1) |

### `std/target` (`compiler/std/target.sc` vs `spec/lib/target.md`)

Verdict: shipped (35 present, 1 differs, 2 deferred): full constant surface
present; the differs/deferred items are driver-side application of options,
not missing declarations (`SI-044`).

| item | state | note |
|---|---|---|
| `Arch`/`Os`/`Endian` enums (variants) | present | `target.sc:10-12` |
| `ARCH`, `OS`, `ENDIAN` | present | `target.sc:14-16` |
| `PTR_BITS`, `USIZE_BITS` | present | `target.sc:17-18` |
| `HAS_GC`, `HAS_THREADS`, `HAS_CLOCK`, `HAS_LOCK_FREE_ATOMIC64` | present | `target.sc:19-22` |
| `HOSTED`, `DEBUG` | present | `target.sc:23-24` |
| `HAS_C_SETJMP`, `HAS_C_STDIO`, `HAS_C_STDLIB`, `HAS_C_TIME`, `HAS_C_MEM` | present | `target.sc:25-29` |
| `HAS_ARGS`, `HAS_ENV_READ`, `HAS_ENV`, `HAS_CWD`, `HAS_SIGNALS`, `HAS_SIGNALS_POSIX`, `HAS_ENTROPY`, `HAS_FS_STDC`, `HAS_FS`, `HAS_SYMLINK`, `HAS_PROCESS`, `HAS_SHELL`, `HAS_CLOCK_MONO`, `HAS_CLOCK_WALL`, `HAS_LOCAL_TZ`, `HAS_NET` | present | `target.sc:33-48` |
| No functions (constants only) | present | matches spec §5 |
| Work in `when`, array lengths, `const`, CT, patterns | present | `SI-044` |
| Driver applies `--ptr-bits`, `--release`, `--freestanding` | present | `SI-044` |
| Driver applies `--target`, `--endian`, `--usize-bits`, binding options | deferred | parsed but not copied into `TargetCfg` (`SI-044`) |
| `HAS_GC`/`HAS_THREADS` runtime truth from M9 | deferred | H7 (no thread-binding atomics yet) |

### `std/meta` (`compiler/std/meta.sc` vs `spec/lib/meta.md`)

Verdict: partial (39 present, 0 differs, 9 deferred): the full declaration
surface is present and `safec check`-clean; the deferred items are build-time
lowering and interpreter gaps recorded in `SI-045` and `compiler/docs/macros.md` §7.3.

| item | state | note |
|---|---|---|
| `TypeKind`, `ParamKind`, `TokenKind`, `Cat` enums | present | `meta.sc:10-38` |
| `Field`, `Variant`, `Param`, `Location` structs | present | `meta.sc:40-43` |
| `kind_of`, `type_name`, `offset_of` | present | `meta.sc:45-47`; `offset_of` registered (`SI-045`) |
| `fields_of`, `variants_of`, `underlying_of`, `params_of`, `uses_param` | present | `meta.sc:48-52` |
| `static_assert`, `assert` | present | `meta.sc:92-95` |
| `column`, `text_of` | present | `meta.sc:90-91` |
| `concat`, `to_text`, `to_hex`, `bytes`, `from_bytes`, `ident` | present | `meta.sc:53,101-105` |
| `token_kind`, `children`, `ident_text`, `literal_text` | present | `meta.sc:54-57` |
| `category`, `fits`, `cat_name` | present | `meta.sc:63-65` |
| `type_of` | present | `meta.sc:75` |
| `try_eval`, `last_error` | present | `meta.sc:87-88` |
| `parse`, `eval`, `eval_text` | present | `meta.sc:121-124` |
| `embed`, `embed_str` | present (declaration) | `meta.sc:126-127`; build lowering deferred (`SI-045`, macros.md) |
| `-> decl` item quotes | deferred | macros.md §7.3 (`E605`) |
| `...expr` rest parameters with 3+ elements | deferred | macros.md §7.3 (sanitizer crash) |
| Local declared in a quote used by a later spliced statement | deferred | macros.md §7.3 (silent drop) |
| `const $name` / `struct $name` / `type $name` in a quote | deferred | macros.md §7.3 (`E605`) |
| `for x in <token slice>` in a `comptime fn` body | deferred | macros.md §7.3 (body never runs) |
| `const` binding inside a loop body | deferred | macros.md §7.3 (`E511`) |
| `file()` / `line()` / `meta.column()` lowering in emitted code | deferred | macros.md §7.3 (`sc_F4line()`) |
| `meta.type_of(e) == T` in expression position | deferred | bind via `const U: type` first (macros.md) |
| Compile-time `str` indexing/slicing | deferred | `ISS-658` part 2 |

### `std/assert` (`compiler/std/assert.sc` vs `spec/lib/assert.md`)

Verdict: partial (5 present, 0 differs, 4 deferred): trap subset shipped;
equality macros and their `fail_eq`/`fail_ne` helpers deferred to `std/fmt`/`std/rw`.

| item | state | note |
|---|---|---|
| `pub const DEBUG_ASSERTIONS: bool = target.DEBUG` | present | `assert.sc:22` |
| `pub comptime fn assert(cond: expr) -> stmt` | present | `assert.sc:24-29` |
| `pub comptime fn assert_msg(cond: expr, msg: expr) -> stmt` | present | `assert.sc:32-38` |
| `pub comptime fn debug_assert(cond: expr) -> stmt` | present | `assert.sc:40-48` |
| `pub comptime fn debug_assert_msg(cond: expr, msg: expr) -> stmt` | present | `assert.sc:50-57` |
| debug macros guarded by `DEBUG_ASSERTIONS` | present | condition still parsed/checked in release |
| `assert_eq`, `assert_ne`, `debug_assert_eq`, `debug_assert_ne` | deferred | need `std/fmt` `Format(T)` and `std/rw` `SliceWriter` (H3) |
| `fail_eq`, `fail_ne` helpers | deferred | with the equality macros |

Corrections made to `compiler/docs/stdlib.md` during this review:
- Updated the trailing note that pointed at p31 as a future task to point at
  this section.
- No changes to module-table state rows were needed: each shipped/partial
  claim matches the implementation; the per-item detail above is the new
  content.

Findings (defects): none new. All gaps are either recorded compiler blockers
(H1-H8), recorded spec issues (SI-040..SI-047), or out-of-scope spec items
(L-encoding-6). No wrong signature versus spec was found.
