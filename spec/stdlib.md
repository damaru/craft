# Craft Standard Library (`libcraft` / `std/*`) — Module Catalogue

This file is the index of the standard library: tiers, modules and exclusions. Every module below has an API specification in `spec/lib/<module>.md` (the **Spec** column links it); the conventions and file layout are in `spec/lib/README.md`. The "Key contents" column summarises the module files; where they differ the module file governs.

Related: `spec/modules-and-tooling.md` (§2 core modules), `spec/memory.md`, `spec/errors.md`, `spec/concurrency.md`, `spec/bindings.md` (C contracts of the libcraft bindings), `spec/dyn.md`.

---

## 1. Portability tiers and prelude boundary

- **Prelude builtins (no import required):** ownership primitives (`swap`, `replace`, `take`, `unbox`, `drop`, `free`), allocators (`box`, `box_zeroed`, `try_box`, `try_box_zeroed`, `gc.new`, `gc.zeroed`, `gc.try_new`, `gc.from_box`), `Option(T)`, `Result(T, E)`, `Copy`/`Zeroable`/`Drop`/`Send`/`Sync`/`PartialEq`/`Eq`/`PartialOrd`/`Ord` (their operations take `ref` operands)/`Index*`/`AsSlice`/`AsSliceMut`/`AsStr`/`Deref`/`DerefMut`/`ErrFrom`, `trap`/`unreachable`, and the structured-concurrency names: the prelude type `Task(s, R)` with its methods `t.join()` and `t.cancel()`, `Cancelled`, and the bare functions `sleep` and `checkpoint`.
- **Tier 1 (no allocator):** the module's Craft code needs no allocator; usable in embedded and kernel targets. The thread binding's atomics are plain libcraft C (a binding without native atomics implements `sc_atomicN_*` with a lock, and under `single` they are plain loads and stores), so `std/atomic` is Tier 1 and always available; using it links the thread binding.
- **Tier 2 (allocator):** the module allocates (`libcraft` allocator or GC binding).
- **There is no Tier 3.** A tier measures only the Craft-level needs of a module (no allocator, or an allocator); every module has exactly one tier. Whether a function reaches the operating system is a separate property, **binding-backed**: an item that transitively calls a libcraft binding family (`sc_os_*`, `sc_fs_*`, `sc_net_*`, `sc_time_*`, `sc_proc_*`) or that needs a target C-library capability (`c_setjmp`, `c_stdio`,...) is marked so in the catalogue below and in its module file, and does not change its module's tier. Importing a module is never an error; **using** a binding-backed item whose binding or capability is not selected is E214 at the use. The C interfaces of the bindings (thread, OS, GC, math, platform hooks) and the capability table are specified once in `spec/bindings.md`; module files cite it instead of restating them.

Modules whose core API is anchored in `spec/*.md` are marked as anchored in their module file; every module in this catalogue is normative.

---

## 2. Tier 1 — Freestanding & Core Support

