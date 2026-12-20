# std/process: spawning and supervising child processes

Date: 2026-12-05
Status: Candidate (the module file is the full proposal until approved)
Tier: 2 (it allocates: `String`, `Vec`; Q171). Every item except `shell`/`has_shell` is binding-backed (OS family `sc_proc_*`, `spec/bindings.md` §3); importing the module is never E214, using an item without the OS binding is E214 at the call (`shell` needs the target capability `c_stdlib`)
Anchor: `spec/concurrency.md` §4 (cancellation rules for blocking operations) is normative for the cancellation points below
Depends on: `std/rw` (`Reader`, `Writer`, `IoErr`, Q171), `std/os` (binding contract `spec/bindings.md` §3), `std/fs` (the pipe handle operations), `std/str` (`String`), `std/vec` (`Vec`), `std/target`
Replaces: `<stdlib.h>` `system`; POSIX `fork`/`exec*`/`posix_spawn`/`waitpid`/`kill`/`pipe`; Windows `CreateProcess`

## 2. Purpose and scope

`std/process` starts other programs, connects their standard streams, waits for them and ends them. The unit is a **`Command`** (a reusable description of a program invocation) that is turned into a **`Child`** (a running process) by `spawn`, or run to completion by `status` and `output`.

There is **no `fork`**: `fork` in a multi-threaded program (`scope` runs children on threads) has no safe semantics for a language with owners, `Drop` and a thread binding. The only process creation is spawn-and-exec. Not in scope: process groups and sessions, daemonizing, resource limits, `chroot`, `setuid`, job objects, `exec` replacing the current process, pseudo-terminals, and the current process's own identity (`os.pid`).

## 3. Import

```
use process = include(std/process.sc);
```

In scope under `process`: `Command`, `Stdio`, `Child`, `ChildStdin`, `ChildStdout`, `ChildStderr`, `ExitStatus`, `Output`, `shell`, `has_shell`. With no OS binding selected (freestanding) every item stays declared and a use is E214 at the call (`std/os` §9.3). With a selected binding whose `HAS_PROCESS` is false only `shell` and `has_shell` remain (and only with `HAS_SHELL`); the other names are not declared there and any use is E200.

## 4. Types

```
pub enum Stdio { Inherit, Null, Piped }
pub struct Command { prog: String, args: Vec(String), env: Vec(EnvOp), clear_env: bool,
                     dir: Option(String), sin: Option(Stdio), sout: Option(Stdio), serr: Option(Stdio) }
pub struct Child { pub stdin: Option(ChildStdin), pub stdout: Option(ChildStdout),
                   pub stderr: Option(ChildStderr), id: u32, st: sc_child, done: Option(ExitStatus) }
pub struct ChildStdin  { h: isize }
pub struct ChildStdout { h: isize }
pub struct ChildStderr { h: isize }
pub struct ExitStatus { raw: i32, signaled: bool }
pub struct Output { pub status: ExitStatus, pub stdout: Vec(u8), pub stderr: Vec(u8) }
struct EnvOp { key: String, val: Option(String) }          // private
```

- `Stdio`: plain enum, `Copy`, `Zeroable` (`Inherit`), `Eq`, `Send`, `Sync`.
- `Command`: an owner (it holds `String`s and `Vec`s; satisfies `Drop` structurally), not `Copy`, not `Zeroable`. `Send` and `Sync` (all its operations after construction take `&Command`). Not GC-carrying. A `None` stream means "the default of the operation that uses it" (§6.2). Not C-ABI-compatible.
- `Child`: an owner; satisfies `Drop`. `Send` (the handle can move to a supervising task) and not `Sync` (waiting is exclusive). Not `Zeroable`, not `Copy`, not GC-carrying. `stdin`, `stdout`, `stderr` are `pub` so the pipes can be moved out with the prelude `take(^child.stdout)`, which leaves `None`. `st` is the binding's opaque sized storage `sc_child_t` (all-zero = no child). `Drop` closes any pipe still in the struct, then **detaches** the process (§6.3): it neither kills nor waits.
- `ChildStdin`, `ChildStdout`, `ChildStderr`: owners of one pipe end each (`Drop` closes it), `Send`, not `Sync`; lower to `struct { ptrdiff_t h; }`. They satisfy `Writer` and `Reader` respectively (§5).
- `ExitStatus`: `Copy`, `Zeroable` (all-zero is "exited with 0"), `Send`, `Sync`, `PartialEq`/`Eq`. `raw` is the exit code, or the terminating signal number when `signaled`.
- `Output`: an owner (two `Vec(u8)`), not `Copy`, `Send`, `Sync`, `Drop` through its fields.

