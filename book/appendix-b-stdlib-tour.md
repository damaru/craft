# Appendix B. Standard Library Tour

Craft's standard library (`std/*`, backed by `libcraft`) is organized around two portability tiers plus compile-time libraries (`spec/stdlib.md`):

- **Prelude:** always in scope with no `include` required.
- **Tier 1 (no allocator):** usable in embedded, freestanding, and kernel targets.
- **Tier 2 (allocator):** uses the `libcraft` allocator (or GC binding for `std/dyn`).

Whether an item calls into the operating system or a C-library capability (`c_setjmp`, `c_stdio`, etc.) is tracked separately as **binding-backed**. Importing a module is never an error; calling a binding-backed item whose binding or capability is unavailable fails with **E214** at the call site.

Standard-library imports always use the bare form with `.craft`: `use io = include(std/io.craft);`.

## B.1 Prelude (No Import Required)

- **Types:** `Option(T)` (`Some`/`None`), `Result(T, E)` (`Ok`/`Err`), `Task(s, R)`, `Cancelled`.
- **Ownership & allocation builtins:** `box`, `box_zeroed`, `try_box`, `try_box_zeroed`, `unbox`, `free`, `drop`, `swap`, `replace`, `take`, `raw_ptr`, `gc.new`, `gc.zeroed`, `gc.try_new`, `gc.from_box`.
- **Core requirements:** `Copy`, `Zeroable`, `Drop`, `Send`, `Sync`, `PartialEq`, `Eq`, `PartialOrd`, `Ord`, `Add`/`Sub`/`Mul`/`Div`/`Rem`, `Index`/`IndexRef`/`IndexMut`/`IndexSet`, `AsSlice`/`AsSliceMut`/`AsStr`, `Deref`/`DerefMut`, `ErrFrom`.
- **Integer methods & `str` view:** `checked_*`, `saturating_*`, `wrapping_*`, `min_value()`, `max_value()`, `checked_from`, `str.from_bytes`.
- **Control, concurrency & diagnostics:** `trap(msg)`, `unreachable()`, `error(msg)` (compile-time), `file()`, `line()`, `sleep(ms)`, `checkpoint()`.

## B.2 Tier 1 — Freestanding and Core Support

| Module | Replaces (C) | Key contents |
|---|---|---|
| `std/mem` | `<string.h>` | `AllocErr`, slice `copy`, `copy_within`, `fill`, `zero` |
| `std/atomic` | `<stdatomic.h>` | `Atomic(T)`, `Ordering`, `fence(ord)`, `is_lock_free()` |
| `std/cell` | — | `Cell(T)`, `RefCell(T)`, guards `Ref(a, T)`/`RefMut(a, T)`, `BorrowErr` |
| `std/utf8` | `<uchar.h>` | `validate`, `is_valid`, `decode`, `encode`, `chars(s)` |
| `std/error` | `<errno.h>` | `Error` requirement, `Errno`, `errno()`, `set_errno(v)` |
| `std/setjmp` | `<setjmp.h>` | `unsafe` `JmpBuf`, `setjmp` intrinsic, `longjmp` (needs `c_setjmp`) |
| `std/slice` | `qsort`/`bsearch` | Generic `sort`, `sort_by`, `binary_search`, `reverse`, `find` |
| `std/rw` | stream I/O | `Reader`, `Writer`, `IoErr`/`IoErrKind`, `SliceReader`, `SliceWriter`, `read_exact`, `write_all`, `write_str`, `copy_all` |
| `std/fmt` | `snprintf` | Type-safe `Format` requirement, `Formatter` writing into any `Writer` |
| `std/time` | `<time.h>` | `Duration`, `DateTime`, RFC-3339; binding-backed: `Instant.now`, `SystemTime.now`, `cpu_time` |
| `std/math` | `<math.h>` | `sin`/`cos`/`sqrt`/`pow`/`exp`/`log`/`floor`/`ceil`, `min`/`max`/`clamp` (`--math-binding`) |
| `std/num` | `strtol`/`strtod` | `parse_int`, `parse_int_radix`, `parse_f64`/`parse_f32`, `ParseErr`, `try_float_to_int`/`sat_float_to_int` |
| `std/hash` | — | `Hash(K)`, `Hasher`, `SipHash13`/`SipHash24`/`Fnv1a64`, `StrKey`, `ByteLog` |
| `std/rand` | `rand`/`srand` | Deterministic PRNG (SplitMix64/PCG), `EntropySource` |
| `std/assert` | `<assert.h>` | `assert`, `assert_msg`, `assert_eq`, `assert_ne`, `debug_assert*` |
| `std/encoding` | — | Hex, Base64, URL percent-encoding, little/big-endian binary encode/decode |

