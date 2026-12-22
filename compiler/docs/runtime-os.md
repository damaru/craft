# OS binding runtime reference

Date: 2026-12-18. Status: descriptive companion to `compiler/docs/runtime.md`
and `spec/bindings.md` §3. It records how the two OS bindings under
`compiler/runtime/os/` implement the portable status scheme, the wake object,
path and string conversion, and the C99-only `stdc` profile. Where this file
and `spec/bindings.md` differ, the spec governs.

The OS bindings have one public header, `runtime/include/craft_os.h`, and one
source file per public function. `mk/runtime.mk` builds:

| Archive | Source directory | Flags beyond `RTFLAGS` |
|---|---|---|
| `libsc_os_posix.a` | `runtime/os/posix/*.c` | `-D_DEFAULT_SOURCE -Iruntime/os/posix -Iruntime/thread/single` |
| `libsc_os_stdc.a` | `runtime/os/stdc/*.c` | `-Iruntime/os/stdc -Iruntime/thread/single` |

Each archive also compiles `sc_os_abi.c` (`sc_os_abi_1`, `SC_OS_ABI = 1`) and
references `sc_thread_abi_1` so a mismatched OS/thread binding pair fails at
link (`spec/bindings.md` §1.2, §3.1). A binding archive contains only the
functions its profile provides; because the build is one function per object,
a program pulls only the objects it references.

## 1. Status mapping

Every fallible function returns `int`: `SC_OK` (0) or a negative `-SC_E_*`
code. `SC_E_*` values live in `craft_os.h` and follow the table of
`spec/bindings.md` §3.2; the wrapper maps them to `IoErrKind` there.
`sc_os_raw_error()` returns the calling thread's `errno` after a failure.
Functions set `errno` for the platform error they report and restore it when
they succeed after using it internally.

The POSIX binding maps `errno` to a status in `sc_errmap.c`:

| POSIX `errno` | Status | POSIX `errno` | Status |
|---|---|---|---|
| `0` | `SC_OK` | `ENOMEM` | `-SC_E_NOMEM` |
| `ENOENT`, `ESRCH` | `-SC_E_NOTFOUND` | `ETIMEDOUT` | `-SC_E_TIMEDOUT` |
| `EACCES`, `EPERM` | `-SC_E_PERMISSION` | `EPIPE` | `-SC_E_PIPE` |
| `EEXIST` | `-SC_E_EXISTS` | `ECONNREFUSED` | `-SC_E_CONNREFUSED` |
| `ENOTDIR` | `-SC_E_NOTDIR` | `ECONNRESET`, `ECONNABORTED` | `-SC_E_CONNRESET` |
| `EISDIR` | `-SC_E_ISDIR` | `EADDRINUSE` | `-SC_E_ADDRINUSE` |
| `ENOTEMPTY` | `-SC_E_NOTEMPTY` | `EADDRNOTAVAIL` | `-SC_E_ADDRNOTAVAIL` |
| `EINVAL`, `ENAMETOOLONG`, `EILSEQ` | `-SC_E_INVAL` | `ENOTSUP`, `EOPNOTSUPP`, `ENOSYS` | `-SC_E_UNSUPPORTED` |
| `EINTR` | `-SC_E_INTR` | `ECANCELED` | `-SC_E_CANCELLED` |
| `EAGAIN`, `EWOULDBLOCK`, `EINPROGRESS` | `-SC_E_AGAIN` | anything else | `-SC_E_OTHER` |

`sc_os_raw_error()` still reports the original platform code, so the Craft
`IoErr.os` field can preserve it even when the status is only `SC_E_OTHER`.
Input validation errors (interior NUL, invalid buffer protocol arguments,
invalid signal ids) return `-SC_E_INVAL` and set `errno = EINVAL` where the
corresponding source does so.

### Strings and the buffer protocol

