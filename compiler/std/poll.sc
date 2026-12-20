// std/poll: cancellable OS-handle readiness polling
// (spec/proposals/concurrency-io-readiness-and-deadlines.md).

pub const POLL_IN:  u32 = 1;
pub const POLL_OUT: u32 = 2;
pub const POLL_ERR: u32 = 4;
pub const POLL_HUP: u32 = 8;

pub struct PollFd {
    pub handle:  i64,
    pub events:  u32,
    pub revents: u32,
}

extern "C" {
    fn sc_poll_wait(fds: ptr PollFd, nfds: usize, timeout_ms: u64) -> c_int;
}

pub fn wait(fds: ^[]PollFd, timeout_ms: u64) -> i32 {
    unsafe {
        return sc_poll_wait(raw_ptr(fds), fds.len, timeout_ms) as i32;
    }
}
