# std/os: process environment, working directory, exit and safe signal handling

Date: 2026-12-05
Status: Candidate (the module file is the full proposal until approved)
Tier: 3 (hosted; platform-binding tier, `spec/language.md` §0.3)
Anchor: none (`spec/language.md` §2.3 for `main`, §13.4 for `errno`, `spec/concurrency.md` §4 and §7 for cancellation and the binding model are cited, not restated)
Depends on: `std/io` (`IoErr`, `IoErrKind`), `std/str` (`String`), `std/vec` (`Vec`), `std/target` (capability constants `HAS_*`, `target.md` §3), `std/error`, `std/rand` (`EntropySource`, `EntropyErr`, for `OsEntropy` §6.7)
Replaces: `<stdlib.h>` (`getenv`, `exit`, `abort`), `<signal.h>` (`signal`, `raise`), POSIX `getcwd`/`chdir`/`getpid`, `setenv`/`environ`

## 2. Purpose and scope

`std/os` is the process-level view of the host: command-line arguments, environment variables, the working directory, process termination, a few host queries, and signal handling. It is also the home of the **OS binding contract** (§9.2) that `std/fs`, `std/process`, `std/net` and `std/time` reuse: one C99 interface header, one status and error-kind scheme, one capability-constant scheme, one cancellation rule. Those modules cite §9 instead of restating it.

Not in scope: file and directory operations (`std/fs`), child processes (`std/process`), clocks (`std/time`), sockets (`std/net`), terminal control, users and groups, memory-mapped files, `atexit` hooks. Argument *parsing* is `std/cli`.

## 3. Import

```
use os = include(std/os.sc);
```

After the import `os.args`, `os.env_get`, `os.cwd`, `os.exit`, `os.Signals` and the other `pub` names below are in scope under `os`. `std/os` declares no prelude name. A `pub` item whose capability constant (§9.3) is false on the target is not declared (see §9.3); using it is E200.

## 4. Types

```
pub struct Args { pos: usize, n: usize }
pub enum Signal { Interrupt, Terminate, Hangup, Quit, User1, User2, Alarm, Child, WindowChange, Pipe }
pub struct SignalSet { bits: u32 }
pub struct Signals { set: SignalSet, id: usize }
pub struct RawPrev { disp: ptr void, sig: Signal }
```

