// ============================================================================
// STATUS: RUNTIME-TESTED — verified with `safec check` and `compiler/tests/stdlib/`.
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
    fn sc_os_argv(i: usize, out_len: ptr usize) -> ptr u8;
    fn sc_env_get(name: ptr const u8, name_len: usize, out_ptr: ptr ptr u8, out_len: ptr usize) -> c_int;
    fn sc_env_each(cb: (ptr void, ptr const u8, usize, ptr const u8, usize) -> c_int, ctx: ptr void) -> c_int;
    fn sc_env_set(name: ptr const u8, name_len: usize, val: ptr const u8, val_len: usize) -> c_int;
    fn sc_env_remove(name: ptr const u8, name_len: usize) -> c_int;
    fn sc_os_cwd(buf: ptr u8, cap: usize, need: ptr usize) -> c_int;
    fn sc_os_chdir(path: ptr const u8, path_len: usize) -> c_int;
    fn sc_os_exe_path(buf: ptr u8, cap: usize, need: ptr usize) -> c_int;
    fn sc_os_temp_dir(buf: ptr u8, cap: usize, need: ptr usize) -> c_int;
    fn sc_os_home_dir(buf: ptr u8, cap: usize, need: ptr usize) -> c_int;
    fn sc_os_hostname(buf: ptr u8, cap: usize, need: ptr usize) -> c_int;
    fn sc_os_pid() -> u32;
    fn sc_os_parallelism() -> usize;
    fn sc_platform_abort() diverges;
    fn sc_platform_exit(code: c_int) diverges;
    fn sc_sig_watch(bits: u32, out_id: ptr c_int) -> c_int;
    fn sc_sig_unwatch(id: c_int) -> void;
    fn sc_sig_pending(id: c_int) -> u32;
    fn sc_sig_take(id: c_int) -> c_int;
    fn sc_sig_wait(id: c_int, timeout_ms: u64, has_timeout: c_int) -> c_int;
    fn sc_sig_ignore(sig: i32) -> c_int;
    fn sc_sig_default(sig: i32) -> c_int;
    fn sc_sig_raise(sig: i32) -> c_int;
    fn sc_os_entropy(buf: ptr u8, len: usize) -> c_int;
    fn sc_slice_from_raw_u8(p: ptr const u8, len: usize) -> slice(static, u8);
    fn sc_sig_raw_install(sig: i32, handler: (c_int) -> void, prev: ptr ptr void) -> c_int;
    fn sc_sig_raw_restore(sig: i32, prev: ptr void) -> c_int;
}

// ---- Process arguments ----

pub struct Args {
    pos: usize,
    n: usize,
    raw: ptr const ptr u8,
}

pub fn args() -> Args {
    var count: usize = 0;
    unsafe { count = sc_os_argc(); }
    return Args { pos: 0, n: count, raw: null };
}

pub unsafe fn args_from_raw(a: lifetime, argc: i32, argv: slice(a, ptr u8)) -> Args {
    if argc <= 0 { return Args { pos: 0, n: 0, raw: null }; }
    const want: usize = argc as usize;
    const n: usize = if want > argv.len { argv.len } else { want };
    unsafe {
        const p: ptr const ptr u8 = raw_ptr(argv) as ptr const ptr u8;
        return Args { pos: 0, n: n, raw: p };
    }
}

pub fn Args.len(self: Args) -> usize {
    return self.n;
}