## B.3 Tier 2 — Collections, Strings, and Dynamic Data

| Module | Key contents |
|---|---|
| `std/iter` | Lazy adapters (`enumerate`, `map`, `filter`, `filter_map`, `take`, `skip`, `chain`, `zip`) and consumers (`count`, `fold`, `any`, `all`, `find`, `collect_vec`) over any `Iterator(I, T)` |
| `std/str` | `String`, `CString`, `CStr(a)`, compile-time `cstr(...)`, slice helpers (`split`, `trim_ascii`, `find`, `starts_with`), `String.format`; `bytes`/`chars`/`lines`/`split` iterators |
| `std/vec` | `Vec(T)` growable array (`Index*`, `IntoIter`, `Writer(Vec(u8))`; `iter`, `iter_mut`, `into_iter`) |
| `std/map` | `HashMap(K, V, H)`, `Map(K, V)` (SipHash13, insertion-order iteration), `Set(K)`; iterable by reference and through `iter`/`keys`/`values` |
| `std/errobj` | `ErrObj` owned error with cause chain, `errobj.here(code, msg)`, `ErrFrom(own(ErrObj), F)` |
| `std/rc` | `Rc(T)`, `Arc(T)`, `Weak(T)`, `ArcWeak(T)` |
| `std/arena` | `Arena` borrow-checked bump allocator (`alloc`, `reset`) |
| `std/dyn` | `Dyn`, `DynList`, `DynMap`, `HostObj`, `IntoDyn`, `FromDyn`, `DynErr` (needs `--gc-binding`) |
| `std/json` | `json.parse`, `json.stringify`, compile-time `json.lit(...)` |

## B.4 Tier 2 — OS, I/O, Concurrency, and Testing

| Module | Key contents |
|---|---|
| `std/io` | `BufReader`/`BufWriter` (`BufReader.lines()` is an `Iterator`); binding-backed: `read_file`, `write_file`, `append_file`, `Stdin`/`Stdout`/`Stderr`, variadic `print`/`println`/`eprint`/`eprintln` macros |
| `std/sync` | `Mutex(T)`, `RwLock(T)`, `Condvar`, `Channel(T)` (uses thread binding; `single` fallback) |
| `std/fs` | Binding-backed: `File` (`Drop`), `stat`, `read_dir` (`ReadDir` is an `Iterator` yielding `Result(DirEntry, IoErr)`), `mkdir`, `remove_file`, `rename`, `canonicalize`, `exists` |
| `std/path` | Pure textual path helpers: `join`, `dirname`, `basename`, `extension`, `normalize` |
| `std/os` | Binding-backed: `args`, `env`, `cwd`, `exit`, signals, `OsEntropy` |
| `std/process` | Binding-backed: `Command`, child process spawn, stdio pipes, wait/kill |
| `std/net` | `IpAddr`; binding-backed: `TcpListener`, `TcpStream`, `UdpSocket`, `resolve` (cancellation-aware) |
| `std/cli` | Flag, option, and subcommand parser; binding-backed: `parse_or_exit` |
| `std/log` | Levelled structured logging sink; binding-backed: default stderr sink |
| `std/test` | `expect*` recoverable test assertions and runner for `test "name" { ... }` |

## B.5 Compile-Time and Proof Libraries (Tier 1, Zero Runtime Cost)

| Module | Key contents |
|---|---|
| `std/meta` | Reflection (`kind_of`, `type_name`, `offset_of`, `fields_of`, `variants_of`, `params_of`), `static_assert`, `text_of`, `column`, `embed`/`embed_str`, `concat`/`to_text`/`ident`/`parse`, token inspection |
| `std/derive` | `derive_eq`, `derive_partial_eq`, `derive_ord`, `derive_hash`, `derive_format`, `derive_dyn` |
| `std/target` | Compile-time target constants (`ARCH`, `OS`, `ENDIAN`, `PTR_BITS`, `USIZE_BITS`, `DEBUG`, `HOSTED`, `HAS_GC`, `HAS_THREADS`, `HAS_CLOCK`, `HAS_C_*`, `HAS_NET`, ...) |
| `std/induct` | Library proof lemmas: `sym`, `trans`, `cong`, `rewrite_at`, `and_intro`/`and_elim_l`/`and_elim_r`, `induct_u*`, `induct_slice`, `cases_option`/`cases_result` |

---
[← Appendix A. CLI, Building, and Tooling](appendix-a-cli-and-tooling.md) | [Index](index.md) | [Next: Appendix C. Compiler Error Reference →](appendix-c-error-reference.md)