## 5. Requirements

```
satisfy Writer(ChildStdin)  { const write = ChildStdin.write; const flush = ChildStdin.flush; }
satisfy Reader(ChildStdout) { const read = ChildStdout.read; }
satisfy Reader(ChildStderr) { const read = ChildStderr.read; }
```

Operation shapes are those of `std/rw` (`rw.md` §Requirements; see `std/fs` §5). No other requirement is declared; `ExitStatus` gets `PartialEq` and `Eq` for the two fields.

## 6. Functions and methods

Unless a function says otherwise, `... or IoErr` failures are classified by `IoErr.kind` as in `std/fs` §7. **Cancellation** follows `std/os` §9.2: a cancellation point first checks the task's flag (returns `Cancelled` at once if set), then waits on the OS object and the binding's wake object, and never discards progress. Allocation failure inside the module traps as `box` does.

### 6.1 Building a command

```
pub fn Command.new(program: str) -> Command;
pub fn Command.arg(self: ^Command, a: str);
pub fn Command.args(self: ^Command, a: []str);
pub fn Command.env(self: ^Command, key: str, val: str);
pub fn Command.env_remove(self: ^Command, key: str);
pub fn Command.env_clear(self: ^Command);
pub fn Command.cwd(self: ^Command, dir: str);
pub fn Command.stdin(self: ^Command, s: Stdio);
pub fn Command.stdout(self: ^Command, s: Stdio);
pub fn Command.stderr(self: ^Command, s: Stdio);
```

- Every setter copies its arguments into the command (the `str` need not outlive the call) and returns `void`; they are used as statements on a `var` command. Arguments are separate strings: **no shell parsing, no globbing, no quoting by the caller** (`cmd.arg("a b")` is one argument). `args` appends each element in order.
- `env(k, v)` sets or overrides a variable in the child's environment, which starts as a copy of the parent's (the immutable environment snapshot of `os.env_vars`, Q174) unless `env_clear` was called; `env_remove(k)` removes one. Calls apply in order, a later call wins. **These three are the way to set a child's environment (Q174):** `std/os` has no `env_set`, and the binding builds the child's environment as an explicit block (`env` in `sc_proc_spawn`), never by calling `setenv` in the parent; a change made with `os.c_setenv` is not seen by the snapshot and so not inherited through it. The parent's environment is never modified.
- `cwd(dir)` is the child's working directory, applied in the child before the program starts; a missing or inaccessible directory makes `spawn` fail.
- `stdin`/`stdout`/`stderr` choose where each standard stream goes: `Inherit` (the parent's), `Null` (the platform null device), `Piped` (a pipe the parent holds, §6.3).
- Nothing is validated until `spawn`: an empty program name, a NUL in any string, or an environment key that is empty or contains `=` makes `spawn`/`status`/`output` fail with `InvalidInput`.
- Complexity: O(length) per call, amortised; allocation as for `Vec` growth.

### 6.2 Running

```
pub fn Command.launch(self: &Command) -> Child or IoErr;   // named `launch` (not `spawn`, which is a reserved keyword per grammar.md)
pub fn Command.status(self: &Command) -> ExitStatus or IoErr;
pub fn Command.output(self: &Command) -> Output or IoErr;
```

- `spawn` starts the child and returns at once. Defaults for an unset stream: `Inherit` for all three. The program is looked up with the C library's `execvp` rule on POSIX (a name without `/` is searched in the **parent's** `PATH`, whatever `env` says) and with `CreateProcessW` search on Windows. **Launch failures are reported by `spawn`** (`NotFound`, `PermissionDenied`, a failed `cwd`, an unreadable image), not as an exit status 127: the POSIX binding uses `posix_spawn` where it can report `chdir` and `exec` errors, or `fork`+`exec` with a close-on-exec error pipe. No `fork` of the SafeC process runs user code. In the child: every descriptor other than 0, 1, 2 is closed (all of ours are close-on-exec), the signal mask is cleared, and every signal the parent has caught or set to ignore (including `SIGPIPE`) is reset to its default disposition. `spawn` is not a cancellation point.
- `status` is `spawn` with the streams unset meaning `Inherit`, then `wait`. A stream set to `Piped` is `InvalidInput` (no handle to read it). It **is a cancellation point**: on cancellation it kills the child (`kill_and_wait`, §6.3), returns `Err` of kind `Cancelled`, and leaves no process behind, because it owns the child it started.
- `output` runs the command to completion and captures its streams: unset `stdin` is `Null`, unset `stdout` and `stderr` are `Piped` and collected into `Output`; a stream set to `Inherit` or `Null` leaves the corresponding vector empty; `stdin` set to `Piped` is `InvalidInput`. The two output pipes are read **concurrently** (a wait-for-any loop, §9), so a child that fills one pipe while the parent reads the other cannot deadlock. **Memory is unbounded**: a child that writes without end exhausts memory and traps (L-process-4); use `spawn` and bounded reads for untrusted output. It is a cancellation point with the same kill-and-reap rule as `status`; partial output is discarded on cancellation.