| Module | Spec | Replaces (C stdlib) | Key contents |
|---|---|---|---|
| `std/mem` | [mem](lib/mem.md) | `<string.h>` (`memcpy`/`memset`) | `AllocErr` (`{ size: usize }`), slice `copy`/`copy_within`/`fill`/`zero` |
| `std/atomic` | [atomic](lib/atomic.md) | `<stdatomic.h>` | `Atomic(T)` (with `fetch_min`/`fetch_max`), `Ordering`, `fence(ord)`, `is_lock_free()` |
| `std/cell` | [cell](lib/cell.md) | — | `Cell(T)`, `RefCell(T)`, guards `Ref(a, T)` / `RefMut(a, T)`, `BorrowErr` |
| `std/utf8` | [utf8](lib/utf8.md) | `<wchar.h>`, `<uchar.h>` | `validate` (checked; the unchecked view is the prelude `str.from_bytes`), `is_valid`, `decode`, `encode`, `chars(s)` iterator (substitution of maximal subparts) |
| `std/convert` | [convert](lib/convert.md) | — | `From(T, U)` and `TryFrom(T, U, out E)` value-conversion protocols; `?` falls back from `ErrFrom` to `From` |
| `std/error` | [error](lib/error.md) | `<errno.h>` | `Error` protocol (no imports beyond the prelude), `Errno`/`errno` mapping |
| `std/setjmp` | [setjmp](lib/setjmp.md) | `<setjmp.h>` | `JmpBuf`, `setjmp` intrinsic, `longjmp` (all `unsafe`; need the target capability `c_setjmp`, E214 at the use without it) |
| `std/slice` | [slice](lib/slice.md) | `<stdlib.h>` (`qsort`, `bsearch`) | Generic `sort`, `sort_by`, `binary_search`, `reverse`, `find` over `[]T`/`^[]T` |
| `std/fmt` | [fmt](lib/fmt.md) | `<stdio.h>` (`snprintf`) | Type-safe `Format` protocol, `Formatter`, formatting into any `Writer` (`std/rw`; `FmtSink` dropped), buffer formatting without `printf` format UB |
| `std/rw` | [rw](lib/rw.md) | `<stdio.h>` (stream abstraction only) | `Reader`, `Writer`, `IoErr`/`IoErrKind` (the one error type of all I/O modules; status-code mapping `IoErr.from_status`), `SliceReader`, `SliceWriter`, `read_exact`, `write_all`, `write_str`, `copy_all` |
| `std/time` | [time](lib/time.md) | `<time.h>` | `Duration`, `DateTime`, RFC-3339 formatting into a `Writer` and parsing, the `Duration` to `u64` milliseconds conversions used by every timeout; binding-backed: `Instant.now`, `SystemTime.now` (`sc_time_*`), `cpu_time` (`c_time`) |
| `std/math` | [math](lib/math.md) | `<math.h>`, `<float.h>` | `sin`/`cos`/`tan`/`sqrt`/`pow`/`exp`/`log`/`floor`/`ceil`, generic `min`/`max`/`clamp`, `is_nan`/`is_inf`; primitive operations select system libm by default or bundled CORE-MATH (`--math-binding=system|core-math`) |
| `std/num` | [num](lib/num.md) | `<stdlib.h>` (`atoi`, `strtol`, `strtod`), `<stdint.h>` limits | the prelude integer methods (checked/saturating/wrapping arithmetic, `abs_diff`, `isqrt`, `pow`, bit counting, byte order, `min_value()`/`max_value()`, `checked_from`; `spec/language.md` §13.1), `parse_int`/`parse_int_radix`, correctly rounded locale-free `parse_f64`/`parse_f32`, `ParseErr`, `try_float_to_int`/`sat_float_to_int` |
| `std/hash` | [hash](lib/hash.md) | — | streaming `Hash` protocol (declared here, imported by `std/map`), `StrKey`, `Hasher` with keying, `ByteLog`, FNV-1a, SipHash, SHA-256 |
| `std/rand` | [rand](lib/rand.md) | `<stdlib.h>` (`rand`/`srand`) | Deterministic PRNG (SplitMix64/PCG), `EntropySource` (the OS source is `std/os` `OsEntropy`) |
| `std/assert` | [assert](lib/assert.md) | `<assert.h>` | `assert`, `assert_msg`, `assert_eq`, `assert_ne`, `debug_assert*` (runtime traps, distinct from `law`/`requires`; `unreachable` and `trap` stay prelude) |
| `std/encoding` | [encoding](lib/encoding.md) | — | Hex, Base64, URL percent-encoding, binary little/big-endian integer encode/decode |

---

## 3. Tier 2 — Collections, Strings, and Dynamic Data

| Module | Spec | Replaces (C stdlib) | Key contents |
|---|---|---|---|
| `std/str` | [str](lib/str.md) | `<string.h>`, `<ctype.h>` | `String`, `CString`, `CStr(a)`, plus slice helpers (`split`, `trim_ascii`, `find`, `starts_with`, ASCII classification), `String.format`, `Writer(String)`, `Format(String)`, `Hash(String)`/`StrKey(String)` |
| `std/regex` | [regex](lib/regex.md) | — | Byte-oriented regular expressions: `Regex`, `Options`, `Span`, `Captures`, `RegexErr`, `MatchIter`; `compile`, `is_match`, `find`, `find_from`, `find_captures`, `find_captures_from`, `find_iter`, `replace`, `replace_all` |
| `std/iter` | [iter](lib/iter.md) | — | Lazy adapters (`enumerate`, `map`, `filter`, `filter_map`, `take`, `skip`, `chain`, `zip`) and consumers (`count`, `fold`, `any`, `all`, `find`, `collect_vec`) over any `Iterator(I, T)` |
| `std/vec` | [vec](lib/vec.md) | — | `Vec(T)` growable array (`Index*`, `IntoIter`), `Writer(Vec(u8))` |
| `std/map` | [map](lib/map.md) | — | `Map(K, V)` hashtable (`Index*`, `IntoIter`), plus `Set(K)` |
| `std/errobj` | [errobj](lib/errobj.md) | — | `ErrObj` owned error object with cause chain, `ErrFrom(own(ErrObj), F) where Error(F)`, `errobj.here` (split from `std/error`) |
| `std/rc` | [rc](lib/rc.md) | — | `Rc(T)`, `Arc(T)` (two-count layout, `Atomic(usize)` count), `Weak(T)`, `ArcWeak(T)` |
| `std/arena` | [arena](lib/arena.md) | — | `Arena` bump allocator (split from `std/mem`) |
| `std/dyn` | [dyn](lib/dyn.md) | — | `Dyn`, `DynList`, `DynMap`, `HostObj` (GC-backed), `IntoDyn`, `FromDyn`, `DynErr` |
| `std/json` | [json](lib/json.md) | — | `json.parse`, `json.stringify`, `json.lit` compile-time literal macro (a `comptime fn`) |

