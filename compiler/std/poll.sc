// ============================================================================
// STATUS: RUNTIME-TESTED — verified with `safec check` and `compiler/tests/stdlib/`.
// Spec:         spec/proposals/concurrency-io-readiness-and-deadlines.md
//               spec/lib/poll.md
// Bindings:     sc_poll_wait (`runtime/include/safec_poll.h`)
// Cancellation: posix sc_poll_wait uses the task wake object (M9); cancellation
// returns -SC_E_CANCELLED (-18), mapped to PollErrKind.Cancelled.
//
// REVISIT-M7-RULES: none (OS readiness wait; no contracts/proofs).
// ============================================================================

pub const POLL_IN:  u32 = 1;
pub const POLL_OUT: u32 = 2;
pub const POLL_ERR: u32 = 4;
pub const POLL_HUP: u32 = 8;

pub struct PollFd {
    pub handle:  i64,
    pub events:  u32,
    pub revents: u32,
}

pub struct Interest {
    pub readable: bool,
    pub writable: bool,
}

pub const READABLE: Interest = Interest { readable: true, writable: false };
pub const WRITABLE: Interest = Interest { readable: false, writable: true };
pub const READ_WRITE: Interest = Interest { readable: true, writable: true };

pub struct PollEvent {
    pub token: u64,
    pub readable: bool,
    pub writable: bool,
    pub closed: bool,
}

pub enum PollErrKind {
    NotFound,
    NoSpace,
    Cancelled,
    Other,
}

pub struct PollErr {
    pub kind: PollErrKind,
    pub os: i32,
}

pub struct Poller {
    fds: [256]PollFd,
    tokens: [256]u64,
    count: usize,
}

extern "C" {
    fn sc_poll_wait(fds: ptr PollFd, nfds: usize, timeout_ms: u64) -> c_int;
}

fn interest_events(it: Interest) -> u32 {
    var e: u32 = 0;
    if it.readable { e = e | POLL_IN; }
    if it.writable { e = e | POLL_OUT; }
    return e;
}

pub fn wait(fds: ^[]PollFd, timeout_ms: u64) -> i32 {
    const n: usize = fds.len;
    if n == 0 {
        unsafe { return sc_poll_wait(0 as ptr PollFd, 0, timeout_ms) as i32; }
    }
    unsafe {
        return sc_poll_wait((&fds[0]) as ptr PollFd, n, timeout_ms) as i32;
    }
}

pub fn Poller.new() -> Result(Poller, PollErr) {
    var p: Poller;
    p.count = 0;
    return Ok(p);
}

pub fn Poller.register(self: ^Poller, fd: PollFd, token: u64, interest: Interest) -> Result(void, PollErr) {
    var i: usize = 0;
    while i < self.count {
        if self.fds[i].handle == fd.handle {
            return Err(PollErr { kind: PollErrKind.Other, os: 0 });
        }
        i = i + 1;
    }
    if self.count >= 256 {
        return Err(PollErr { kind: PollErrKind.NoSpace, os: 0 });
    }
    var pfd: PollFd = fd;
    pfd.events = interest_events(interest);
    pfd.revents = 0;
    self.fds[self.count] = pfd;
    self.tokens[self.count] = token;
    self.count = self.count + 1;
    return Ok();
}

pub fn Poller.modify(self: ^Poller, fd: PollFd, token: u64, interest: Interest) -> Result(void, PollErr) {
    var i: usize = 0;
    while i < self.count {
        if self.fds[i].handle == fd.handle {
            self.fds[i].events = interest_events(interest);
            self.fds[i].revents = 0;
            self.tokens[i] = token;
            return Ok();
        }
        i = i + 1;
    }
    return Err(PollErr { kind: PollErrKind.NotFound, os: 0 });
}

pub fn Poller.deregister(self: ^Poller, fd: PollFd) -> Result(void, PollErr) {
    var i: usize = 0;
    while i < self.count {
        if self.fds[i].handle == fd.handle {
            var j: usize = i;
            while j + 1 < self.count {
                self.fds[j] = self.fds[j + 1];
                self.tokens[j] = self.tokens[j + 1];
                j = j + 1;
            }
            self.count = self.count - 1;
            return Ok();
        }
        i = i + 1;
    }
    return Err(PollErr { kind: PollErrKind.NotFound, os: 0 });
}

pub fn Poller.wait(self: ^Poller, out: ^[]PollEvent, timeout_ms: Option(u64)) -> Result(usize, PollErr) {
    var ms: u64 = 0;
    match timeout_ms {
        Option.Some(v) => {
            ms = if v == 18446744073709551615 { 18446744073709551614 } else { v };
        }
        Option.None => { ms = 18446744073709551615; }
    }
    var local_fds: [256]PollFd;
    var ci: usize = 0;
    while ci < self.count {
        local_fds[ci] = self.fds[ci];
        ci = ci + 1;
    }
    var rc: i32 = 0;
    unsafe {
        rc = sc_poll_wait((&local_fds[0]) as ptr PollFd, self.count, ms) as i32;
    }
    ci = 0;
    while ci < self.count {
        self.fds[ci].revents = local_fds[ci].revents;
        ci = ci + 1;
    }
    if rc == -18 {
        return Err(PollErr { kind: PollErrKind.Cancelled, os: rc });
    }
    if rc < 0 {
        return Err(PollErr { kind: PollErrKind.Other, os: rc });
    }
    var out_idx: usize = 0;
    var i: usize = 0;
    while i < self.count {
        const re: u32 = self.fds[i].revents;
        if re != 0 {
            if out_idx < out.len {
                var ev: PollEvent;
                ev.token = self.tokens[i];
                ev.readable = (re & POLL_IN) != 0;
                ev.writable = (re & POLL_OUT) != 0;
                ev.closed = (re & (POLL_HUP | POLL_ERR)) != 0;
                out[out_idx] = ev;
                out_idx = out_idx + 1;
            }
        }
        i = i + 1;
    }
    return Ok(out_idx);
}