### 6.3 Supervising a child

```
pub fn Child.id(self: &Child) -> u32;
pub fn Child.wait(self: ^Child) -> ExitStatus or IoErr;
pub fn Child.try_wait(self: ^Child) -> Option(ExitStatus) or IoErr;
pub fn Child.wait_timeout(self: ^Child, timeout_ms: u64) -> Option(ExitStatus) or IoErr;
pub fn Child.wait_output(self: Child) -> Output or IoErr;
pub fn Child.kill(self: ^Child) -> void or IoErr;
pub fn Child.terminate(self: ^Child) -> void or IoErr;
pub fn Child.kill_and_wait(self: ^Child) -> ExitStatus;
pub unsafe fn Child.from_raw(pid: u32) -> Child;
```

- `id` is the OS process id (positive; valid until the child is reaped).
- `wait` closes the child's `stdin` pipe first (a child waiting for end of input would otherwise wait forever, as with C `pclose`) and blocks until exit. It **is a cancellation point**: on cancellation it returns `Err(Cancelled)` and **leaves the child running and unreaped**, so the caller can still `kill_and_wait` it. After a successful `wait` the status is cached: another `wait`/`try_wait` returns it again and the OS is not asked twice.
- `try_wait` never blocks and is not a cancellation point: `Ok(None)` while running. `wait_timeout(ms)` is `wait` with a bound; `Ok(None)` on timeout (the child keeps running), `Err(Cancelled)` as for `wait`. The timeout is `u64` milliseconds so duration literals work (`child.wait_timeout(5s)`, `spec/language.md` §5; a `Duration` is passed as `d.as_ms_ceil()`, `std/time`). **Timeout conventions (Q173):** `wait_timeout(0)` polls once like `try_wait` (it never means "forever"), no value (`u64::MAX` included) means "forever", and waiting without a limit is the separate operation `wait`. `wait_timeout` is a cancellation point.
- `wait_output` consumes the `Child`: it closes `stdin`, reads whatever pipes are still present (as in `output`), waits, and returns. A cancellation point; on cancellation it kills and reaps the child as `status` does (it owns the child now).
- `kill` sends the forced-termination signal (`SIGKILL`; `TerminateProcess` on Windows) and returns without waiting. `Ok` when the child had already exited and was reaped (a no-op), so it is idempotent; `terminate` requests an orderly end (`SIGTERM`; on Windows the same as `kill`). Neither is a cancellation point. A killed child still needs a `wait` (or detach) to be reaped.
- `kill_and_wait` is `kill` followed by a wait that **ignores cancellation** (a `SIGKILL`ed process ends in bounded time): the cleanup primitive for `defer` blocks and cancelled tasks, where `wait` would return at once. It returns the final status, or the cached one when the child was already reaped (so it is safe to leave in a `defer` after a successful `wait`).
- **`Drop` and scope exit.** A `Child` is not a task, and `scope` does not know about it (`spec/concurrency.md` §4). Dropping a `Child` closes its pipes and **detaches** it; `drop` never blocks and never kills. The process keeps running. On POSIX the OS binding records the detached pid and reaps it with `waitpid(pid, WNOHANG)` on every later call into the process module and at `Command.spawn`, so a detached child that has exited is collected by the next such call (no zombie accumulates beyond that point; `spec/bindings.md` §3.3); on Windows detaching closes the process and thread handles. The lint **`unwaited_child`** (`warn`) reports a `Child` that is dropped without `wait`, `kill_and_wait` or `wait_output`; a program that starts a daemon on purpose sets `--lint unwaited_child=allow` (`spec/modules-and-tooling.md` §3). To tie a child's life to a scope, write `defer { child.kill_and_wait(); }` immediately after `spawn`, or use `status`/`output`, which are cancellation-aware.
- Pipe I/O (`ChildStdin.write`, `ChildStdout.read`, `ChildStderr.read`):

