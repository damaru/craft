// ============================================================================
// STATUS: EARLY DRAFT — verified with `safec check` only (NOT runtime-tested).
// This module was drafted during the M6 stdlib prototype pass and MUST be
// reviewed, audited against spec/lib/os.md, and runtime-tested once M7/M8 land.
//
// REVISIT-M7-RULES:
//   - env_get returns immutable str(static) from the startup environment
//     snapshot (spec/bindings.md §3.3); c_setenv / c_unsetenv are unsafe.
//   - exit(code) and abort() are marked `diverges` (Q149).
//   - SignalSet bitmask operations: pure bitwise ops amenable to `by proof`.
//   - OsEntropy.fill: requires non-null output slice; fills entire `buf`.
// ============================================================================

use rw = include(std/rw.sc);
use text = include(std/str.sc);
use vec = include(std/vec.sc);
use rand = include(std/rand.sc);

extern "C" {
    fn sc_os_argc() -> usize;
    fn sc_os_argv(i: usize, out_ptr: ptr ptr u8, out_len: ptr usize) -> c_int;
    fn sc_env_get(name: ptr u8, name_len: usize, out_ptr: ptr ptr u8, out_len: ptr usize) -> c_int;
    fn sc_env_count() -> usize;
    fn sc_env_entry(i: usize, k_ptr: ptr ptr u8, k_len: ptr usize,
                    v_ptr: ptr ptr u8, v_len: ptr usize) -> c_int;
    fn sc_env_set(name: ptr u8, name_len: usize, val: ptr u8, val_len: usize) -> c_int;
    fn sc_env_unset(name: ptr u8, name_len: usize) -> c_int;
    fn sc_os_cwd(buf: ptr u8, cap: usize, out_len: ptr usize) -> c_int;
    fn sc_os_chdir(path: ptr u8, path_len: usize) -> c_int;
    fn sc_os_pid() -> u32;
    fn sc_os_parallelism() -> usize;
    fn sc_os_exit(code: i32) diverges;
    fn sc_os_abort() diverges;
    fn sc_sig_watch(bits: u32, out_id: ptr usize) -> c_int;
    fn sc_sig_unwatch(id: usize) -> void;
    fn sc_sig_pending(id: usize) -> u32;
    fn sc_sig_take(id: usize, out_sig: ptr i32) -> c_int;
    fn sc_sig_wait(id: usize, timeout_ms: i64, out_sig: ptr i32) -> c_int;
    fn sc_sig_ignore(sig: i32) -> c_int;
    fn sc_sig_default(sig: i32) -> c_int;
    fn sc_sig_raise(sig: i32) -> c_int;
    fn sc_os_entropy(buf: ptr u8, len: usize) -> c_int;
    fn sc_slice_from_raw_u8(p: ptr const u8, len: usize) -> slice(static, u8);
}

// ---- Process arguments ----

pub struct Args {
    pos: usize,
    n: usize,
}

pub fn args() -> Args {
    var count: usize = 0;
    unsafe { count = sc_os_argc(); }
    return Args { pos: 0, n: count };
}

pub fn Args.len(self: Args) -> usize {
    return self.n;
}

pub fn Args.get(self: Args, i: usize) -> Option(str(static)) {
    if i >= self.n { return None; }
    var p: ptr u8;
    var n: usize = 0;
    unsafe {
        p = 0 as ptr u8;
        if sc_os_argv(i, ^p as ptr ptr u8, ^n as ptr usize) != 0 {
            return None;
        }
        if p == (0 as ptr u8) { return None; }
        const sl: slice(static, u8) = sc_slice_from_raw_u8(p as ptr const u8, n);
        return Some(str.from_bytes(sl));
    }
}

pub fn Args.next(self: ^Args) -> Option(str(static)) {
    if self.pos >= self.n { return None; }
    const idx: usize = self.pos;
    self.pos = self.pos + 1;
    return Args.get(*self, idx);
}

pub fn Args.to_vec(self: Args) -> vec.Vec(str(static)) {
    var out: vec.Vec(str(static)) = vec.Vec.with_capacity(self.n);
    var i: usize = 0;
    while i < self.n {
        match Args.get(self, i) {
            Some(s) => { out.push(s); }
            None => { }
        }
        i = i + 1;
    }
    return out;
}

// ---- Environment ----

