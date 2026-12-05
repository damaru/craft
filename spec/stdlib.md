# SafeC Standard Library (`libsafec` / `std/*`) — Module Catalogue

Date: 2026-12-05. Status: **draft catalogue**, aligned with `spec/modules-and-tooling.md` §2, `spec/language.md` §0.3, `spec/memory.md`, `spec/errors.md`, `spec/concurrency.md`, and `spec/dyn.md`.

Related: `spec/modules-and-tooling.md` (§2 core modules), `spec/memory.md`, `spec/errors.md`, `spec/concurrency.md`, `spec/dyn.md`.

---

## 1. Portability tiers and prelude boundary

- **Prelude builtins (no import required):** ownership primitives (`swap`, `replace`, `take`, `unbox`, `drop`, `free`), allocators (`alloc_own`, `alloc_zeroed`, `try_alloc_*`, `alloc_gc*`), `Option(T)`, `Result(T, E)`, `Copy`/`Zeroable`/`Drop`/`Send`/`Sync`/`Eq`/`Ord`/`Index*`/`ErrFrom`, and structured-concurrency task operations (`join`, `cancel`, `sleep`, `checkpoint`).
- **Tier 1 (Freestanding / core C99):** no OS or dynamic allocator required; usable in embedded and kernel targets.
- **Tier 2 (Allocated / optional GC):** requires heap allocation (`libsafec` allocator or GC binding).
- **Tier 3 (Hosted / platform-binding tier, `language.md` §0.3):** requires OS I/O, sockets, processes, or the `libsafec` thread binding.

Modules marked **Specified** are already anchored in `spec/*.md`; modules marked **Candidate** extend coverage to the C99/C11 standard library and common systems/scripting utilities.

---

## 2. Tier 1 — Freestanding & Core Support

| Module | Status | Replaces (C stdlib) | Key contents |
|---|---|---|---|
| `std/mem` | Specified (`memory.md`) | `<stdlib.h>`, `<string.h>` (`memcpy`/`memset`) | `Arena`, `Rc(T)`, `Arc(T)`, slice `copy`/`fill`/`zero` |
| `std/cell` | Specified (`memory.md` §2b) | — | `Cell(T)`, `RefCell(T)`, guards `Ref(a, T)` / `RefMut(a, T)`, `BorrowErr` |
| `std/utf8` | Specified (`memory.md` §4) | `<wchar.h>`, `<uchar.h>` | `is_valid`, `decode`, `encode`, `chars(s)` iterator |
| `std/error` | Specified (`errors.md` §3) | `<errno.h>` | `Error` requirement, `ErrObj`, `errno` mapping |
| `std/setjmp` | Specified (`errors.md` §5) | `<setjmp.h>` | `JmpBuf`, `setjmp` intrinsic, `longjmp` (all `unsafe`) |
| `std/slice` | Candidate | `<stdlib.h>` (`qsort`, `bsearch`) | Generic `sort`, `sort_by`, `binary_search`, `reverse`, `find` over `[]T`/`^[]T` |
| `std/fmt` | Candidate | `<stdio.h>` (`snprintf`) | Type-safe `Format` requirement, buffer/writer formatting without `printf` format UB |
| `std/math` | Candidate | `<math.h>`, `<float.h>` | `sin`/`cos`/`tan`/`sqrt`/`pow`/`exp`/`log`/`floor`/`ceil`, `min`/`max`/`clamp`, `is_nan`/`is_inf` |
| `std/hash` | Candidate | — | `Hash` requirement (moving from `std/map`), `Hasher`, FNV-1a, SipHash, SHA-256 |
| `std/rand` | Candidate | `<stdlib.h>` (`rand`/`srand`) | Deterministic PRNG (SplitMix64/PCG) and OS entropy seeding |
| `std/assert` | Candidate | `<assert.h>` | `assert`, `assert_eq`, `debug_assert`, `unreachable` (runtime traps, distinct from `law`/`requires`) |
| `std/encoding` | Candidate | — | Hex, Base64, URL percent-encoding, binary little/big-endian integer encode/decode |

---

## 3. Tier 2 — Collections, Strings, and Dynamic Data

| Module | Status | Replaces (C stdlib) | Key contents |
|---|---|---|---|
| `std/str` | Specified (`memory.md` §4a) | `<string.h>`, `<ctype.h>` | `String`, `CString`, `CStr(a)`, plus candidate slice helpers (`split`, `trim`, `find`, `starts_with`, ASCII classification) |
| `std/vec` | Specified (`modules-and-tooling.md` §2) | — | `Vec(T)` growable array (`Index*`, `IntoIter`) |
| `std/map` | Specified (`modules-and-tooling.md` §2) | — | `Map(K, V)` hashtable (`Index*`, `IntoIter`), plus candidate `Set(K)` |
| `std/dyn` | Specified (`dyn.md`) | — | `Dyn`, `DynList`, `DynMap`, `HostObj` (GC-backed) |
| `std/json` | Specified (`dyn.md`) | — | `json.parse`, `json.stringify`, `fn @json` compile-time literal macro |

---

## 4. Tier 3 — Hosted OS, I/O, Concurrency, and Tooling

| Module | Status | Replaces (C stdlib / POSIX) | Key contents |
|---|---|---|---|
| `std/io` | Specified (`modules-and-tooling.md` §2) | `<stdio.h>` | `read_file`, `write_file`, `println`, `eprintln`, plus candidate `Reader`/`Writer` requirements and `BufReader`/`BufWriter` |
| `std/sync` | Specified (`concurrency.md` §5) | `<threads.h>`, `<stdatomic.h>` | `Mutex(T)`, `RwLock(T)`, `Atomic(T)` + `Ordering`, `Channel(T)` |
| `std/test` | Specified (`modules-and-tooling.md` §2) | — | Test assertions and test runner for `test "name" { ... }` items |
| `std/fs` | Candidate | `<stdio.h>` (`fopen`/`remove`/`rename`) | `File` (`Drop`), `stat`, `read_dir`, `mkdir`, `remove`, `rename` |
| `std/path` | Candidate | — | `join`, `dirname`, `basename`, `extension`, `normalize` |
| `std/os` | Candidate | `<stdlib.h>` (`getenv`/`exit`), `<signal.h>` | `args`, `env`, `cwd`, `exit`, signal handling |
| `std/process` | Candidate | `<stdlib.h>` (`system`) | `Command`, child process spawn, stdio pipes, wait/kill |
| `std/time` | Candidate | `<time.h>` | `Instant` (monotonic), `SystemTime` (wall clock), `Duration`, RFC-3339 formatting |
| `std/net` | Candidate | POSIX sockets | `TcpListener`, `TcpStream`, `UdpSocket`, `IpAddr` (cancellation-aware in `scope`) |
| `std/cli` | Candidate | POSIX `getopt` | Command-line flag, option, and subcommand parser |
| `std/log` | Candidate | — | Levelled, structured logging sink |

---

## 5. Explicitly Excluded from `std/`

- **Covered by core language / prelude:** `base`, `package` (`include`/`use`), `ffi` (`extern "C"`/`cinclude`), `coroutine`/`task` (`scope`/`start`/`spawn` + prelude `join`/`cancel`/`sleep`/`checkpoint`).
- **Deferred to external / `ext/` packages:** `csv`, `ini`, `toml`. Text configuration and tabular formats have dialect churn unsuitable for a minimal standard library; `std/json` is included specifically because it pairs directly with `Dyn`.