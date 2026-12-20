# SafeC Standard Library (`libsafec` / `std/*`) — Module Catalogue

Date: 2026-12-05. Status: **draft catalogue**, aligned with `spec/modules-and-tooling.md` §2, `spec/language.md` §0.3, `spec/memory.md`, `spec/errors.md`, `spec/concurrency.md`, and `spec/dyn.md`.

Related: `spec/modules-and-tooling.md` (§2 core modules), `spec/memory.md`, `spec/errors.md`, `spec/concurrency.md`, `spec/bindings.md` (C contracts of the libsafec bindings, Q176), `spec/dyn.md`.

**Module specifications:** every module below has an API specification in `spec/lib/<module>.md` (the **Spec** column links it); the conventions, file layout and normativity rules are in `spec/lib/README.md`, and the decisions that need the user (language-document conflicts, cross-module and tier questions, per-module API choices) are consolidated in `spec/lib/OPEN-QUESTIONS.md`. This file stays the index: tiers, status and exclusions. The "Key contents" column summarises the module files; where they differ the module file governs.

---

## 1. Portability tiers and prelude boundary

- **Prelude builtins (no import required):** ownership primitives (`swap`, `replace`, `take`, `unbox`, `drop`, `free`), allocators (`box`, `box_zeroed`, `try_box`, `try_box_zeroed`, `gc.new`, `gc.zeroed`, `gc.try_new`, `gc.from_box`), `Option(T)`, `Result(T, E)`, `Copy`/`Zeroable`/`Drop`/`Send`/`Sync`/`PartialEq`/`Eq`/`PartialOrd`/`Ord` (their operations take `ref` operands, Q140)/`Index*`/`AsSlice`/`AsSliceMut`/`AsStr` (Q139)/`Deref`/`DerefMut` (Q155)/`ErrFrom`, `trap`/`unreachable`, and the structured-concurrency names: the prelude type `Task(s, R)` with its methods `t.join()` and `t.cancel()`, `Cancelled`, and the bare functions `sleep` and `checkpoint` (Q142).
- **Tier 1 (no allocator):** the module's SafeC code needs no allocator; usable in embedded and kernel targets. The thread binding's atomics are plain libsafec C (a binding without native atomics implements `sc_atomicN_*` with a lock, and under `single` they are plain loads and stores), so `std/atomic` is Tier 1 and always available; using it links the thread binding (Q170).
- **Tier 2 (allocator):** the module allocates (`libsafec` allocator or GC binding).
- **There is no Tier 3 (Q171, amends Q158).** A tier measures only the SafeC-level needs of a module (no allocator, or an allocator); every module has exactly one tier. Whether a function reaches the operating system is a separate property, **binding-backed**: an item that transitively calls a libsafec binding family (`sc_os_*`, `sc_fs_*`, `sc_net_*`, `sc_time_*`, `sc_proc_*`) or that needs a target C-library capability (`c_setjmp`, `c_stdio`, ..., Q172) is marked so in the catalogue below and in its module file, and does not change its module's tier. Importing a module is never an error; **using** a binding-backed item whose binding or capability is not selected is E214 at the use. The C interfaces of the bindings (thread, OS, GC, math, platform hooks) and the capability table are specified once in `spec/bindings.md` (Q176, Q171, Q172); module files cite it instead of restating them.

Modules marked **Specified** are already anchored in `spec/*.md`; modules marked **Candidate** extend coverage to the C99/C11 standard library and common systems/scripting utilities. The tier of this catalogue is the user's decision; the module files record where their dependencies disagree with it (`spec/lib/OPEN-QUESTIONS.md` B) without changing it.

---

## 2. Tier 1 — Freestanding & Core Support

