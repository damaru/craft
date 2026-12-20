# Proposal: OS-Handle Readiness in `select` and Deadline Clarity for Static Concurrency

Status: **Adopted and implemented (2026-12-20)** — `safec_poll.h`, `compiler/std/poll.sc`, and `blocking_in_timed_scope` lint implemented.
Target phase: **M9 (`concurrency` — Tier 5, order #20)** — add `sc_poll_t` / `std/poll` and `blocking_in_timed_scope` lint alongside M9's structured concurrency and cancellable I/O.
Amends: `spec/concurrency.md` §1, §2, §4, §5.5; `spec/bindings.md` §2, §3.3; `spec/lib/net.md`.

---

## 1. Problem

Two practical limitations currently constrain SafeC's structured concurrency model (`spec/concurrency.md`):

1. **1-thread-per-socket scalability ceiling & static-vs-VM chasm (`concurrency.md` §1, §5.5):**
   Because `select` only supports `Channel` arms in v1 (no OS-handle readiness arms), handling $N$ concurrent sockets or pipes requires spawning $N$ OS reader threads (capping out at tens to low hundreds of connections). Meanwhile, dynamic files in the VM run on a cooperative reactor—creating an awkward architectural cliff between scripting and compiled networking code.
2. **Lazy deadline blind spots (`concurrency.md` §2, §4, Q197):**
   Because `scope timeout(d)` uses lazy deadlines (no timer thread), a child task performing a CPU-bound loop without `checkpoint()`, a blocking FFI call, or regular disk/stdio I/O never observes the deadline and hangs the `scope` join barrier indefinitely. Users are often unaware which operations are cancellable and which are not.

---

## 2. Design

### 2.1 Add a Zero-Colour `Poller` (OS Readiness Multiplexer) in `std/net` / `std/os` + `select` Readiness Integration
Rather than introducing `async`/`await` (which would violate SafeC's colour-free concurrency design), provide a clean, portable, C99-binding-backed **readiness multiplexer** (`std/os` / `std/net`) that integrates directly with structured cancellation:

1. **Binding primitive (`safec_os.h`):**
   Add a minimal opaque `sc_poll_t` backed by `epoll` (Linux), `kqueue` (macOS/BSD), `WSAPoll` (Windows), or POSIX `poll` (portable fallback):
   - Always includes the current task's wake object (`sc_task_on_cancel`, already specified in `bindings.md` §3.3!), so `poller.wait(events, timeout)` is **immediately cancellable** and honors `scope timeout(d)` with zero 10ms polling latency!
2. **SafeC API (`std/os` or `std/poll`):**
   ```safec
   pub struct Poller { ... } // Drop, not Copy, not Sync
   pub struct PollEvent { pub token: u64, pub readable: bool, pub writable: bool, pub closed: bool }

   pub fn Poller.new() -> Poller or IoErr;
   pub fn Poller.register(self: ^Poller, fd: PollFd, token: u64, interest: Interest) -> void or IoErr;
   pub fn Poller.modify(self: ^Poller, fd: PollFd, token: u64, interest: Interest) -> void or IoErr;
   pub fn Poller.deregister(self: ^Poller, fd: PollFd) -> void or IoErr;
   // Cancellable! Returns Err(Cancelled) if scope deadline/cancel fires.
   pub fn Poller.wait(self: ^Poller, out: ^[]PollEvent, timeout_ms: Option(u64)) -> Result(usize, IoErrOrCancelled);
   ```
   - Supports non-blocking `TcpListener`, `TcpStream`, `UdpSocket`, and pipes (`std/net`, `std/process`).
   - Allows a single OS thread (or a fixed pool of $K$ worker threads inside `scope`) to multiplex **tens of thousands of connections** with zero `async`/`await` colouring, zero heap futures, and full structured cancellation!

3. **Unifying with `select` (Optional Phase 2):**
   Once `sc_poll_t` exists in `safec_os.h`, a `Channel` can optionally expose a wakeable readiness token or `Poller.wait_or_recv`—or `select` can accept `poller.ready()` as a readiness arm—bridging channels and sockets cleanly without 1-thread-per-socket.

### 2.2 Make Lazy-Deadline Boundaries Explicit (Lint + Normative Cancellability Table)
For Q197 lazy deadlines:
1. **Normative Cancellability Table in `spec/concurrency.md` §4:** Explicitly list which stdlib operations are **cancellable** (`sleep`, `checkpoint`, `Channel.send`/`recv`, `Mutex.lock`, `RwLock.read`/`write`, `Condvar.wait`, `Poller.wait`, socket/pipe I/O, `select`) vs. **non-cancellable** (CPU loops without `checkpoint()`, regular file I/O, `stdio`, `extern "C"` FFI, `_nc` locks).
2. **Lint `blocking_in_timed_scope` (default `warn`):** Emit a warning when a `scope timeout(d)` directly contains an unbounded `while`/`for` loop with no `checkpoint()` or cancellable call, or calls `Mutex.lock_nc` / `extern "C"` directly inside the timed scope, reminding the user that `scope timeout` is cooperative and requires `checkpoint()` in CPU loops.

---

## 3. Proposed Specification Changes

1. **`spec/bindings.md` §3:** Add `sc_poll_t` (`sc_poll_new`, `sc_poll_free`, `sc_poll_ctl`, `sc_poll_wait`) under a `HAS_POLL` capability flag, wired to the task's cancellation wake object.
2. **`spec/stdlib.md` & `spec/lib/poll.md`:** Add Tier-2 binding-backed `std/poll` (`Poller`, `PollEvent`, `Interest`) for scalable non-blocking I/O multiplexing.
3. **`spec/concurrency.md` §2 & §4:** Add the normative Cancellability Table and `blocking_in_timed_scope` lint (registered in `spec/modules-and-tooling.md` §3).

---

## 4. Examples

```safec
use poll = include(std/poll.sc);

fn serve_many(listener: ^net.TcpListener) -> void or rw.IoErr {
    listener.set_nonblocking(true)?;
    var p = poll.Poller.new()?;
    p.register(listener.poll_fd(), 0, poll.READABLE)?;
    var events: [64]poll.PollEvent;

    scope timeout(60s) {
        while true {
            const n = p.wait(^events[..], None) or else (e) { break; };
            for i in 0..n {
                handle_event(&events[i]);
            }
        }
    }
    return Ok(void);
}
```

---

## 5. Compatibility, Migration & Open Questions

- **Compatibility:** Purely additive; existing blocking `std/net` and `Channel`-based `select` code is unchanged.
- **Open Question:** Should `Poller` borrow registered sockets (`Poller(a)` holding `ref(a, TcpStream)`) or take raw `PollFd` tokens? Recommendation: `PollFd` token-based API (like Linux `epoll` / Rust `mio`) avoids lifetime-entanglement with dynamically growing connection tables (`Map(u64, TcpStream)`), while `TcpStream.drop` closes the fd safely.