pub fn Args.get(self: Args, i: usize) -> Option(str(static)) {
    if i >= self.n { return None; }
    if self.raw != null {
        unsafe {
            const p: ptr const u8 = self.raw[i];
            if p == (0 as ptr const u8) { return None; }
            const cs: text.CStr(static) = text.CStr.from_ptr(p as ptr const c_char);
            return Some(cs.as_str());
        }
    }
    var p: ptr u8;
    var n: usize = 0;
    unsafe {
        p = sc_os_argv(i, ^n as ptr usize);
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

struct EnvCountCtx {
    count: usize,
}

struct EnvEntryCtx {
    target: usize,
    index: usize,
    kp: ptr u8,
    kn: usize,
    vp: ptr u8,
    vn: usize,
    found: c_int,
}

fn env_count_cb(ctxp: ptr void, k: ptr const u8, kn: usize, v: ptr const u8, vn: usize) -> c_int {
    unsafe {
        var c: ptr EnvCountCtx = ctxp as ptr EnvCountCtx;
        (*c).count = (*c).count + 1;
    }
    return 0;
}

pub fn env_vars() -> EnvVars {
    var ctx: EnvCountCtx;
    unsafe {
        ctx.count = 0;
        const cb: (ptr void, ptr const u8, usize, ptr const u8, usize) -> c_int = env_count_cb;
        const _ = sc_env_each(cb, ^ctx as ptr void);
    }
    return EnvVars { pos: 0, n: ctx.count };
}

fn env_entry_cb(ctxp: ptr void, k: ptr const u8, kn: usize, v: ptr const u8, vn: usize) -> c_int {
    unsafe {
        var c: ptr EnvEntryCtx = ctxp as ptr EnvEntryCtx;
        if (*c).index == (*c).target {
            (*c).kp = k as ptr u8;
            (*c).kn = kn;
            (*c).vp = v as ptr u8;
            (*c).vn = vn;
            (*c).found = 1;
            return 1;
        }
        (*c).index = (*c).index + 1;
    }
    return 0;
}

pub fn EnvVars.next(self: ^EnvVars) -> Option((str(static), str(static))) {
    if self.pos >= self.n { return None; }
    var ctx: EnvEntryCtx;
    unsafe {
        ctx.target = self.pos;
        ctx.index = 0;
        ctx.kp = 0 as ptr u8;
        ctx.kn = 0;
        ctx.vp = 0 as ptr u8;
        ctx.vn = 0;
        ctx.found = 0;
        const cb: (ptr void, ptr const u8, usize, ptr const u8, usize) -> c_int = env_entry_cb;
        const _ = sc_env_each(cb, ^ctx as ptr void);
    }
    if ctx.found == 0 { return None; }
    self.pos = self.pos + 1;
    unsafe {
        const ks: slice(static, u8) = sc_slice_from_raw_u8(ctx.kp as ptr const u8, ctx.kn);
        const vs: slice(static, u8) = sc_slice_from_raw_u8(ctx.vp as ptr const u8, ctx.vn);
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
        const rc: c_int = sc_env_remove(raw_ptr(name), name.len);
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
        if n > 4096 { return Err(rw.IoErr.from_status(-16, 0)); }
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

pub fn set_cwd(path: str) -> Result(void, rw.IoErr) {
    return chdir(path);
}

fn bytes_to_string(buf: ^[4096]u8, n: usize) -> text.String {
    var out: text.String = text.String.with_capacity(n);
    var i: usize = 0;
    while i < n {
        out.push_byte(buf[i]);
        i = i + 1;
    }
    return out;
}

pub fn exe_path() -> Result(text.String, rw.IoErr) {
    var buf: [4096]u8;
    var n: usize = 0;
    unsafe {
        const rc: c_int = sc_os_exe_path(raw_ptr(buf), 4096, ^n as ptr usize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
        if n > 4096 { return Err(rw.IoErr.from_status(-16, 0)); }
    }
    return Ok(bytes_to_string(^buf, n));
}

pub fn temp_dir() -> text.String {
    var buf: [4096]u8;
    var n: usize = 0;
    unsafe {
        const rc: c_int = sc_os_temp_dir(raw_ptr(buf), 4096, ^n as ptr usize);
        if rc != 0 || n > 4096 { return text.String.from_str("/tmp"); }
    }
    return bytes_to_string(^buf, n);
}

pub fn home_dir() -> Option(text.String) {
    var buf: [4096]u8;
    var n: usize = 0;
    unsafe {
        const rc: c_int = sc_os_home_dir(raw_ptr(buf), 4096, ^n as ptr usize);
        if rc != 0 || n > 4096 { return None; }
    }
    return Some(bytes_to_string(^buf, n));
}

pub fn hostname() -> Result(text.String, rw.IoErr) {
    var buf: [4096]u8;
    var n: usize = 0;
    unsafe {
        const rc: c_int = sc_os_hostname(raw_ptr(buf), 4096, ^n as ptr usize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
        if n > 4096 { return Err(rw.IoErr.from_status(-16, 0)); }
    }
    return Ok(bytes_to_string(^buf, n));
}

pub fn pid() -> u32 {
    unsafe { return sc_os_pid(); }
}

pub fn parallelism() -> usize {
    unsafe { return sc_os_parallelism(); }
}

// TODO(M7-RULES): exit and abort diverge unconditionally (Q149).
pub fn exit(code: i32) diverges {
    unsafe { sc_platform_exit(code as c_int); }
}

pub fn abort() diverges {
    unsafe { sc_platform_abort(); }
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
        Signal.Interrupt    => { return 0; }
        Signal.Terminate    => { return 1; }
        Signal.Hangup       => { return 2; }
        Signal.Quit         => { return 3; }
        Signal.User1        => { return 4; }
        Signal.User2        => { return 5; }
        Signal.Alarm        => { return 6; }
        Signal.WindowChange => { return 7; }
        Signal.Pipe         => { return 8; }
    }
}


unsafe satisfy Send(Args) {}
unsafe satisfy Sync(Args) {}
fn sig_from_code(c: i32) -> Option(Signal) {
    if c == 0 { return Some(Signal.Interrupt); }
    if c == 1 { return Some(Signal.Terminate); }
    if c == 2 { return Some(Signal.Hangup); }
    if c == 3 { return Some(Signal.Quit); }
    if c == 4 { return Some(Signal.User1); }
    if c == 5 { return Some(Signal.User2); }
    if c == 6 { return Some(Signal.Alarm); }
    if c == 7 { return Some(Signal.WindowChange); }
    if c == 8 { return Some(Signal.Pipe); }
    return None;
}

pub struct SignalSet {
    bits: u32,
}

pub struct RawPrev {
    pub disp: ptr void,
    pub sig: Signal,
}

pub unsafe fn raw_install(s: Signal, handler: (c_int) -> void) -> Result(RawPrev, rw.IoErr) {
    var prev: ptr void = null;
    unsafe {
        const rc: c_int = sc_sig_raw_install(sig_code(s), handler, ^prev as ptr ptr void);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(RawPrev { disp: prev, sig: s });
}

pub unsafe fn raw_restore(prev: RawPrev) -> Result(void, rw.IoErr) {
    unsafe {
        const rc: c_int = sc_sig_raw_restore(sig_code(prev.sig), prev.disp);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok();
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
    id: c_int,
    active: bool,
}

pub fn Signals.watch(set: SignalSet) -> Result(Signals, rw.IoErr) {
    var id: c_int = 0;
    unsafe {
        const rc: c_int = sc_sig_watch(set.bits, ^id as ptr c_int);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(Signals { set: set, id: id, active: true });
}

pub fn Signals.pending(self: &Signals) -> SignalSet {
    unsafe { return SignalSet { bits: sc_sig_pending(self.id) }; }
}

pub fn Signals.take(self: &Signals) -> Option(Signal) {
    unsafe {
        const code: c_int = sc_sig_take(self.id);
        if code < 0 { return None; }
        return sig_from_code(code as i32);
    }
}

pub fn Signals.wait(self: ^Signals) -> Result(Signal, rw.IoErr) {
    unsafe {
        const rc: c_int = sc_sig_wait(self.id, 0, 0);
        if rc >= 0 {
            match sig_from_code(rc as i32) {
                Some(s) => { return Ok(s); }
                None => { return Err(rw.IoErr.from_status(1, 0)); }
            }
        }
        return Err(rw.IoErr.from_status(rc, 0));
    }
}

pub fn Signals.wait_timeout(self: ^Signals, timeout_ms: u64) -> Result(Option(Signal), rw.IoErr) {
    unsafe {
        const rc: c_int = sc_sig_wait(self.id, timeout_ms, 1);
        if rc >= 0 { return Ok(sig_from_code(rc as i32)); }
        if rc == -10 { return Ok(None); }
        return Err(rw.IoErr.from_status(rc, 0));
    }
}

pub fn Signals.drop(self: ^Signals) -> void {
    if self.active {
        unsafe { sc_sig_unwatch(self.id); }
        self.active = false;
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