Byte strings cross the binding as `(const uint8_t *p, size_t n)`. On POSIX a
path is copied by `sc_pathz.c` into a NUL-terminated C string: the copy uses a
4096-byte stack buffer when it fits and `malloc` otherwise, an interior NUL
or a NULL pointer with a nonzero length is `-SC_E_INVAL`, and allocation
failure is `-SC_E_NOMEM`. The property and path helpers (`sc_os_cwd`,
`sc_os_hostname`, `sc_os_exe_path`, `sc_os_temp_dir`, `sc_os_home_dir`, and
the `sc_fs_readlink`/`sc_fs_realpath` queries) use the buffer protocol of
`spec/bindings.md` §3.3: they write at most `cap` bytes into `buf` and always
store the full length in `*need`. Calling with `buf == NULL && cap == 0`
queries the length; `buf == NULL && cap > 0` or `need == NULL` is
`-SC_E_INVAL`. Truncation copies the prefix and still reports the full length
without writing past `cap`. Callers grow and retry based on `*need`.

## 2. Wake object and cancellation

The POSIX binding implements the cancellation pattern of
`spec/bindings.md` §3.4 with a per-task wake object in the task slot
(`sc_task_slot()`), created lazily by `sc_wake_get()` and released by the slot
destructor `sc_wake_destroy`:

```c
struct sc_wake {
    int fd;    /* eventfd (Linux), or read end of a self-pipe */
    int wfd;   /* -1 for eventfd, write end of the self-pipe */
};
```

On Linux the wake object is an `eventfd` with `EFD_NONBLOCK | EFD_CLOEXEC`;
elsewhere it is a non-blocking `O_CLOEXEC` self-pipe. Both kinds are
level-triggered and sticky: signalling writes one byte or `uint64_t` value 1,
and resetting drains whatever is readable at the start of the next operation.
The object is not reset when it fires; a waiter that sees it reports
cancellation and the next operation starts with a clean object.

A cancellable wait (`sc_wake_wait` for one descriptor, `sc_wake_poll` for an
array) follows the pattern directly:

1. check `sc_task_cancelled()` at entry and return `-SC_E_CANCELLED` before
   touching the OS;
2. obtain the task's wake object (or use the polling fallback if none could
   be created);
3. reset the wake object and register `sc_wake_signal` with
   `sc_task_on_cancel`, returning `-SC_E_CANCELLED` if that call reports the
   flag already set;
4. compute the wait deadline from the operation's own timeout and the task's
   budget (`sc_task_budget_ms()`), and `poll` on the input descriptors **and**
   the wake descriptor;
5. unregister the hook with `sc_task_off_cancel()`;
6. report `-SC_E_CANCELLED` when woken by cancellation, or the ready index and
   revents when an input descriptor became ready.

If no wake object can be created (for example descriptor exhaustion) the same
routine polls in slices of `SC_OS_POLL_INTERVAL_MS` (default 10 ms, overridable
with `-DSC_OS_POLL_INTERVAL_MS=...`), checking `sc_task_cancelled()` between
slices. Under the `single` thread binding the hooks never fire from another
thread and the wait only advances on the real timeout and budget. The binding
also uses the same slice constant for the `stdc` signal polling described in
§4. The cancellation points themselves are the list of
`spec/bindings.md` §3.4 (signal wait, cancellable pipe/file reads and writes
on non-regular files, socket operations, child wait/output, and the
best-effort `net.resolve` helper under a parallel thread binding).

Directory and child opaque storage (`sc_dir_t`, `sc_child_t`, `sc_sigset_t`)
is statically sized through `craft_os_conf.h` (`SC_DIR_SIZE`, `SC_CHILD_SIZE`,
`SC_SIGSET_SIZE`) with an alignment member; all-zero bytes mean "unused". The
POSIX internals cast the bytes to `struct sc_dir_impl` / `struct sc_child_impl`
and compile-time checks ensure those structs fit.

## 3. Generalized WTF-8 notes