| Module | Spec | Status | Replaces (C stdlib) | Key contents |
|---|---|---|---|---|
| `std/mem` | [mem](lib/mem.md) | Candidate | `<string.h>` (`memcpy`/`memset`) | `AllocErr` (`{ size: usize }`, Q170), slice `copy`/`copy_within`/`fill`/`zero` |
| `std/atomic` | [atomic](lib/atomic.md) | Specified (`concurrency.md` §5.3) | `<stdatomic.h>` | `Atomic(T)` (with `fetch_min`/`fetch_max`), `Ordering`, `fence(ord)`, `is_lock_free()` (moved from `std/sync`, Q170; Q182) |
| `std/cell` | [cell](lib/cell.md) | Specified (`memory.md` §2b) | — | `Cell(T)`, `RefCell(T)`, guards `Ref(a, T)` / `RefMut(a, T)`, `BorrowErr` |
| `std/utf8` | [utf8](lib/utf8.md) | Specified (`memory.md` §4) | `<wchar.h>`, `<uchar.h>` | `validate` (checked; the unchecked view is the prelude `str.from_bytes`, B18), `is_valid`, `decode`, `encode`, `chars(s)` iterator (substitution of maximal subparts) |
| `std/error` | [error](lib/error.md) | Specified (`errors.md` §3) | `<errno.h>` | `Error` requirement (no imports beyond the prelude), `Errno`/`errno` mapping; `ErrObj` moved to `std/errobj` (Q169) |
| `std/setjmp` | [setjmp](lib/setjmp.md) | Specified (`errors.md` §5) | `<setjmp.h>` | `JmpBuf`, `setjmp` intrinsic, `longjmp` (all `unsafe`; need the target capability `c_setjmp`, E214 at the use without it, Q172) |
| `std/slice` | [slice](lib/slice.md) | Candidate | `<stdlib.h>` (`qsort`, `bsearch`) | Generic `sort`, `sort_by`, `binary_search`, `reverse`, `find` over `[]T`/`^[]T` |
| `std/fmt` | [fmt](lib/fmt.md) | Candidate | `<stdio.h>` (`snprintf`) | Type-safe `Format` requirement, `Formatter`, formatting into any `Writer` (`std/rw`; `FmtSink` dropped, Q171), buffer formatting without `printf` format UB |
| `std/rw` | [rw](lib/rw.md) | Candidate | `<stdio.h>` (stream abstraction only) | `Reader`, `Writer`, `IoErr`/`IoErrKind` (the one error type of all I/O modules; status-code mapping `IoErr.from_status`), `SliceReader`, `SliceWriter` (was `fmt.SliceSink`), `read_exact`, `write_all`, `write_str`, `copy_all` (moved from `std/io`, Q171) |
| `std/time` | [time](lib/time.md) | Candidate | `<time.h>` | `Duration`, `DateTime`, RFC-3339 formatting into a `Writer` and parsing, the `Duration` to `u64` milliseconds conversions used by every timeout; binding-backed: `Instant.now`, `SystemTime.now` (`sc_time_*`), `cpu_time` (`c_time`) (Q171, Q172) |
| `std/math` | [math](lib/math.md) | Candidate | `<math.h>`, `<float.h>` | `sin`/`cos`/`tan`/`sqrt`/`pow`/`exp`/`log`/`floor`/`ceil`, generic `min`/`max`/`clamp`, `is_nan`/`is_inf` (the float-to-integer conversions moved to `std/num`, Q179); transcendental functions through the math binding, default bundled CORE-MATH (`--math-binding=core-math|system`, Q172) |
| `std/num` | [num](lib/num.md) | Candidate | `<stdlib.h>` (`atoi`, `strtol`, `strtod`), `<stdint.h>` limits | the prelude integer methods (checked/saturating/wrapping arithmetic, `abs_diff`, `isqrt`, `pow`, bit counting, byte order, `min_value()`/`max_value()`, `checked_from`; `spec/language.md` §13.1, Q179), `parse_int`/`parse_int_radix`, correctly rounded locale-free `parse_f64`/`parse_f32`, `ParseErr`, `try_float_to_int`/`sat_float_to_int` |
| `std/hash` | [hash](lib/hash.md) | Candidate | — | streaming `Hash` requirement (declared here, imported by `std/map`; Q156, Q175), `StrKey` (Q163), `Hasher` with keying (Q175), `ByteLog`, FNV-1a, SipHash, SHA-256 |
| `std/rand` | [rand](lib/rand.md) | Candidate | `<stdlib.h>` (`rand`/`srand`) | Deterministic PRNG (SplitMix64/PCG), `EntropySource` (the OS source is `std/os` `OsEntropy`) |
| `std/assert` | [assert](lib/assert.md) | Candidate | `<assert.h>` | `assert`, `assert_msg`, `assert_eq`, `assert_ne`, `debug_assert*` (runtime traps, distinct from `law`/`requires`; `unreachable` and `trap` stay prelude) |
| `std/encoding` | [encoding](lib/encoding.md) | Candidate | — | Hex, Base64, URL percent-encoding, binary little/big-endian integer encode/decode |

---

## 3. Tier 2 — Collections, Strings, and Dynamic Data