// TODO(M7-RULES): env_get reads from the immutable startup snapshot
// (spec/bindings.md §3.3), so str(static) lifetime is sound across threads.
pub fn env_get(name: str) -> Option(str(static)) {
    var p: ptr u8;
    var n: usize = 0;
    unsafe {
        p = 0 as ptr u8;
        if sc_env_get(raw_ptr(name), name.len, ^p as ptr ptr u8, ^n as ptr usize) != 0 {
            return None;
        }
        if p == (0 as ptr u8) { return None; }
        const sl: slice(static, u8) = sc_slice_from_raw_u8(p as ptr const u8, n);
        return Some(str.from_bytes(sl));
    }
}

pub struct EnvVars {
    pos: usize,
    n: usize,
}

pub fn env_vars() -> EnvVars {
    var count: usize = 0;
    unsafe { count = sc_env_count(); }
    return EnvVars { pos: 0, n: count };
}

pub fn EnvVars.next(self: ^EnvVars) -> Option((str(static), str(static))) {
    if self.pos >= self.n { return None; }
    const idx: usize = self.pos;
    self.pos = self.pos + 1;
    var kp: ptr u8;
    var kn: usize = 0;
    var vp: ptr u8;
    var vn: usize = 0;
    unsafe {
        kp = 0 as ptr u8;
        vp = 0 as ptr u8;
        if sc_env_entry(idx, ^kp as ptr ptr u8, ^kn as ptr usize,
                        ^vp as ptr ptr u8, ^vn as ptr usize) != 0 {
            return None;
        }
        const ks: slice(static, u8) = sc_slice_from_raw_u8(kp as ptr const u8, kn);
        const vs: slice(static, u8) = sc_slice_from_raw_u8(vp as ptr const u8, vn);
        return Some((str.from_bytes(ks), str.from_bytes(vs)));
    }
}