```
pub fn ChildStdin.write(self: ^ChildStdin, data: []u8) -> usize or IoErr;
pub fn ChildStdin.flush(self: ^ChildStdin) -> void or IoErr;
pub fn ChildStdin.close(self: ChildStdin) -> void;
pub fn ChildStdout.read(self: ^ChildStdout, buf: ^[]u8) -> usize or IoErr;
pub fn ChildStderr.read(self: ^ChildStderr, buf: ^[]u8) -> usize or IoErr;
```

  `read` returns `Ok(0)` when the child closed the pipe. Writing to a pipe whose reader has exited returns `Err` of kind `BrokenPipe`; the binding never lets `SIGPIPE` reach the program (it masks it around the write). `read` and `write` are cancellation points (a pipe is a non-regular file, `std/fs` §6.2). `flush` is a no-op (no buffer). `close` consumes the end (also what `Drop` does); closing `stdin` is how a child sees end of input.

### 6.4 Status

```
pub fn ExitStatus.success(self: ExitStatus) -> bool;
pub fn ExitStatus.code(self: ExitStatus) -> Option(i32);
pub fn ExitStatus.signal(self: ExitStatus) -> Option(i32);
```

`success` is "exited normally with code 0". `code` is `Some` only for a normal exit; `signal` is `Some` only when a signal ended the process (POSIX; never on Windows, where an abnormal end is reported as an exit code such as `0xC0000005`). A process that exits with code `n` and one killed by signal `n` are different values.

### 6.5 The shell (C99)

```
pub fn has_shell() -> bool;
pub fn shell(cmd: str) -> ExitStatus or IoErr;
```

`has_shell` is `system(NULL) != 0`; `shell` runs `cmd` through the host command interpreter (C99 `system`, 7.20.4.6) and waits. A NUL in `cmd` is `InvalidInput`; a return of `-1`-class failure is `Other`. The status decoding is the binding's (POSIX: `WIFEXITED`/`WIFSIGNALED`; Windows: the value is the exit code); the `stdc` binding, which has only C99, takes the raw value as the exit code and `signaled == false` (implementation-defined by C99). It is **not** a cancellation point (a blocking `system` call cannot be woken) and not interruptible by the scope timeout; it blocks the thread until the command ends. It is safe in the memory sense but is a shell-injection hazard when `cmd` includes untrusted text: build commands with `Command` and separate arguments instead.

## 7. Errors

No new error type: everything returns `IoErr` (`std/rw`, `spec/bindings.md` §3.2 status mapping, `std/fs` §7). Kinds produced: `NotFound` (program or `cwd` missing), `PermissionDenied`, `InvalidInput` (NUL, empty program, `Piped` where unusable), `BrokenPipe`, `Cancelled`, `TimedOut` is **not** produced (timeouts return `Ok(None)`), `Unsupported` (an attribute the platform cannot honour), `OutOfMemory`, `Other`.

Diagnostics: E214 on a use while the OS binding is not selected (Q171); E200 on a target whose selected binding lacks `HAS_PROCESS`/`HAS_SHELL`; E001/E002 for using a `Child` after `wait_output(child)` consumed it or while `^child` is borrowed by `wait`; E300 for a `Duration` passed as `timeout_ms`; E013 for `gc(Child)` (needs a drop); E304 for sharing `&Child` between tasks (`Child` is not `Sync`; moving a `Child` or a pipe end into a task is allowed).