The Craft string type carries arbitrary bytes and does not require UTF-8
(`spec/language.md` §4.4). The binding contract is the generalized WTF-8 rule
of `spec/bindings.md` §3.3:

- **POSIX** passes byte strings through unchanged in both directions. Paths
  and environment entries are opaque bytes apart from the NUL terminator rule
  enforced by `sc_pathz`: an interior NUL is `-SC_E_INVAL`. The environment
  snapshot copies bytes verbatim and keeps names and values as separate
  `(pointer, length)` pairs.
- **Windows** (a later binding of the same header) converts at the boundary:
  inputs accept generalized WTF-8, where a surrogate code point may appear
  encoded individually and an adjacent high/low surrogate pair is decoded as
  one scalar value, and lone surrogates survive a round trip. Outputs
  (arguments, paths, names) are emitted as WTF-8 so unpaired surrogates remain
  representable. Bytes that are not generalized WTF-8 are `-SC_E_INVAL`.
  POSIX needs no conversion and never rejects valid byte strings for encoding
  reasons.
- **Environment snapshot.** `sc_os_init` captures the process environment once
  into binding-owned immutable storage (`envsnap.c` on POSIX). `sc_env_get`
  and `sc_env_each` read only that snapshot, allocate nothing per call, and
  return pointers that live for the whole program. `sc_env_set` and
  `sc_env_remove` are the `unsafe` escape hatch: they change the C environment
  (`setenv`/`unsetenv`) and are invisible to the snapshot, as the spec
  requires.
- **Arguments.** `sc_os_init` stores `argc`/`argv` verbatim (C99 5.1.2.2.1p2);
  `sc_os_argv` returns views into those strings with their lengths, never
  copies them, and returns NULL for out-of-range indices. On Windows the
  conversion produces the WTF-8 argument array once at init.

## 4. The `stdc` profile

The `stdc` binding is the C99-only OS profile for hosted targets whose C
library lacks POSIX facilities. Its capability constants in
`runtime/os/stdc/craft_os_conf.h` are:

| Capability | Value | Notes |
|---|---|---|
| `SC_HAS_ARGS` | 1 | `sc_os_init` stores `argc`/`argv` verbatim |
| `SC_HAS_ENV_READ` | 1 | `sc_env_get` calls C99 `getenv` |
| `SC_HAS_ENV` | 0 | no portable environment enumeration |
| `SC_HAS_CWD` | 0 | no `cwd`, `chdir`, `exe_path`, `temp_dir`, `home_dir`, `pid`, `hostname`, `parallelism` |
| `SC_HAS_SIGNALS` | 1 | `signal()`, variant polling |
| `SC_HAS_SIGNALS_POSIX` | 0 | only `Interrupt` (`SIGINT`) and `Terminate` (`SIGTERM`) |
| `SC_HAS_ENTROPY` | 0 | profile supplies `sc_os_entropy` through the platform hook when the target enables `entropy = hook` |
| `SC_HAS_FS_STDC` | 1 | stream-only `std/fs` subset; no `sc_fs_*` functions in this archive |
| `SC_HAS_FS` | 0 | no POSIX file/directory binding |
| `SC_HAS_SYMLINK` | 0 | absent |
| `SC_HAS_PROCESS` | 0 | only `sc_proc_system` exists |
| `SC_HAS_SHELL` | 1 | `sc_proc_system` calls C99 `system` |
| `SC_HAS_CLOCK_MONO` | 0 | no monotonic clock wrapper |
| `SC_HAS_CLOCK_WALL` | 1 | `sc_time_wall` uses C99 `time()` |
| `SC_HAS_LOCAL_TZ` | 0 | absent |
| `SC_HAS_NET` | 0 | no sockets |

Behaviour of the functions it provides:

- **Arguments and environment.** `sc_os_init`, `sc_os_argc`, `sc_os_argv`
  match the POSIX binding. There is no environment snapshot; `sc_env_get`
  validates the key exactly as POSIX does, copies it into a 256-byte stack
  buffer (heap above that), calls `getenv`, and returns a view of the C
  string. `sc_env_each` returns `-SC_E_UNSUPPORTED` because C99 has no portable
  environment enumeration.