pub unsafe fn c_setenv(name: str, value: str) -> Result(void, rw.IoErr) {
    unsafe {
        const rc: c_int = sc_env_set(raw_ptr(name), name.len, raw_ptr(value), value.len);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok();
}

pub unsafe fn c_unsetenv(name: str) -> Result(void, rw.IoErr) {
    unsafe {
        const rc: c_int = sc_env_unset(raw_ptr(name), name.len);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok();
}

// ---- Working directory & process info ----

pub fn cwd() -> Result(text.String, rw.IoErr) {
    var buf: [4096]u8;
    var n: usize = 0;
    unsafe {
        const rc: c_int = sc_os_cwd(raw_ptr(buf), 4096, ^n as ptr usize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    var out: text.String = text.String.with_capacity(n);
    var i: usize = 0;
    while i < n {
        out.push_byte(buf[i]);
        i = i + 1;
    }
    return Ok(out);
}

pub fn chdir(path: str) -> Result(void, rw.IoErr) {
    unsafe {
        const rc: c_int = sc_os_chdir(raw_ptr(path), path.len);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok();
}

pub fn pid() -> u32 {
    unsafe { return sc_os_pid(); }
}

pub fn parallelism() -> usize {
    unsafe { return sc_os_parallelism(); }
}

// TODO(M7-RULES): exit and abort diverge unconditionally (Q149).
pub fn exit(code: i32) diverges {
    unsafe { sc_os_exit(code); }
}

pub fn abort() diverges {
    unsafe { sc_os_abort(); }
}

// ---- Signals ----

pub enum Signal {
    Interrupt,
    Terminate,
    Hangup,
    Quit,
    User1,
    User2,
    Alarm,
    WindowChange,
    Pipe,
}

fn sig_code(s: Signal) -> i32 {
    match s {
        Signal.Interrupt    => { return 1; }
        Signal.Terminate    => { return 2; }
        Signal.Hangup       => { return 3; }
        Signal.Quit         => { return 4; }
        Signal.User1        => { return 5; }
        Signal.User2        => { return 6; }
        Signal.Alarm        => { return 7; }
        Signal.WindowChange => { return 8; }
        Signal.Pipe         => { return 9; }
    }
}

fn sig_from_code(c: i32) -> Option(Signal) {
    if c == 1 { return Some(Signal.Interrupt); }
    if c == 2 { return Some(Signal.Terminate); }
    if c == 3 { return Some(Signal.Hangup); }
    if c == 4 { return Some(Signal.Quit); }
    if c == 5 { return Some(Signal.User1); }
    if c == 6 { return Some(Signal.User2); }
    if c == 7 { return Some(Signal.Alarm); }
    if c == 8 { return Some(Signal.WindowChange); }
    if c == 9 { return Some(Signal.Pipe); }
    return None;
}

pub struct SignalSet {
    bits: u32,
}

// TODO(M7-RULES): SignalSet.empty().is_empty() == true;
// SignalSet.with(s, sig).contains(sig) == true (by proof).
pub fn SignalSet.empty() -> SignalSet {
    return SignalSet { bits: 0 };
}

pub fn SignalSet.with(self: SignalSet, s: Signal) -> SignalSet {
    const bit: u32 = (1 as u32) << (sig_code(s) as u32);
    return SignalSet { bits: self.bits | bit };
}

pub fn SignalSet.contains(self: SignalSet, s: Signal) -> bool {
    const bit: u32 = (1 as u32) << (sig_code(s) as u32);
    return (self.bits & bit) != 0;
}

pub fn SignalSet.is_empty(self: SignalSet) -> bool {
    return self.bits == 0;
}

pub struct Signals {
    set: SignalSet,
    id: usize,
}

pub fn Signals.watch(set: SignalSet) -> Result(Signals, rw.IoErr) {
    var id: usize = 0;
    unsafe {
        const rc: c_int = sc_sig_watch(set.bits, ^id as ptr usize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(Signals { set: set, id: id });
}

pub fn Signals.pending(self: &Signals) -> SignalSet {
    unsafe { return SignalSet { bits: sc_sig_pending(self.id) }; }
}

pub fn Signals.take(self: &Signals) -> Option(Signal) {
    var code: i32 = 0;
    unsafe {
        if sc_sig_take(self.id, ^code as ptr i32) != 0 { return None; }
    }
    return sig_from_code(code);
}

pub fn Signals.wait(self: ^Signals) -> Result(Signal, rw.IoErr) {
    var code: i32 = 0;
    unsafe {
        const rc: c_int = sc_sig_wait(self.id, -1, ^code as ptr i32);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    match sig_from_code(code) {
        Some(s) => { return Ok(s); }
        None => { return Err(rw.IoErr.from_status(1, 0)); }
    }
}

pub fn Signals.wait_timeout(self: ^Signals, timeout_ms: u64) -> Result(Option(Signal), rw.IoErr) {
    var code: i32 = 0;
    unsafe {
        const rc: c_int = sc_sig_wait(self.id, timeout_ms as i64, ^code as ptr i32);
        if rc == 0 { return Ok(sig_from_code(code)); }
        if rc == 11 { return Ok(None); }
        return Err(rw.IoErr.from_status(rc, 0));
    }
}

pub fn Signals.drop(self: ^Signals) -> void {
    if self.id != 0 {
        unsafe { sc_sig_unwatch(self.id); }
        self.id = 0;
    }
}

satisfy Drop(Signals) {
    const drop = Signals.drop;
}

pub fn ignore_signal(s: Signal) -> Result(void, rw.IoErr) {
    unsafe {
        const rc: c_int = sc_sig_ignore(sig_code(s));
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok();
}

pub fn default_signal(s: Signal) -> Result(void, rw.IoErr) {
    unsafe {
        const rc: c_int = sc_sig_default(sig_code(s));
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok();
}

pub fn raise(s: Signal) -> Result(void, rw.IoErr) {
    unsafe {
        const rc: c_int = sc_sig_raise(sig_code(s));
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok();
}

// ---- OS Entropy Source ----

pub struct OsEntropy {
    _unused: u8,
}

pub fn OsEntropy.new() -> OsEntropy {
    return OsEntropy { _unused: 0 };
}

// TODO(M7-RULES): ensures on Ok(), all buf.len bytes have been overwritten
// with CSPRNG bytes from the OS entropy source.
pub fn OsEntropy.fill(self: ^OsEntropy, buf: ^[]u8) -> Result(void, rand.EntropyErr) {
    const _ = self._unused;
    const n: usize = buf.len;
    if n == 0 { return Ok(); }
    unsafe {
        const rc: c_int = sc_os_entropy(raw_ptr(buf), n);
        if rc != 0 { return Err(rand.EntropyErr.Unavailable); }
    }
    return Ok();
}

satisfy rand.EntropySource(OsEntropy) {
    const fill = OsEntropy.fill;
}
