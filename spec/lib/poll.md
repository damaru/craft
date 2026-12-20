# std/poll: readiness multiplexing with a cancellable `Poller`

Date: 2026-12-20
Status: Candidate (proposal; this file is the module specification)
Tier: 2 (binding-backed: `sc_poll_wait`, `spec/bindings.md` §3.8). Importing the
module is never E214; using a binding-backed operation requires the OS binding
(`HAS_NET`/hosted), like the other `sc_*` families.
Anchor: `spec/proposals/concurrency-io-readiness-and-deadlines.md` (adopted);
`spec/concurrency.md` §4 (cancellable operations).
Depends on: none at the SafeC level (the module deliberately keeps its error
type local so it can be imported by freestanding code for the flat `wait`).
Replaces: `poll(2)`/`WSAPoll`/`epoll`/`kqueue` loops in user code.

## Purpose and scope

`std/poll` wraps the OS readiness multiplexer with a token-based `Poller`.
`Poller` stores a set of registered descriptors (`PollFd`) and tokens and
returns the ready ones as `PollEvent` values. It supports the common
`Poller.wait(out, timeout)` shape with an `Option(u64)` timeout, so `None`
waits without a deadline and `Some(ms)` waits at most `ms` milliseconds.

The flat `wait(fds, timeout_ms)` surface predates `Poller` and is preserved:
it maps one `PollFd` array directly to `sc_poll_wait` and returns the count of
ready descriptors (`0` on timeout, `< 0` on error).

**Cancellation.** `Poller.wait` is a cancellation point: a task blocked in it
wakes with `Cancelled` when its scope deadline or cancel fires. On the POSIX
binding, `sc_poll_wait` waits on the descriptors plus the task wake object and
registers the cancel hook, returning `-SC_E_CANCELLED` (`-18`) when woken by
cancellation; `Poller.wait` maps that status to `PollErrKind.Cancelled`. The
`stdc` profile falls back to `poll_interval_ms` slices checking
`sc_task_cancelled()` between them (the same fallback used when no wake object
can be allocated). The flat `wait` surface returns the negative status directly.

## Import

```
use poll = include(std/poll.sc);
```

Qualified: `poll.Poller`, `poll.PollEvent`, `poll.PollFd`, `poll.Interest`,
`poll.PollErr`, `poll.PollErrKind`, `poll.wait`.

## Types

```
pub struct PollFd { pub handle: i64, pub events: u32, pub revents: u32 }
pub struct Interest { pub readable: bool, pub writable: bool }
pub struct PollEvent { pub token: u64, pub readable: bool, pub writable: bool, pub closed: bool }
pub enum PollErrKind { NotFound, NoSpace, Cancelled, Other }
pub struct PollErr { pub kind: PollErrKind, pub os: i32 }
pub struct Poller { ... }  // owns up to 256 registrations
```

Constants: `POLL_IN = 1`, `POLL_OUT = 2`, `POLL_ERR = 4`, `POLL_HUP = 8`
(the same bit values as `safec_poll.h`), and the `Interest` values `READABLE`,
`WRITABLE`, `READ_WRITE`.

`PollFd.handle` is the OS descriptor (`intptr_t`), `events` is a mask of
`POLL_*` bits and `revents` receives the ready mask. `PollEvent.token` is the
token passed to `Poller.register`/`modify`; `readable` is set when `POLL_IN`
reported, `writable` when `POLL_OUT` reported, and `closed` when `POLL_HUP` or
`POLL_ERR` reported. `Poller` is not `Copy`; it is a plain value with a fixed
256-entry registration table (no allocation). `PollErr` is a plain error
struct; `PollErrKind.NotFound` is returned by `modify`
and `deregister` for an unregistered handle and `NoSpace` when the table is
full.

## API

```
pub fn wait(fds: ^[]PollFd, timeout_ms: u64) -> i32
pub fn Poller.new() -> Result(Poller, PollErr)
pub fn Poller.register(self: ^Poller, fd: PollFd, token: u64, interest: Interest) -> Result(void, PollErr)
pub fn Poller.modify(self: ^Poller, fd: PollFd, token: u64, interest: Interest) -> Result(void, PollErr)
pub fn Poller.deregister(self: ^Poller, fd: PollFd) -> Result(void, PollErr)
pub fn Poller.wait(self: ^Poller, out: ^[]PollEvent, timeout_ms: Option(u64)) -> Result(usize, PollErr)
```

- `wait(fds, timeout_ms)`: calls `sc_poll_wait` on the slice. `timeout_ms` is
  milliseconds; the sentinel `u64::MAX` means no deadline (used by
  `Poller.wait` for `Option.None`). Returns the number of descriptors with a
  non-zero `revents`, `0` on timeout, or a negative error. `fds[i].events` is
  the requested mask and `fds[i].revents` receives the result.
- `Poller.new`: an empty registration table.
- `Poller.register`: adds `(handle, token, interest)`; the `events` field of
  `fd` is ignored and replaced from `interest`; `revents` is cleared.
- `Poller.modify`: updates the token and interest of an existing handle;
  `NotFound` if absent.
- `Poller.deregister`: removes an existing handle, preserving the order of the
  remaining registrations; `NotFound` if absent.
- `Poller.wait`: copies the registered descriptors into a local array, calls
  the flat wait with `timeout_ms` (`None` = no deadline), copies `revents`
  back, and compacts the non-zero results into `out` in registration order,
  up to `out.len`. Returns the number of events written. If the underlying
  wait fails, returns `Err(PollErr { kind: Other, os: status })`.

## Errors

`PollErrKind.NotFound`, `NoSpace`, `Cancelled`, `Other`. The flat `wait`
returns a negative `i32` on failure and does not use `PollErr`.

## Safety

All public functions are safe. `unsafe` is used only to pass a raw pointer to
the local descriptor array to `sc_poll_wait`; the pointer is valid for the call
and the count is bounded by the local array's length.

## C lowering and platform

`sc_poll_wait(sc_poll_fd *fds, size_t nfds, uint64_t timeout_ms)` is declared
in `runtime/include/safec_poll.h` and implemented natively in
`runtime/safec_poll.c` over POSIX `poll(2)` (or an equivalent platform wait).
`SC_POLL_*` bits match `POLL_*`. `timeout_ms == UINT64_MAX` maps to an infinite
wait; otherwise the value is clamped to `INT_MAX`. `nfds == 0` is a portable
sleep. On the POSIX archive the call goes through the task wake object
(`sc_wake_poll`) with the timeout capped by `sc_task_budget_ms()`; it returns
`-SC_E_CANCELLED` on cancellation and `-SC_E_TIMEDOUT` is mapped to `0`.

## Example

```
use poll = include(std/poll.sc);

fn wait_stdin() -> Result(usize, poll.PollErr) {
    var p = poll.Poller.new()?;
    p.register(poll.PollFd { handle: 0, events: 0, revents: 0 }, 1,
               poll.Interest { readable: true, writable: false })?;
    var events: [4]poll.PollEvent;
    return p.wait(^events[..], Option.Some(100 as u64));
}
```