## 8. Safety

Public API is safe. The `unsafe` surface is `Child.from_raw(pid: u32) -> Child` (`unsafe`, POSIX only): wraps an existing child of this process as a `Child`; the caller asserts that this process is its parent and no other code will `waitpid` it. Invariants relied on: the binding owns the `sc_child_t` and reaps each child exactly once (`wait`, `kill_and_wait` or detach); pipe handles are closed exactly once (`Drop` or `close(self)`); the binding **never calls `waitpid(-1)`** and never installs a `SIGCHLD` handler visible to the program, so unrelated children (from foreign code) are untouched; `os.Signal` has no `Child` member (Q174, L-os-8), so no `Signals` watch interferes. No `unsafe satisfy`: `Send`/`Sync` are structural.

## 9. C lowering and platform

Only `shell`/`has_shell` lower to core C99 (`system`, `<stdlib.h>`). Everything else needs the `posix` or `windows` OS binding (`std/os` §9.2) and `HAS_PROCESS`; freestanding (no OS binding selected) every item stays declared and a use is E214 at the call; with a selected binding whose `HAS_PROCESS` is false (such as `stdc`) the module leaves only `shell` (when the C library has `system`) and `has_shell`. The generated code includes none of `<unistd.h>`, `<sys/wait.h>`, `<spawn.h>`, `<windows.h>`.

```
typedef struct { const uint8_t *p; size_t n; } sc_bytes;
typedef struct { sc_bytes prog; const sc_bytes *argv; size_t argc;          // argv[0] is NOT the program: the binding supplies it
                 const sc_bytes *env; size_t envc;                          // "k=v" entries, final environment
                 sc_bytes dir; int has_dir; int stdio[3]; } sc_proc_spec;  // SC_STDIO_INHERIT | NULL | PIPED
int  sc_proc_spawn(const sc_proc_spec *spec, sc_child_t *c, sc_handle_t pipes[3], uint32_t *pid);
int  sc_proc_wait(sc_child_t *c, uint64_t timeout_ms, int has_timeout, int cancellable, int *raw, int *signaled);
int  sc_proc_try_wait(sc_child_t *c, int *done, int *raw, int *signaled);
int  sc_proc_kill(sc_child_t *c, int force);
void sc_proc_detach(sc_child_t *c);
int  sc_io_wait_any(const sc_handle_t *hs, size_t n, uint64_t timeout_ms, int has_timeout, size_t *ready);
int  sc_proc_system(const uint8_t *cmd, size_t n, int *raw);               // C99 system() wrapper
```

`sc_child_t` is the opaque sized storage of `std/os` §9.2 (pid or process `HANDLE`, state; all-zero = no child). `sc_proc_wait` with `cancellable` set waits for the child **or** the task's wake object (`pidfd_open` + `poll` on Linux; a short polling loop of `waitpid(pid, WNOHANG)` with a wake-object wait elsewhere; `WaitForMultipleObjects` on Windows); with `cancellable` clear it ignores the flag (`kill_and_wait`). Pipe reads and writes go through `sc_fs_read`/`sc_fs_write` of `std/fs` §9 (`cancellable = 1`, the pipes are non-regular), so there is one cancellable-I/O mechanism. `sc_io_wait_any` (shared with `std/net`) returns the index of the first readable handle, `SC_E_TIMEDOUT`, or `SC_E_CANCELLED`; pipe ends are created non-blocking in the parent, so a read after readiness never blocks. On Windows the binding quotes arguments by the `CommandLineToArgvW` rules, which the target program may reinterpret (`.bat`/`.cmd` files go through `cmd.exe`, which re-parses `%`, `^`, `&`: arguments for those are rejected with `InvalidInput` when they contain such metacharacters, L-process-5).

## 10. Examples