| Module | Spec | Status | Replaces (C stdlib) | Key contents |
|---|---|---|---|---|
| `std/str` | [str](lib/str.md) | Specified (`memory.md` §4a) | `<string.h>`, `<ctype.h>` | `String`, `CString`, `CStr(a)`, plus candidate slice helpers (`split`, `trim_ascii`, `find`, `starts_with`, ASCII classification; B18), `String.format`, `Writer(String)` (Q171), `Format(String)`, `Hash(String)`/`StrKey(String)` (Q156, Q163) |
| `std/vec` | [vec](lib/vec.md) | Specified (`modules-and-tooling.md` §2) | — | `Vec(T)` growable array (`Index*`, `IntoIter`), `Writer(Vec(u8))` (Q171) |
| `std/map` | [map](lib/map.md) | Specified (`modules-and-tooling.md` §2) | — | `Map(K, V)` hashtable (`Index*`, `IntoIter`), plus candidate `Set(K)` |
| `std/errobj` | [errobj](lib/errobj.md) | Specified (`errors.md` §3) | — | `ErrObj` owned error object with cause chain, `ErrFrom(own(ErrObj), F) where Error(F)`, `errobj.here` (split from `std/error`, Q169) |
| `std/rc` | [rc](lib/rc.md) | Specified (`memory.md` §2) | — | `Rc(T)`, `Arc(T)` (two-count layout, `Atomic(usize)` count), `Weak(T)`, `ArcWeak(T)` (Q170, Q180) |
| `std/arena` | [arena](lib/arena.md) | Specified (`memory.md` §1) | — | `Arena` bump allocator (split from `std/mem`, Q170) |
| `std/dyn` | [dyn](lib/dyn.md) | Specified (`dyn.md`) | — | `Dyn`, `DynList`, `DynMap`, `HostObj` (GC-backed), `IntoDyn`, `FromDyn`, `DynErr` (Q177) |
| `std/json` | [json](lib/json.md) | Specified (`dyn.md`) | — | `json.parse`, `json.stringify`, `json.lit` compile-time literal macro (a `comptime fn`) |

---

## 4. Tier 2 (continued) — Modules with binding-backed items: OS, I/O, Concurrency, and Tooling

Every module below is Tier 2 (it allocates; Q171). **Binding-backed** items (named in the Key contents column) transitively call a libsafec binding family or need a target C-library capability; importing a module is never E214, and a use of such an item whose binding or capability is not selected is E214 at the use. Per-function capability summaries are recorded in the module interface (`spec/modules-and-tooling.md` §5). `std/time` (Tier 1) is in §2.