- `Args`: iterator over the program's arguments. `Copy`, `Zeroable`, `Send`, `Sync`; not an owner. A private snapshot index only; the strings live in static storage of the program (§6, `args`).
- `Signal`: plain enum (`Copy`, `Zeroable`, `Eq`, `Send`, `Sync`; it satisfies `PartialEq`/`Eq` by the compiler's plain-enum rule, `spec/generics.md` §4). It names only signals that are *asynchronous and safely observable*; the synchronous fault signals (`SIGSEGV`, `SIGFPE`, `SIGILL`, `SIGBUS`, `SIGABRT`) are not members, because the program cannot continue after them (`spec/language.md` §14.2). `Interrupt` is `SIGINT` or console Ctrl-C/Ctrl-Break; `Terminate` is `SIGTERM` or console close/logoff/shutdown. The other eight exist on POSIX targets only (`HAS_SIGNALS_POSIX`, §9.3).
- `SignalSet`: bit set of `Signal` (bit `i` for the `i`-th variant). `Copy`, `Zeroable` (all-zero is the empty set), `Eq`, `Send`, `Sync`.
- `Signals`: a **watch** on a set of signals (§6.5). An owner: satisfies `Drop`, not `Copy`, not `Zeroable`. `Send` (it may be moved to the task that waits) and `Sync` (`pending`/`take` use atomics). Not GC-carrying. Not C-ABI-compatible; the field `id` indexes a binding-owned table.
- `RawPrev`: the previous disposition returned by the `unsafe` raw installer (§6.6). `Copy`, neither `Send` nor `Sync` (it contains a `ptr`).

## 5. Requirements

None declared. `Signal` and `SignalSet` use the prelude `Eq`; `Args` satisfies the prelude `Iterator(Args, str(static))` (`spec/language.md` §8.5, Q85):

```
satisfy Iterator(Args, str(static)) { const next = Args.next; }
pub fn Args.next(self: ^Args) -> Option(str(static));
```

## 6. Functions and methods

### 6.1 Arguments

```
pub fn args() -> Args;
pub fn Args.len(self: Args) -> usize;
pub fn Args.get(self: Args, i: usize) -> Option(str(static));
pub fn Args.to_vec(self: Args) -> Vec(str(static));
pub unsafe fn args_from_raw(argc: i32, argv: slice(_, ptr u8)) -> Args;
```

- `args()` returns an iterator over every argument including `argv[0]` (the program name, which is `None` from `get(0)` only when the host passed `argc == 0`). Elements are `str(static)`: byte views, not checked for UTF-8; on Windows the binding converts the wide command line to WTF-8 (lone surrogates survive as 3-byte sequences, L-os-3). `len` is the total count, independent of `pos`; `get(i)` is absolute and does not advance. `to_vec` allocates (traps on out-of-memory); O(n).
- **Source of the data (Q148).** Both `main` forms lower to `int main(int argc, char **argv)` whose first statement is `sc_program_init(argc, argv)` (`spec/language.md` §2.3, §2.4), and the generated `sc_program_init` calls `sc_os_init(argc, argv)` (§9.2) when the OS binding is linked. `sc_os_init` **stores** `argc` and `argv` (it does not copy them: C99 5.1.2.2.1p2 says they live for the whole program); `args()` yields `str(static)` views (`strlen` of each element, read through `char **` inside the binding). On Windows the binding builds the UTF-8 arguments from `GetCommandLineW` once at init, the only init-time allocation. A C host that embeds the program calls the exported `sc_program_init` first, otherwise `args()` is empty.
- `args_from_raw` is the escape hatch for programs whose `main` is `pub extern "C"` or embedded: the caller asserts that the `ptr u8` elements are NUL-terminated and live and unmodified for the whole program (`static`).
- The `main(argc, argv)` form of §2.3 stays available and independent of this module; `args()` gives the same strings.

### 6.2 Environment

```
pub fn env_get(name: str) -> Option(String);
pub fn env_vars() -> Vec((String, String));
pub unsafe fn env_set(name: str, value: str) -> void or IoErr;
pub unsafe fn env_remove(name: str) -> void or IoErr;
```

- `env_get` returns an **owned copy** (C `getenv` returns a pointer that any later `setenv` invalidates). `None` when unset, or when `name` is empty or contains `=` or a NUL byte. It takes the binding's environment lock (`sc_env_lock`), so concurrent `env_get`/`env_vars` calls and calls to `env_set` through this module do not race. Allocates (traps on out-of-memory); O(n) in the environment size. Not a cancellation point.
- `env_vars` snapshots the environment, order unspecified; entries without `=` are skipped.
- `env_set`/`env_remove` mutate process-global state that C and foreign code read without our lock (`getenv`, `execvp` in other threads), and POSIX does not make that race-free. They are therefore `unsafe` (L-os-4): the caller asserts that no other thread reads or writes the environment through any path other than this module during the call. `Err(IoErr)` of kind `InvalidInput` for an empty name or a name containing `=` or NUL, or a value containing NUL. A child process normally needs no mutation: use `Command.env` (`std/process`).
- Availability: `env_get` lowers to C99 `getenv` (`HAS_ENV_READ`); `env_vars`, `env_set`, `env_remove` need the binding (`HAS_ENV`).

### 6.3 Working directory and host queries

```
pub fn cwd() -> String or IoErr;
pub fn set_cwd(path: str) -> void or IoErr;
pub fn exe_path() -> String or IoErr;
pub fn temp_dir() -> String;
pub fn home_dir() -> Option(String);
pub fn pid() -> u32;
pub fn hostname() -> String or IoErr;
pub fn parallelism() -> usize;
```

- `cwd` returns the absolute current directory; `set_cwd` changes it for the whole process (all tasks). A race with another task using a relative path is a logic race, not a memory-safety violation, so both are safe functions. `Err` kinds: `NotFound`, `PermissionDenied`, `NotDirectory`, `InvalidInput` (NUL in `path`).
- `exe_path` is the path of the running executable if the platform can say (`/proc/self/exe`, `_NSGetExecutablePath`, `GetModuleFileNameW`); else `Unsupported`.
- `temp_dir`: `$TMPDIR` (POSIX) or `GetTempPathW` (Windows), falling back to `/tmp`; never fails. `home_dir`: `$HOME` or the user profile directory, `None` when unknown.
- `parallelism` is the number of hardware threads available to the process, at least 1; it is a hint, never an invariant.
- All allocate except `pid` and `parallelism`; none is a cancellation point; all are O(path length).

### 6.4 Termination

```
pub fn exit(code: i32) diverges;
pub fn abort() diverges;
```

- `exit` lowers to C99 `exit(code)`: `atexit` handlers run and C streams are flushed. **It does not return and is declared `diverges`** (`spec/language.md` §6.3, §8.2, Q149): the call is an exit edge with no drop points, and code after it is unreachable. Its body is a trusted foreign call (C `exit`), and the generated C follows it with `sc_trap_unreachable()`. Owner drops, `defer` blocks and `Drop` satisfactions of every live frame are **not** run (as after a trap, §14.4): temporary files owned by a `TempDir`, lock guards and unflushed `BufWriter`s are not released. Prefer returning from `main` when cleanup matters; `exit` is for fatal paths and for the cli helpers.
- `code` is passed through; values outside 0..255 are truncated by the host (implementation-defined, C99 7.20.4.3). In a task other than the main task, `exit` ends the whole process without joining other tasks.
- `abort` is C99 `abort()`, the same termination as a trap without the trap message (`spec/language.md` §14.4).

### 6.5 Signals: the safe design

A C signal handler may do almost nothing (C99 7.14.1.1p5: assign to a `volatile sig_atomic_t`, call `signal`, `abort`, `_Exit`), and the language cannot run arbitrary SafeC code there without breaking its guarantees (a handler could interrupt an allocator or a held lock). Safe code therefore never supplies a handler. The binding installs **its own** handler, which only sets a per-signal flag (a `volatile sig_atomic_t` counter in C99, an atomic where the binding has them) and, where the platform has one, writes one byte to a self-pipe or sets an event to wake a blocked waiter. Programs observe delivery by **polling or waiting**, in ordinary task context:

```
pub fn SignalSet.empty() -> SignalSet;
pub fn SignalSet.with(self: SignalSet, s: Signal) -> SignalSet;
pub fn SignalSet.contains(self: SignalSet, s: Signal) -> bool;
pub fn SignalSet.is_empty(self: SignalSet) -> bool;
pub fn Signals.watch(set: SignalSet) -> Signals or IoErr;
pub fn Signals.pending(self: &Signals) -> SignalSet;
pub fn Signals.take(self: &Signals) -> Option(Signal);
pub fn Signals.wait(self: ^Signals) -> Signal or IoErr;
pub fn Signals.wait_timeout(self: ^Signals, timeout_ms: u64) -> Option(Signal) or IoErr;
pub fn ignore_signal(s: Signal) -> void or IoErr;
pub fn default_signal(s: Signal) -> void or IoErr;
pub fn raise(s: Signal) -> void or IoErr;
```

- `watch(set)` installs the library handler for each signal in `set`, remembering the previous disposition. A signal can be watched by at most one live `Signals`; a second `watch` naming it is `Err` of kind `AlreadyExists`, and nothing is installed. An empty set is `InvalidInput`. A signal not available on the target is `Unsupported`. Dropping a `Signals` restores the previous dispositions (a `Drop` satisfaction; errors are ignored).
- `pending` is a non-destructive read of the flags; `take` atomically clears and returns the lowest-numbered pending signal of the watched set (variant order), or `None`. Delivery is **coalescing**: any number of deliveries between two reads report once. Never blocks, not a cancellation point, safe to call from any task.
- `wait` blocks until a watched signal is pending, takes and returns it. It **is a cancellation point**: inside a cancelled task it returns `Err` of kind `Cancelled` at once (`spec/concurrency.md` §4), and a task blocked in it is woken by the cancellation (the binding's wake object, §9.2). `wait_timeout` returns `Ok(None)` when `timeout_ms` elapses; the timeout is a `u64` of milliseconds so duration literals (`2s`) can be written directly (`spec/language.md` §5). `^Signals` makes the waiter unique.
- `ignore_signal`/`default_signal` set the disposition (`SIG_IGN`, `SIG_DFL`) without running code, so they are safe. `ignore_signal(Signal.Pipe)` is the usual way to turn `SIGPIPE` into an `EPIPE` error; `std/net` and `std/process` pipes already use no-signal send paths and do not need it. Applying either to a signal that a live `Signals` watches is `AlreadyExists`.
- `raise` is C99 `raise` for `Interrupt` and `Terminate`, `kill(getpid(), s)` for the others; used by tests.
- `Signals` is on the closed interior-mutability list (`language.md` §7.2, Q162): `take` clears flags through `self: &Signals`, so its place is never read in a contract, fact or proof. The OS-handle types (`File`, `TcpStream`, `TcpListener`, `UdpSocket`, `Child`) are not on the list: they change only external OS state through `ref`, and their operations are impure calls (`rules.md` C.5).
- Typical use (§10): a `scope` with a child task that does `sigs.wait()` and calls `.cancel()` on the worker tasks, or a loop that polls `sigs.take()` at its own cancellation points.

### 6.6 Signals: the `unsafe` escape hatch

```
pub unsafe fn raw_install(s: Signal, handler: (c_int) -> void) -> RawPrev or IoErr;
pub unsafe fn raw_restore(prev: RawPrev) -> void or IoErr;
```

- `handler` must be a capture-free function value (`spec/language.md` §4.6); it is installed as the C handler for `s`. The caller asserts the C99 7.14.1.1p5 rule for the handler body: it may only call `volatile_write` on a static object of C type `sig_atomic_t` width (`volatile_write`, `spec/language.md` §12.3), call `abort` or `_Exit`; it may not allocate, lock, call `free`, call `drop`, trap, return `Err`, or use any owner. A handler that does is undefined behaviour. The compiler does not check the body.
- `raw_install` on a signal currently watched by a `Signals`, or twice on the same signal without `raw_restore`, is `AlreadyExists`. The handler outlives any scope: after `raw_restore` the handler may still run once if a delivery was already in flight.

### 6.7 Operating-system entropy (**new**, consistency pass)

`std/rand` (Tier 1) declares the requirement `EntropySource(E)` and `EntropyErr` and, by design, never calls the OS (`rand.md` §Seeding, L-rand-1). The source that reads the OS is here:

```
pub struct OsEntropy { }                                                          // zero-state; every value is the same source
pub fn OsEntropy.fill(self: mut(OsEntropy), buf: ^[]u8) -> Result(void, rand.EntropyErr);
satisfy rand.EntropySource(OsEntropy) { const fill = OsEntropy.fill; }
```

`fill` overwrites every byte of `buf` with unpredictable bytes from the platform generator (`getrandom(2)` on Linux, `arc4random_buf` on the BSDs and macOS, `BCryptGenRandom` on Windows, `/dev/urandom` as a fallback; all through `sc_os_entropy`, §9.2) and returns `Err(EntropyErr.Failed)` when the binding reports a failure; it is **never** satisfied by the clock or an address. It is declared only `when (target.HAS_ENTROPY)`, so `Unavailable` is a compile-time absence (E200), not a run-time value. `OsEntropy` is `Copy`, `Zeroable`, `Send`, `Sync`, not an owner. `fill` is not a cancellation point (the platform call returns promptly once the pool is initialised). Used by `fs.TempDir.create` for the random suffix, and by programs for `SplitMix64.from_entropy`/`Pcg32.from_entropy` and `SipHash` keys. The empty struct declaration and the literal `os.OsEntropy{}` need the grammar to accept a field-less struct (L-rand-7).

## 7. Errors

`std/os` adds no error type. Every fallible function returns `IoErr` (`std/io`), classified by the field `IoErr.kind` (§9.2 maps platform errors to the kinds; `IoErr.os` keeps the raw code). The kinds this module produces: `NotFound`, `PermissionDenied`, `AlreadyExists`, `NotDirectory`, `InvalidInput`, `Unsupported`, `Cancelled`, `OutOfMemory`, `Other`. Provided by `std/io` (checked against `io.md`, consistency pass): `IoErr { kind: IoErrKind, os: c_int }` with public fields, `Error` for `IoErr`, and the `IoErrKind` variants `DirectoryNotEmpty`, `TimedOut`, `Unsupported`, `OutOfMemory`, `AddrInUse`, `AddrNotAvailable`, `ConnectionRefused`, `ConnectionReset` (L-os-6, resolved). The wrappers of the hosted modules build `IoErr { kind, os }` directly from the binding's status code and `sc_os_raw_error()` (§9.2 table); `IoErr.from_errno` is not used by them.

Compile-time diagnostics: E400 for `env_set`, `env_remove`, `args_from_raw`, `raw_install`, `raw_restore` outside `unsafe`; E200 for a name gated by an absent capability (§9.3); E300 for a handler that is not `(c_int) -> void`; E014/E016 for a closure passed as `handler` (it must be a function value, `spec/language.md` §4.8).

## 8. Safety

- `unsafe` surface: `env_set`, `env_remove` (race with foreign readers), `args_from_raw` (lifetime and NUL assertions), `raw_install`/`raw_restore` (async-signal-safety of the body).
- Invariants the safe API relies on: the library handler touches only flag storage; `Signals.take` is the only clearing path; the previous dispositions saved by `watch` are restored exactly once by `Drop`; the argument vector is recorded once, in `sc_program_init`, and never mutated.
- Internal `unsafe`: the argument and signal tables are module-private `var` globals (`spec/language.md` §6.4) guarded by atomics and `sc_env_lock`; they contain no `own`.
- No `unsafe satisfy`: `Signals` and `Args` satisfy `Send`/`Sync` structurally (their fields are integers).

## 9. C lowering and platform

### 9.1 What lowers to C99

| Operation | Lowering | Availability |
|---|---|---|
| `args()` | the `argc`/`argv` stored by `sc_os_init` (§6.1) | all hosted targets (`HAS_ARGS`) |
| `env_get` | `getenv`, copied into a `String` | `HAS_ENV_READ` |
| `exit`, `abort`, `raise` (Interrupt/Terminate) | `exit`, `abort`, `raise` | all hosted targets |
| `Signals`, `ignore_signal`, `default_signal` for `Interrupt`/`Terminate` without waiting | `signal()` with a binding handler that increments a `volatile sig_atomic_t` | `HAS_SIGNALS` (C99-only profile: polling only; `wait` and `wait_timeout` poll with `sc_sleep_ms` slices) |
| everything else | `libsafec` platform binding (§9.2) | by capability (§9.3) |

### 9.2 The OS binding contract (shared by `std/os`, `std/fs`, `std/process`, `std/net`, `std/time`)

Mirrors the thread binding of `spec/concurrency.md` §7. The binding is a platform-specific part of libsafec, compiled separately and linked explicitly. The generated code stays C99 and never includes `<unistd.h>`, `<sys/socket.h>`, `<windows.h>` or `<pthread.h>`.

- **Header.** `safec_os.h`, C99, includes only `<stddef.h>` and `<stdint.h>`; every name starts with `sc_` or `SC_`. It defines `SC_OS_ABI` (`1`) and declares `extern const int sc_os_abi_1;`, which every unit using a hosted OS module references, so a binding of another ABI fails at link (E406). The OS binding's object also references the thread binding's `sc_thread_abi_1` (`spec/concurrency.md` §7.1, Q144): an OS binding implies a thread binding, the `single` fallback when nothing else is selected. `safec build --os-binding=posix|windows|stdc|none|PATH` selects it (default: the hosted preset's reference binding, `none` for `--freestanding`; `spec/modules-and-tooling.md` §5, Q158); `stdc` is the C99-only binding (§9.1).
- **Capability macros.** The header defines `SC_HAS_ARGS`, `SC_HAS_ENV_READ`, `SC_HAS_ENV`, `SC_HAS_CWD`, `SC_HAS_SIGNALS`, `SC_HAS_SIGNALS_POSIX`, `SC_HAS_ENTROPY`, `SC_HAS_FS_STDC`, `SC_HAS_FS`, `SC_HAS_SYMLINK`, `SC_HAS_PROCESS`, `SC_HAS_SHELL`, `SC_HAS_CLOCK_MONO`, `SC_HAS_CLOCK_WALL`, `SC_HAS_LOCAL_TZ`, `SC_HAS_NET` (each `0` or `1`). The build exposes them as the `std/target` constants `HAS_ARGS`, `HAS_ENV_READ`, ..., `HAS_NET` (declared in `target.md` §3; L-os-2, resolved).
- **Status and error kinds.** An operation that can fail returns `int`: `SC_OK` (0), or a negative `-SC_E_*` kind from the portable set `SC_E_NOTFOUND`, `SC_E_PERMISSION`, `SC_E_EXISTS`, `SC_E_NOTDIR`, `SC_E_ISDIR`, `SC_E_NOTEMPTY`, `SC_E_INVAL`, `SC_E_INTR`, `SC_E_AGAIN`, `SC_E_TIMEDOUT`, `SC_E_PIPE`, `SC_E_CONNREFUSED`, `SC_E_CONNRESET`, `SC_E_ADDRINUSE`, `SC_E_ADDRNOTAVAIL`, `SC_E_UNSUPPORTED`, `SC_E_NOMEM`, `SC_E_CANCELLED`, `SC_E_OTHER`. `int sc_os_raw_error(void)` returns the platform code (`errno`, `GetLastError`, `WSAGetLastError`) of the calling thread's most recent failure, which the SafeC wrapper stores in `IoErr.os`. `SC_E_CANCELLED` is returned only by cancellable operations (below). The wrapper maps the status to `IoErrKind` (one entry each): `SC_E_NOTFOUND` to `NotFound`, `PERMISSION` to `PermissionDenied`, `EXISTS` to `AlreadyExists`, `NOTDIR` to `NotDirectory`, `ISDIR` to `IsDirectory`, `NOTEMPTY` to `DirectoryNotEmpty`, `INVAL` to `InvalidInput`, `INTR` to `Interrupted`, `AGAIN` to `WouldBlock`, `TIMEDOUT` to `TimedOut`, `PIPE` to `BrokenPipe`, `CONNREFUSED` to `ConnectionRefused`, `CONNRESET` to `ConnectionReset`, `ADDRINUSE` to `AddrInUse`, `ADDRNOTAVAIL` to `AddrNotAvailable`, `UNSUPPORTED` to `Unsupported`, `NOMEM` to `OutOfMemory`, `CANCELLED` to `Cancelled`, `OTHER` to `Other`. This is the table the hosted modules mean by "classified by `IoErr.kind`"; no module maps an unclassified error to `Other` for want of a kind.
- **Cancellation (the hook pattern, Q144).** The binding uses the cancellation hooks of the thread binding (`spec/concurrency.md` §7.4): `sc_task_cancelled`, `sc_task_budget_ms`, `sc_task_on_cancel`/`sc_task_off_cancel` and the per-task slot `sc_task_slot`/`sc_task_slot_dtor`. It owns one **wake object** per task (eventfd/self-pipe, or an event on Windows), created on first use and kept in the task's slot, released by the slot destructor. The wake object is level-triggered and sticky: it is reset at the start of the next operation, not when it fires. An operation documented as cancellable (a) checks `sc_task_cancelled()` and returns `SC_E_CANCELLED` at entry, without touching the OS, as `checkpoint` does; (b) gets or creates the wake object from the slot; (c) registers a hook that signals it with `sc_task_on_cancel`, bailing out with `SC_E_CANCELLED` if that returns `SC_CANCELLED`; (d) waits with `poll`/`WaitForMultipleObjects` on the OS handle **and** the wake object with a timeout of the smaller of the operation's own timeout and `sc_task_budget_ms()`, so `t.cancel()` or a scope timeout wakes it; (e) calls `sc_task_off_cancel()`; and (f) reports `SC_E_CANCELLED` if it was woken by cancellation, never discarding progress: if bytes were already transferred when the flag is seen, it returns the count and the next call reports cancellation. **Fallback when no wake object can be made** (descriptor exhaustion, or the `stdc` profile): the operation polls in slices of at most 50 ms, checking `sc_task_cancelled()` between them. Under the `single` thread binding the hooks never fire from another thread; the budget still bounds timeouts. Outside a `scope` (the main task) there is no flag and the operations never return `SC_E_CANCELLED`. A blocking OS call that cannot be woken (`getaddrinfo`, reads of regular files) is not a cancellation point unless a module says the binding works around it.
- **Strings.** Paths and names cross as `(const uint8_t *p, size_t n)`; the binding copies to a NUL-terminated buffer (stack up to 4096 bytes, else heap; `SC_E_NOMEM` on failure) and on Windows converts UTF-8 to UTF-16 (Q161). The conversion accepts generalized WTF-8: surrogate code points are decoded individually and an adjacent high and low surrogate (for example after a path join) are paired into one scalar value; `SC_E_INVAL` is returned only for bytes that are not generalized UTF-8. An interior NUL is `SC_E_INVAL`.
- **Handles.** An OS handle crosses as `sc_handle_t`, a signed typedef of the width of `ptrdiff_t` (SafeC `isize`; `-1` is invalid). Types with more state use opaque sized storage as in `spec/concurrency.md` §7.2 (`sc_dir_t`, `sc_child_t`, `sc_sigset_t`), all-zero meaning unused.
- **Binding families.** `sc_os_*` (this module, below), `sc_fs_*` (`std/fs` §9), `sc_proc_*` (`std/process` §9), `sc_net_*` (`std/net` §9), `sc_time_*` (`std/time` §9). A module that is not used links nothing.

`std/os` functions of the binding:

| Group | Functions |
|---|---|
| Startup | `void sc_os_init(int argc, char **argv)` (called by `sc_program_init`, last after the GC and thread inits; stores `argc` and `argv`, Q148); `size_t sc_os_argc(void)`; `const uint8_t *sc_os_argv(size_t i, size_t *len)` |
| Environment | `int sc_env_get(const uint8_t *k, size_t kn, uint8_t *buf, size_t cap, size_t *need)` (under `sc_env_lock`); `int sc_env_each(int (*cb)(void *, const uint8_t *, size_t, const uint8_t *, size_t), void *ctx)`; `int sc_env_set(...)`; `int sc_env_remove(...)` |
| Directory and host | `int sc_os_cwd(uint8_t *buf, size_t cap, size_t *need)`; `int sc_os_chdir(const uint8_t *p, size_t n)`; `sc_os_exe_path`, `sc_os_temp_dir`, `sc_os_home_dir` (same buffer protocol); `uint32_t sc_os_pid(void)`; `int sc_os_hostname(...)`; `size_t sc_os_parallelism(void)` |
| Entropy | `int sc_os_entropy(uint8_t *buf, size_t n)` (fills all `n` bytes or fails; `HAS_ENTROPY`) |
| Stream lock (new, requested by `std/log` §9, used by `std/io`) | `void sc_stdio_lock(void)`, `void sc_stdio_unlock(void)`: the process-wide lock around C `stdout`/`stderr` calls (`flockfile` on POSIX, a critical section on Windows, no-ops in the `stdc` binding and under the `single` thread binding); not recursive across tasks, never held across a blocking call; present in every OS binding (no capability flag) |
| Signals | `int sc_sig_watch(unsigned set, int *id)`; `void sc_sig_unwatch(int id)`; `unsigned sc_sig_pending(int id)`; `int sc_sig_take(int id)` (variant index or -1); `int sc_sig_wait(int id, uint64_t timeout_ms, int has_timeout)` (cancellable; returns variant index, `SC_E_TIMEDOUT`, or `SC_E_CANCELLED`); `int sc_sig_ignore(int sig)`, `sc_sig_default(int sig)`, `sc_sig_raise(int sig)`; `int sc_sig_raw_install(int sig, void (*h)(int), void **prev)`; `int sc_sig_raw_restore(int sig, void *prev)` |

Buffer protocol: the function writes at most `cap` bytes and stores the full length in `*need`; the SafeC wrapper grows a `String` and retries.

### 9.3 Capability constants and unavailability

A `pub` function or type of a hosted module whose capability is absent is **not declared**: the module source wraps it in `when (target.HAS_X) { ... }` (`spec/language.md` §3.4). Using it is E200 (unresolved name) with the note "requires `std/target.HAS_X`", at compile time and never as a run-time surprise. A program that must run on both kinds of target writes its own `when (target.HAS_X) { ... } else { ... }`. The capability per module: `args` `HAS_ARGS`; `env_get` `HAS_ENV_READ`; `env_vars`, `env_set`, `env_remove` `HAS_ENV`; `cwd`, `set_cwd`, `exe_path`, `home_dir`, `hostname`, `parallelism`, `temp_dir`, `pid` `HAS_CWD` (the host-query group; one flag); `OsEntropy` `HAS_ENTROPY`; `Signals` and its functions `HAS_SIGNALS`, and the signals other than `Interrupt`/`Terminate` additionally need `HAS_SIGNALS_POSIX` (`watch` of one of them elsewhere is a run-time `Unsupported`, because a `SignalSet` is a value). A freestanding target has every capability false, so `std/os` then exports only `exit`/`abort` when the C library has them, and nothing else.

## 10. Examples

```
use os = include(std/os.sc);
use io = include(std/io.sc);

fn run(sigs: ^os.Signals) -> void or IoErr {
    const r = scope {
        const w = start worker(&cfg);                 // returns void or IoErr, checks checkpoint()
        const s = os.Signals.wait(sigs)?;             // cancellable, returns when SIGINT/SIGTERM arrives
        w.cancel();
        s
    }?;
    return Ok();
}

fn main() -> i32 {
    var sigs = os.Signals.watch(os.SignalSet.empty().with(os.Signal.Interrupt).with(os.Signal.Terminate))
        or else (e) { return 2; };
    for a in os.args() { io.println(a); }
    const home = os.env_get("HOME") or String.new();
    run(^sigs) or else (e) { return 1; };
    return 0;
}
```

## 11. Open questions

- **L-os-1** `main` lowering. **Resolved (Q148):** both `main` forms lower to `int main(int argc, char **argv)` and call `sc_program_init(argc, argv)` first, which calls `sc_os_init` when the OS binding is linked (`language.md` §2.3, §2.4).
- **L-os-2** `std/target` additions. Resolved in consistency pass: `target.md` §3 now declares the capability constants `HAS_ARGS`, `HAS_ENV_READ`, `HAS_ENV`, `HAS_CWD`, `HAS_SIGNALS`, `HAS_SIGNALS_POSIX`, `HAS_ENTROPY`, `HAS_FS_STDC`, `HAS_FS`, `HAS_SYMLINK`, `HAS_PROCESS`, `HAS_SHELL`, `HAS_CLOCK_MONO`, `HAS_CLOCK_WALL`, `HAS_LOCAL_TZ`, `HAS_NET` (one per `SC_HAS_*` macro of §9.2), derived from the selected OS binding (`--os-binding`) as `HAS_THREADS` is from `--thread-binding`; `HOSTED == false` implies all false. Rejected alternative: derive them in `std/os` from `OS` and `HOSTED` (less precise: the `stdc` profile on Linux has `HOSTED` true and no sockets).
- **L-os-3** **Resolved (Q161):** WTF-8 on Windows is permitted, since `str` carries no UTF-8 invariant (`language.md` §4.4); the binding converts back to UTF-16 as generalized WTF-8 (§9.2), so WTF-8 round-trips and lone surrogates survive.
- **L-os-4** `env_set`/`env_remove` as `unsafe` (recommended: POSIX makes it racy) vs safe with only the module lock. Alternative: remove them and rely on `Command.env`.
- **L-os-5** **Resolved (Q149):** `exit` and `abort` are declared `diverges` (`language.md` §6.3); the marker is trusted on the foreign call, no SafeC drops run.
- **L-os-6** `IoErr` extension request to `std/io`. Resolved in consistency pass: `io.md` §3 now has `DirectoryNotEmpty`, `TimedOut`, `Unsupported`, `OutOfMemory`, `AddrInUse`, `AddrNotAvailable`, `ConnectionRefused`, `ConnectionReset` in `IoErrKind`, and no module maps them to `Other` any more (§9.2 table). The rejected alternative, a per-module `OsErr`, would make `?` need `ErrFrom` between every pair of hosted modules (and, by the orphan rule, most of those satisfactions have no legal unit).
- **L-os-9** `OsEntropy` (new §6.7) is the home of OS entropy that `rand.md` L-rand-1 asked for; alternatives: a Tier 3 `std/rand_os` file, or `std/rand` guarded by `when (target.HAS_ENTROPY)`. Recommended: here (this file keeps all platform bindings in one unit); `rand.md` is unchanged.
- **L-os-7** Signal wake granularity in the `stdc` profile: polling at 10 ms slices (recommended) vs rejecting `wait` (compile-time absent) on that profile.
- **L-os-8** Whether `Signal.Child` is exposed at all: with `std/process` reaping children itself (`wait`), a `SIGCHLD` watch can race the binding's own handler. Recommended: reserved to the binding; remove from `Signal`.