```
use process = include(std/process.sc);
use io = include(std/io.sc);

fn git_head() -> String or IoErr {
    var c = process.Command.new("git");
    c.arg("rev-parse"); c.arg("HEAD");
    c.cwd("/src/repo");
    const out = c.output()?;
    if !out.status.success() { return Err(IoErr { kind: IoErrKind.Other, os: 0 }); }
    return Ok(String.from_bytes(out.stdout[..]));
}

fn filter(input: []u8) -> Vec(u8) or IoErr {
    var c = process.Command.new("sort");
    c.stdin(process.Stdio.Piped);
    c.stdout(process.Stdio.Piped);
    var child = c.launch()?;
    defer { child.kill_and_wait(); }                    // ties the child to this function, even when cancelled
    var sin = take(^child.stdin) or else { return Err(IoErr { kind: IoErrKind.Other, os: 0 }); };
    var sout = take(^child.stdout) or else { return Err(IoErr { kind: IoErrKind.Other, os: 0 }); };
    const r = scope {
        const w = start write_then_close(sin, input);   // consumes sin: closing it ends the child's input
        var buf = Vec(u8).new();
        read_all(^sout, ^buf)?;
        buf
    }?;
    child.wait()?;
    return Ok(r);
}
```

## 11. Open questions

- **L-process-1** **Resolved (group C):** dropping a `Child` detaches and never blocks; the binding reaps recorded pids with `waitpid(pid, WNOHANG)` on later process-module calls and at `spawn` (Windows: handles closed); lint `unwaited_child`. Original question: `Drop` of a `Child`: detach (this file, like Rust and Go) vs kill-on-drop vs trap-if-running. Detach avoids killing a daemon the program meant to start; `kill_and_wait` plus `defer` gives the strict form. Recommended: detach, with a lint `unwaited_child` (`warn`) on a `Child` dropped without `wait`/`kill_and_wait`/`wait_output`.
- **L-process-2** `timeout_ms: u64` parameters vs `Duration`. Resolved in consistency pass: `u64` milliseconds named `timeout_ms`, the library-wide convention (`lib/README.md` Conventions; `std/time` §Timeout convention), consistent with the literals and `sleep` (`spec/language.md` §5; `std/time` L-time-1). Revisit only if the prelude moves to `Duration`. **Resolved (Q173):** `timeout_ms: u64` is kept; `0` polls, nothing means "forever", the untimed operation is separate, and `as_ms_ceil()` is the saturating bridge.
- **L-process-3** A structured-concurrency integration: a `scope`-owned child (`scope.child(cmd)`) that is killed when the scope cancels. Needs language support (`start` of an external process); deferred. The `defer` pattern is the v1 answer. **Resolved (Q175):** the cancellation behaviour is now normative and stays as written (`spec/bindings.md` §3.4): `status`, `output` and `wait_output` kill and reap the child on cancellation, `wait` leaves it running, `try_wait`, `kill`, `terminate` and `spawn` are not cancellation points; a scope-owned child is not part of v1.
- **L-process-4** **Resolved (group C):** `output_max` is accepted, for v1.1. `output` memory bound: add `output_max(self: &Command, max: usize) -> Output or IoErr` that kills the child and returns an error past `max`. Recommended for v1.1.
- **L-process-5** **Resolved (group C):** reject batch-file metacharacters with `InvalidInput`. Windows argument safety: reject metacharacters for batch files (this file) vs pass through and document (Rust's historical hazard). Recommended: reject.
- **L-process-6** **Deferred (group C):** process groups and job control are out of v1. Process groups/job control (kill the whole tree on cancel): `Command.new_group(true)` plus `Child.kill_tree`. Deferred; POSIX `setsid`/`killpg` and Windows job objects differ enough to need their own design.
- **L-process-7** **Resolved (group C):** show the two-task pattern in the examples only; no `read_both` in v1. Reading `stdout` and `stderr` of a spawned child concurrently without `output` needs two tasks (above) or a wait-for-any reader; a `Child.read_both(cb)` helper may be worth adding. Recommended: show the two-task pattern in the examples only.
- **L-process-8** **Deferred (group C):** `Command.stdin(Stdio.File(...))` needs an owning `Stdio`; the `IoErrKind` part is resolved in the consistency pass. `IoErrKind` has `BrokenPipe`, `Cancelled` and (since the consistency pass, `std/os` L-os-6, resolved) `TimedOut`, `Unsupported`, `OutOfMemory`; and `Command.stdin(Stdio.File(fs.File))` (redirect to a file) is a natural extension that needs `Stdio` to carry an owner (`Stdio` would stop being `Copy`); deferred.