| Module | Spec | Status | Replaces (C stdlib / POSIX) | Key contents |
|---|---|---|---|---|
| `std/io` | [io](lib/io.md) | Specified (`modules-and-tooling.md` §2) | `<stdio.h>` | `BufReader`/`BufWriter`; binding-backed: `read_file`, `write_file`, `append_file`, `Stdin`/`Stdout`/`Stderr`, variadic `print`/`println`/`eprint`/`eprintln` macros (Q167; OS family and `c_stdio`). `IoErr`, `Reader`, `Writer` are in `std/rw` (Q171) |
| `std/sync` | [sync](lib/sync.md) | Specified (`concurrency.md` §5) | `<threads.h>` | `Mutex(T)` (`lock`, `try_lock`, `lock_nc`), `RwLock(T)` (writer preference), `Condvar` (Q182), `Channel(T)`; imports `std/atomic` (Q170); the thread binding always exists (`single` fallback), so nothing is E214 |
| `std/test` | [test](lib/test.md) | Specified (`modules-and-tooling.md` §2) | — | `expect*` assertions (recoverable failures; `std/assert` is the trapping counterpart) and the test runner for `test "name" { ... }` items; binding-backed: the report to the standard streams |
| `std/fs` | [fs](lib/fs.md) | Candidate | `<stdio.h>` (`fopen`/`remove`/`rename`) | `File` (`Drop`), `stat`, `read_dir`, `mkdir`, `remove`, `rename`, `canonicalize`, `exists` (all binding-backed: `sc_fs_*`) |
| `std/path` | [path](lib/path.md) | Candidate | — | `join`, `dirname`, `basename`, `extension`, `normalize` (Tier 2; textual only, no binding-backed item; filesystem-touching items are `std/fs`'s, Q171) |
| `std/os` | [os](lib/os.md) | Candidate | `<stdlib.h>` (`getenv`/`exit`), `<signal.h>` | `args`, `env`, `cwd`, `exit`, signal handling, `OsEntropy`; the OS binding contract (`SC_HAS_*` capabilities) shared by `std/fs`, `std/process`, `std/net`, `std/time` is `spec/bindings.md` §3 (Q176) |
| `std/process` | [process](lib/process.md) | Candidate | `<stdlib.h>` (`system`) | `Command`, child process spawn, stdio pipes, wait/kill (binding-backed: `sc_proc_*`) |
| `std/net` | [net](lib/net.md) | Candidate | POSIX sockets | `IpAddr` and address parsing; binding-backed: `TcpListener`, `TcpStream`, `UdpSocket`, `resolve` (cancellation-aware in `scope`) |
| `std/poll` | [poll](lib/poll.md) | Candidate | `poll(2)`/`WSAPoll`/`epoll`/`kqueue` | Readiness multiplexing: `Poller`, `PollEvent`, `PollFd`, `Interest`, `PollErr`; binding-backed: `sc_poll_wait` (`spec/bindings.md` §3.8), with `Poller.wait` timeout/deadline support and the preserved flat `wait` |
| `std/cli` | [cli](lib/cli.md) | Candidate | POSIX `getopt` | Command-line flag, option, and subcommand parser; binding-backed: `parse_or_exit` |
| `std/log` | [log](lib/log.md) | Candidate | — | Levelled, structured logging sink; binding-backed: the stderr default sink |

---

## 5. Compile-Time & Proof Libraries (`comptime fn`, Tier 1 — zero runtime cost)

These modules run only during Step 3 (compile-time expansion) or Step 7 (proof checking) and emit no runtime library code:

| Module | Spec | Status | Key contents |
|---|---|---|---|
| `std/induct` | [induct](lib/induct.md) | Specified (`rules.md` §I.2) | Library proof patterns: `sym`, `trans`, `cong`, `rewrite_at`, the conjunction lemmas `and_intro`, `and_elim_l`, `and_elim_r` (Q178), and induction principles over unsigned integers, slices, and tagged unions |
| `std/meta` | [meta](lib/meta.md) | Candidate | Compile-time reflection & syntax helpers: `kind_of(T)`, `type_name(T)`, `offset_of(T, field)`, `fields_of(T)`, `variants_of(T)`, `params_of(T)`, `uses_param(T, P)` (Q178), `static_assert(cond, msg)`, `text_of(e)`, `column()`, `Location`, `embed(path)`/`embed_str(path)`, compile-time strings (`concat`, `to_text`, `to_hex`, `bytes`, `from_bytes`, `ident`, Q168), token inspection (`token_kind`, `children`, `ident_text`, `literal_text`, `TokenKind`, Q168) (`sizeof`/`alignof` are language forms, `spec/language.md` §7.1, Q146) |
| `std/derive` | [derive](lib/derive.md) | Candidate | `comptime fn` code-generation macros built on `std/meta` for deriving `Eq` (`derive_eq`, `derive_partial_eq`), `Ord` (`derive_ord`, Q152), `Hash`, `Format`, and `Dyn` conversions (JSON is `derive_dyn` plus `std/json`, Q177); the `Eq` laws of qualifying types are generated proofs (Q178) |
| `std/target` | [target](lib/target.md) | Candidate | Compile-time target constants (`ARCH`, `OS`, `ENDIAN`, `PTR_BITS`, `USIZE_BITS`, `HAS_GC`, `HAS_THREADS`, `HAS_CLOCK` (Q142), `HAS_LOCK_FREE_ATOMIC64` (information only, Q170), `HAS_C_SETJMP`, `HAS_C_STDIO`, `HAS_C_STDLIB`, `HAS_C_TIME`, `HAS_C_MEM` (C-library capabilities, Q172), `HOSTED`, `DEBUG`, and the OS-binding capabilities `HAS_ARGS` ... `HAS_NET`) for `when (...)` conditional compilation |

### `embed(path)` (`std/meta`, G6)
- `embed("rel/path.bin")` reads a file at compile time and returns a compile-time constant `[N]u8` (where `N` is the file's byte length; `embed_str("...")` returns `str(static)`).
- **Search and sandboxing:** the roots are the directory of the file containing the outermost call in run-time code, then the `-I` directories (never the system directories); `--embed-allow=DIR` is the only escape, and only regular files are read (`modules-and-tooling.md` §5, Q145).
- **Reproducibility:** the file's SHA-256 hash is recorded in the unit's `.sci` interface (`modules-and-tooling.md` §5), so modifying an embedded file marks the unit stale and triggers recompilation.
- `embed` is not a core builtin: `spec/requirements.md` Q20 is amended by Q145 ("not part of the core language, specified in `std/meta`"); resolved in `spec/lib/OPEN-QUESTIONS.md` A10 (L-meta-1).

---

## 6. Explicitly Excluded from `std/`

- **Covered by core language / prelude:** `base`, `package` (`include`/`use`), `ffi` (`extern "C"`/`cinclude`), `coroutine`/`task` (`scope`/`start`/`spawn` + prelude `t.join()`/`t.cancel()`/`sleep`/`checkpoint`).
- **Deferred to external / `ext/` packages:** `csv`, `ini`, `toml`. Text configuration and tabular formats have dialect churn unsuitable for a minimal standard library; `std/json` is included specifically because it pairs directly with `Dyn`.