- **Signals.** `sc_sig_watch` accepts the bits for `SIGINT` and `SIGTERM`;
  other valid variant bits (for example `Hangup`) return `-SC_E_UNSUPPORTED`
  immediately, out-of-range bit masks or an empty set are `-SC_E_INVAL`, and
  an overlapping live watch is `-SC_E_EXISTS`. The installed C handler records
  the delivered variant in a coalescing pending bitset and re-arms the
  disposition with `signal`, because C99 permits the disposition to reset to
  `SIG_DFL` on delivery. `sc_sig_pending` reads the bitset masked by the
  watch's set, `sc_sig_take` clears and returns the lowest pending variant,
  and `sc_sig_unwatch` restores the remembered previous dispositions and clears
  the watch. `sc_sig_wait` is the polling fallback of §2: it checks
  cancellation at entry and between slices, takes an already pending signal,
  and otherwise advances in `SC_OS_POLL_INTERVAL_MS` slices (default 10 ms,
  `poll_interval_ms` in the target configuration) by spending bounded
  `clock()` CPU time until the requested timeout elapses, returning
  `-SC_E_TIMEDOUT` (a zero timeout polls once and immediately times out).
  `SC_E_CANCELLED` is returned only if cancellation is observable.
  `sc_sig_ignore` and `sc_sig_default` set `SIG_IGN` and `SIG_DFL` for the two
  supported variants, rejecting a watched or raw-held signal with
  `-SC_E_EXISTS`; `sc_sig_raise` sends the variant with C99 `raise` and
  `sc_sig_raw_install`/`sc_sig_raw_restore` swap the C handler with the same
  watched/raw exclusivity, restoring the previous disposition through
  `signal()`.
- **Wall clock.** `sc_time_wall` uses C99 `time()`: whole seconds with
  `nanos == 0` and a reported resolution of one second (`res_ns =
  1000000000`), and `-SC_E_INVAL` for NULL output pointers. Its failure path
  reports the epoch rather than trapping.
- **Shell.** `sc_proc_system` copies the command into a NUL-terminated buffer
  (stack or heap), rejects an interior NUL with `-SC_E_INVAL`, and forwards
  to C99 `system`. The C99 return value is passed through in `*raw` and the
  profile never reports `signaled`; its encoding beyond failure versus success
  is implementation-defined by C99. `-1` from `system` maps to `-SC_E_OTHER`.
- **Entropy.** `sc_os_entropy` rejects NULL with a nonzero length
  (`-SC_E_INVAL`, `errno = EINVAL`), returns `SC_OK` for length zero, and
  otherwise forwards to the platform hook `sc_platform_entropy` declared in
  `craft_platform.h` (bindings.md §6.3). The hook is supplied by the program or
  support package when the target selects `entropy = hook`; its negative
  status is returned unchanged.
- **stdio lock.** `sc_stdio_lock` and `sc_stdio_unlock` are no-ops in this
  profile (bindings.md §3.5).

## 5. Testing

`tests/runtime/test_posix_os.c` exercises the POSIX startup arguments,
immutable environment snapshot and escape hatch, cwd/chdir error kinds,
hostname/temp/home queries through the buffer protocol, pid, parallelism,
entropy error paths and the stdio lock. `tests/runtime/test_stdc_os.c` checks
the profile capability surface, arguments, live `getenv`, signal watching and
polling timeouts, wall clock, `system` error paths, and entropy hook
forwarding with a test-supplied hook. `tests/runtime/test_posix_link.sh` links
a one-function program against `libsc_os_posix.a` and inspects the linker map
to confirm that exactly the referenced function's object is pulled. All
runtime tests build with the sanitizer archives under `$(B)/rt-san/` and are
run by `make -C compiler test-rt` (`test-rt-core`, `test-rt-os`).