---

## 4. Tier 2 (continued) — Modules with binding-backed items: OS, I/O, Concurrency, and Tooling

Every module below is Tier 2 (it allocates). **Binding-backed** items (named in the Key contents column) transitively call a libcraft binding family or need a target C-library capability; importing a module is never E214, and a use of such an item whose binding or capability is not selected is E214 at the use. Per-function capability summaries are recorded in the module interface (`spec/modules-and-tooling.md` §5). `std/time` (Tier 1) is in §2.

| Module | Spec | Replaces (C stdlib / POSIX) | Key contents |
|---|---|---|---|
| `std/io` | [io](lib/io.md) | `<stdio.h>` | `BufReader`/`BufWriter`; binding-backed: `read_file`, `write_file`, `append_file`, `Stdin`/`Stdout`/`Stderr`, variadic `print`/`println`/`eprint`/`eprintln` macros (OS family and `c_stdio`). `IoErr`, `Reader`, `Writer` are in `std/rw` |
| `std/readline` | [readline](lib/readline.md) | `antirez/linenoise` | `Editor`, `History`, `CompletionList`, `Hint`; line editing, history, completion, hints, mask/multi-line, non-blocking `Editor.start/feed/stop`; binding-backed `sc_term_*` (`HAS_TERM`), with non-TTY line fallback |
| `std/sync` | [sync](lib/sync.md) | `<threads.h>` | `Mutex(T)` (`lock`, `try_lock`, `lock_nc`), `RwLock(T)` (writer preference), `Condvar`, `Channel(T)`; imports `std/atomic`; the thread binding always exists (`single` fallback), so nothing is E214 |
| `std/test` | [test](lib/test.md) | — | `expect*` assertions (recoverable failures; `std/assert` is the trapping counterpart) and the test runner for `test "name" { ... }` items; binding-backed: the report to the standard streams |
| `std/fs` | [fs](lib/fs.md) | `<stdio.h>` (`fopen`/`remove`/`rename`) | `File` (`Drop`), `stat`, `read_dir`, `mkdir`, `remove`, `rename`, `canonicalize`, `exists` (all binding-backed: `sc_fs_*`) |
| `std/path` | [path](lib/path.md) | — | `join`, `dirname`, `basename`, `extension`, `normalize` (Tier 2; textual only, no binding-backed item; filesystem-touching items are `std/fs`'s) |
| `std/os` | [os](lib/os.md) | `<stdlib.h>` (`getenv`/`exit`), `<signal.h>` | `args`, `env`, `cwd`, `exit`, signal handling, `OsEntropy`; the OS binding contract (`SC_HAS_*` capabilities) shared by `std/fs`, `std/process`, `std/net`, `std/time` is `spec/bindings.md` §3 |
| `std/process` | [process](lib/process.md) | `<stdlib.h>` (`system`) | `Command`, child process spawn, stdio pipes, wait/kill (binding-backed: `sc_proc_*`) |
| `std/net` | [net](lib/net.md) | POSIX sockets | `IpAddr` and address parsing; binding-backed: `TcpListener`, `TcpStream`, `UdpSocket`, `resolve` (cancellation-aware in `scope`) |
| `std/poll` | [poll](lib/poll.md) | `poll(2)`/`WSAPoll`/`epoll`/`kqueue` | Readiness multiplexing: `Poller`, `PollEvent`, `PollFd`, `Interest`, `PollErr`; binding-backed: `sc_poll_wait` (`spec/bindings.md` §3.8), with `Poller.wait` timeout/deadline support and the preserved flat `wait` |
| `std/cli` | [cli](lib/cli.md) | POSIX `getopt` | Command-line flag, option, and subcommand parser; binding-backed: `parse_or_exit` |
| `std/log` | [log](lib/log.md) | — | Levelled, structured logging sink; binding-backed: the stderr default sink |

---

## 5. Compile-Time & Proof Libraries (`comptime fn`, Tier 1 — zero runtime cost)

These modules run only during Step 3 (compile-time expansion) or Step 7 (proof checking) and emit no runtime library code:

| Module | Spec | Key contents |
|---|---|---|
| `std/induct` | [induct](lib/induct.md) | Library proof patterns: `sym`, `trans`, `cong`, `rewrite_at`, the conjunction lemmas `and_intro`, `and_elim_l`, `and_elim_r`, and induction principles over unsigned integers, slices, and tagged unions |
| `std/meta` | [meta](lib/meta.md) | Compile-time reflection & syntax helpers: `kind_of(T)`, `type_name(T)`, `offset_of(T, field)`, `fields_of(T)`, `variants_of(T)`, `params_of(T)`, `uses_param(T, P)`, `static_assert(cond, msg)`, `text_of(e)`, `column()`, `Location`, `embed(path)`/`embed_str(path)`, compile-time strings (`concat`, `to_text`, `to_hex`, `bytes`, `from_bytes`, `ident`), token inspection (`token_kind`, `children`, `ident_text`, `literal_text`, `TokenKind`) (`sizeof`/`alignof` are language forms, `spec/language.md` §7.1) |
| `std/proof` | [proof](lib/proof.md) | Proof-producing tactic scaffold (`ring`/`calc` checker-name descriptors; pending compiler `Goal`/`verdict`/`diag` and `by check(name)` comptime dispatch, `spec/rules.md` §B.6) |
| `std/derive` | [derive](lib/derive.md) | `comptime fn` code-generation macros built on `std/meta` for deriving `Eq` (`derive_eq`, `derive_partial_eq`), `Ord` (`derive_ord`), `Hash`, `Format`, and `Dyn` conversions (JSON is `derive_dyn` plus `std/json`); the `Eq` laws of qualifying types are generated proofs |
| `std/target` | [target](lib/target.md) | Compile-time target constants (`ARCH`, `OS`, `ENDIAN`, `PTR_BITS`, `USIZE_BITS`, `HAS_GC`, `HAS_THREADS`, `HAS_CLOCK`, `HAS_LOCK_FREE_ATOMIC64` (information only), `HAS_C_SETJMP`, `HAS_C_STDIO`, `HAS_C_STDLIB`, `HAS_C_TIME`, `HAS_C_MEM` (C-library capabilities), `MATH_BINDING_SYSTEM`, `MATH_BINDING_CORE_MATH`, `MATH_BINDING_NONE`, `HOSTED`, `DEBUG`, and the OS-binding capabilities `HAS_ARGS`... `HAS_NET`) for `when (...)` conditional compilation |

### `embed(path)` (`std/meta`, G6)
- `embed("rel/path.bin")` reads a file at compile time and returns a compile-time constant `[N]u8` (where `N` is the file's byte length; `embed_str("...")` returns `str(static)`).
- **Search and sandboxing:** the roots are the directory of the file containing the outermost call in run-time code, then the `-I` directories (never the system directories); `--embed-allow=DIR` is the only escape, and only regular files are read (`modules-and-tooling.md` §5).
- **Reproducibility:** the file's SHA-256 hash is recorded in the unit's `.crafti` interface (`modules-and-tooling.md` §5), so modifying an embedded file marks the unit stale and triggers recompilation.
- `embed` is not a core builtin: `spec/requirements.md` is amended by ("not part of the core language, specified in `std/meta`"); specified in `std/meta`.

---

## 6. Explicitly Excluded from `std/`

- **Covered by core language / prelude:** `base`, `package` (`include`/`use`), `ffi` (`extern "C"`/`cinclude`), `coroutine`/`task` (`scope`/`start`/`spawn` + prelude `t.join()`/`t.cancel()`/`sleep`/`checkpoint`).
- **Deferred to external / `ext/` packages:** `csv`, `ini`, `toml`. Text configuration and tabular formats have dialect churn unsuitable for a minimal standard library; `std/json` is included specifically because it pairs directly with `Dyn`.
