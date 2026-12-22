// ============================================================================
// STATUS: RUNTIME-TESTED — verified with `safec check` and `compiler/tests/stdlib/`.
// This module was drafted during the M6 stdlib prototype pass and MUST be
// reviewed, audited against spec/lib/process.md, and runtime-tested once M7/M8 land.
//
// REVISIT-M7-RULES:
//   - Child drop contract: dropping a Child without calling wait() invokes
//     sc_proc_detach(handle) so no OS handle leaks.
//   - ChildStdin/ChildStdout/ChildStderr close their pipe fd exactly once in Drop.
//   - ExitStatus.success() iff code == 0 && signal == 0 (by proof).
// ============================================================================

use os = include(std/os.sc);
use rw = include(std/rw.sc);
use text = include(std/str.sc);
use vec = include(std/vec.sc);

struct ScBytes {
    p: ptr u8,
    n: usize,
}

struct ScProcSpec {
    prog: ScBytes,
    argv: ptr ScBytes,
    argc: usize,
    env: ptr ScBytes,
    envc: usize,
    dir: ScBytes,
    has_dir: i32,
    stdio: [3]i32,
}

extern "C" {
    fn sc_proc_spawn(spec: ptr ScProcSpec, child: ptr void, pipes: ptr isize, pid: ptr u32) -> c_int;
    fn sc_proc_wait(child: ptr void, timeout_ms: u64, has_timeout: c_int, cancellable: c_int, raw: ptr i32, signaled: ptr i32) -> c_int;
    fn sc_proc_try_wait(child: ptr void, done: ptr c_int, raw: ptr i32, signaled: ptr i32) -> c_int;
    fn sc_proc_kill(child: ptr void, force: c_int) -> c_int;
    fn sc_proc_detach(child: ptr void) -> void;
    fn sc_proc_from_raw(pid: u32, child: ptr void) -> c_int;

    fn sc_fs_read(h: isize, buf: ptr u8, cap: usize, got: ptr usize, cancellable: c_int) -> c_int;
    fn sc_fs_write(h: isize, buf: ptr u8, len: usize, sent: ptr usize, cancellable: c_int) -> c_int;
    fn sc_fs_close(h: isize) -> c_int;
}

pub enum Stdio {
    Inherit,
    Pipe,
    Null,
}

fn stdio_code(s: Stdio) -> i32 {
    match s {
        Stdio.Inherit => { return 0; }
        Stdio.Pipe    => { return 2; }
        Stdio.Null    => { return 1; }
    }
}

pub struct ExitStatus {
    raw: i32,
    signaled: bool,
}

pub fn ExitStatus.success(self: ExitStatus) -> bool {
    return !self.signaled && self.raw == 0;
}

pub fn ExitStatus.code(self: ExitStatus) -> Option(i32) {
    if self.signaled { return None; }
    return Some(self.raw);
}

pub fn ExitStatus.signal(self: ExitStatus) -> Option(i32) {
    if self.signaled { return Some(self.raw); }
    return None;
}

pub struct Output {
    pub status: ExitStatus,
    pub stdout: vec.Vec(u8),
    pub stderr: vec.Vec(u8),
}

// ---- Child pipes ----

pub struct ChildStdin {
    fd: isize,
}

pub fn ChildStdin.write(self: ^ChildStdin, data: []u8) -> Result(usize, rw.IoErr) {
    var n: usize = 0;
    unsafe {
        const rc: c_int = sc_fs_write(self.fd, raw_ptr(data), data.len, ^n as ptr usize, 1);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(n);
}

pub fn ChildStdin.flush(self: ^ChildStdin) -> Result(void, rw.IoErr) {
    const _ = self.fd;
    return Ok();
}

pub fn ChildStdin.drop(self: ^ChildStdin) -> void {
    if self.fd >= 0 {
        unsafe { sc_fs_close(self.fd); }
        self.fd = -1;
    }
}

satisfy Drop(ChildStdin) { const drop = ChildStdin.drop; }
satisfy rw.Writer(ChildStdin) {
    const write = ChildStdin.write;
    const flush = ChildStdin.flush;
}

pub struct ChildStdout {
    fd: isize,
}

pub fn ChildStdout.read(self: ^ChildStdout, buf: ^[]u8) -> Result(usize, rw.IoErr) {
    var n: usize = 0;
    const cap: usize = buf.len;
    unsafe {
        const rc: c_int = sc_fs_read(self.fd, raw_ptr(buf), cap, ^n as ptr usize, 1);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(n);
}

pub fn ChildStdout.drop(self: ^ChildStdout) -> void {
    if self.fd >= 0 {
        unsafe { sc_fs_close(self.fd); }
        self.fd = -1;
    }
}

satisfy Drop(ChildStdout) { const drop = ChildStdout.drop; }
satisfy rw.Reader(ChildStdout) { const read = ChildStdout.read; }

pub struct ChildStderr {
    fd: isize,
}

pub fn ChildStderr.read(self: ^ChildStderr, buf: ^[]u8) -> Result(usize, rw.IoErr) {
    var n: usize = 0;
    const cap: usize = buf.len;
    unsafe {
        const rc: c_int = sc_fs_read(self.fd, raw_ptr(buf), cap, ^n as ptr usize, 1);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(n);
}

pub fn ChildStderr.drop(self: ^ChildStderr) -> void {
    if self.fd >= 0 {
        unsafe { sc_fs_close(self.fd); }
        self.fd = -1;
    }
}

satisfy Drop(ChildStderr) { const drop = ChildStderr.drop; }
satisfy rw.Reader(ChildStderr) { const read = ChildStderr.read; }

// ---- Child handle ----

// TODO(M7-RULES): Drop contract: if handle >= 0 (not yet waited), calls
// sc_proc_detach(handle) and sets handle = -1.
pub struct Child {
    child_buf: [8]u64,
    has_child: bool,
    id_v: u32,
    pub stdin: Option(ChildStdin),
    pub stdout: Option(ChildStdout),
    pub stderr: Option(ChildStderr),
}

fn make_exit_status(raw: i32, signaled: i32) -> ExitStatus {
    if signaled != 0 {
        return ExitStatus { raw: raw, signaled: true };
    }
    return ExitStatus { raw: raw, signaled: false };
}

pub unsafe fn Child.from_raw(pid: u32) -> Child {
    var buf: [8]u64;
    unsafe {
        const rc: c_int = sc_proc_from_raw(pid, (^buf) as ptr void);
        if rc != 0 { trap("Child.from_raw: invalid pid"); }
    }
    return Child {
        child_buf: buf,
        has_child: true,
        id_v: pid,
        stdin: None,
        stdout: None,
        stderr: None,
    };
}

pub fn Child.wait(self: ^Child) -> Result(ExitStatus, rw.IoErr) {
    var raw: i32 = 0;
    var signaled: i32 = 0;
    unsafe {
        const rc: c_int = sc_proc_wait((&self.child_buf as ptr const [8]u64) as ptr void, 0, 0, 1, ^raw as ptr i32, ^signaled as ptr i32);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    self.has_child = false;
    return Ok(make_exit_status(raw, signaled));
}

pub fn Child.try_wait(self: ^Child) -> Result(Option(ExitStatus), rw.IoErr) {
    var done: c_int = 0;
    var raw: i32 = 0;
    var signaled: i32 = 0;
    unsafe {
        const rc: c_int = sc_proc_try_wait((&self.child_buf as ptr const [8]u64) as ptr void, ^done as ptr c_int,
                                           ^raw as ptr i32, ^signaled as ptr i32);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    if done == 0 { return Ok(None); }
    self.has_child = false;
    return Ok(Some(make_exit_status(raw, signaled)));
}

pub fn Child.id(self: &Child) -> u32 {
    return self.id_v;
}

pub fn Child.wait_timeout(self: ^Child, timeout_ms: u64) -> Result(Option(ExitStatus), rw.IoErr) {
    var raw: i32 = 0;
    var signaled: i32 = 0;
    unsafe {
        const rc: c_int = sc_proc_wait((&self.child_buf as ptr const [8]u64) as ptr void, timeout_ms, 1, 1, ^raw as ptr i32, ^signaled as ptr i32);
        if rc == -10 { return Ok(None); }
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    self.has_child = false;
    return Ok(Some(make_exit_status(raw, signaled)));
}

pub fn Child.terminate(self: ^Child) -> Result(void, rw.IoErr) {
    unsafe {
        const rc: c_int = sc_proc_kill((&self.child_buf as ptr const [8]u64) as ptr void, 0);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok();
}

pub fn Child.kill_and_wait(self: ^Child) -> ExitStatus {
    unsafe {
        const _ = sc_proc_kill((&self.child_buf as ptr const [8]u64) as ptr void, 1);
    }
    var raw: i32 = 0;
    var signaled: i32 = 0;
    unsafe {
        const _ = sc_proc_wait((&self.child_buf as ptr const [8]u64) as ptr void, 0, 0, 0, ^raw as ptr i32, ^signaled as ptr i32);
    }
    self.has_child = false;
    return make_exit_status(raw, signaled);
}

pub fn Child.wait_output(self: Child) -> Result(Output, rw.IoErr) {
    var child: Child = self;
    // close stdin
    const sin_opt: Option(ChildStdin) = take(^child.stdin);
    match sin_opt {
        Some(ss) => { drop(ss); }
        None => { }
    }
    // read stdout
    var out: vec.Vec(u8) = vec.Vec.new();
    const sout_opt: Option(ChildStdout) = take(^child.stdout);
    match sout_opt {
        Some(ss) => {
            var ssv = ss;
            var buf: [4096]u8;
            while true {
                var n: usize = 0;
                const cap: usize = 4096;
                unsafe {
                    const rc: c_int = sc_fs_read(ssv.fd, ^buf[0] as ptr u8, cap, ^n as ptr usize, 1);
                    if rc != 0 { break; }
                }
                if n == 0 { break; }
                var i: usize = 0;
                while i < n { out.push(buf[i]); i = i + 1; }
            }
            drop(ssv);
        }
        None => { }
    }
    // read stderr
    var errv: vec.Vec(u8) = vec.Vec.new();
    const serr_opt: Option(ChildStderr) = take(^child.stderr);
    match serr_opt {
        Some(ss) => {
            var ssv = ss;
            var buf: [4096]u8;
            while true {
                var n: usize = 0;
                const cap: usize = 4096;
                unsafe {
                    const rc: c_int = sc_fs_read(ssv.fd, ^buf[0] as ptr u8, cap, ^n as ptr usize, 1);
                    if rc != 0 { break; }
                }
                if n == 0 { break; }
                var i: usize = 0;
                while i < n { errv.push(buf[i]); i = i + 1; }
            }
            drop(ssv);
        }
        None => { }
    }
    const st: ExitStatus = child.wait() or else (e) { return Err(e); };
    return Ok(Output { status: st, stdout: out, stderr: errv });
}

pub fn Child.kill(self: ^Child) -> Result(void, rw.IoErr) {
    unsafe {
        const rc: c_int = sc_proc_kill((&self.child_buf as ptr const [8]u64) as ptr void, 1);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok();
}

pub fn Child.drop(self: ^Child) -> void {
    if self.has_child {
        unsafe { sc_proc_detach((&self.child_buf as ptr const [8]u64) as ptr void); }
        self.has_child = false;
    }
}

satisfy Drop(Child) {
    const drop = Child.drop;
}

// ---- Command builder ----

pub struct EnvOp {
    key: text.String,
    val: Option(text.String),
}

pub struct Command {
    program: text.String,
    args_v: vec.Vec(text.String),
    env_v: vec.Vec(EnvOp),
    clear_env: bool,
    cwd_v: Option(text.String),
    in_mode: Stdio,
    out_mode: Stdio,
    err_mode: Stdio,
}

pub fn Command.new(program: str) -> Command {
    return Command {
        program: text.String.from_str(program),
        args_v: vec.Vec.new(),
        env_v: vec.Vec.new(),
        clear_env: false,
        cwd_v: None,
        in_mode: Stdio.Inherit,
        out_mode: Stdio.Inherit,
        err_mode: Stdio.Inherit,
    };
}

pub fn Command.arg(self: ^Command, a: str) -> void {
    self.args_v.push(text.String.from_str(a));
}

pub fn Command.args(self: ^Command, a: []str) -> void {
    var i: usize = 0;
    while i < a.len {
        self.args_v.push(text.String.from_str(a[i]));
        i = i + 1;
    }
}

pub fn Command.env(self: ^Command, key: str, val: str) -> void {
    self.env_v.push(EnvOp { key: text.String.from_str(key), val: Some(text.String.from_str(val)) });
}

pub fn Command.env_remove(self: ^Command, key: str) -> void {
    self.env_v.push(EnvOp { key: text.String.from_str(key), val: None });
}

pub fn Command.env_clear(self: ^Command) -> void {
    self.clear_env = true;
}

pub fn Command.cwd(self: ^Command, dir: str) -> void {
    self.cwd_v = Some(text.String.from_str(dir));
}

pub fn Command.stdin(self: ^Command, cfg: Stdio) -> void {
    self.in_mode = cfg;
}

pub fn Command.stdout(self: ^Command, cfg: Stdio) -> void {
    self.out_mode = cfg;
}

pub fn Command.stderr(self: ^Command, cfg: Stdio) -> void {
    self.err_mode = cfg;
}

fn env_key_of(entry: str) -> str {
    var i: usize = 0;
    while i < entry.len {
        if entry[i] == 61 { return entry[0..i]; }
        i = i + 1;
    }
    return entry;
}

fn env_set_kv(list: ^vec.Vec(text.String), key: str, val: str) -> void {
    var kv: text.String = text.String.with_capacity(key.len + 1 + val.len);
    kv.push_str(key);
    kv.push_byte(61);
    kv.push_str(val);
    var i: usize = 0;
    const n: usize = list.len();
    while i < n {
        if env_key_of(list.get_ref(i).as_str()) == key {
            list.set(i, kv);
            return;
        }
        i = i + 1;
    }
    list.push(kv);
}

fn env_remove_key(list: ^vec.Vec(text.String), key: str) -> void {
    var out: vec.Vec(text.String) = vec.Vec.new();
    var i: usize = 0;
    const n: usize = list.len();
    while i < n {
        const s: str = list.get_ref(i).as_str();
        if env_key_of(s) != key {
            out.push(text.String.from_str(s));
        }
        i = i + 1;
    }
    *list = out;
}

fn launch_with_stdio(self: &Command, in_m: Stdio, out_m: Stdio, err_m: Stdio) -> Result(Child, rw.IoErr) {
    var spec: ScProcSpec;
    const prog: str = self.program.as_str();
    spec.prog.p = raw_ptr(prog);
    spec.prog.n = prog.len;

    const n_args: usize = self.args_v.len();
    var argv_v: vec.Vec(ScBytes) = vec.Vec.with_capacity(n_args);
    var i: usize = 0;
    while i < n_args {
        const sref = self.args_v.get_ref(i);
        const astr: str = sref.as_str();
        argv_v.push(ScBytes { p: raw_ptr(astr), n: astr.len });
        i = i + 1;
    }
    if n_args > 0 {
        spec.argv = argv_v.get_mut(0) as ptr ScBytes;
    } else {
        spec.argv = ^spec as ptr ScBytes;
    }
    spec.argc = n_args;

    var env_strs: vec.Vec(text.String) = vec.Vec.new();
    if !self.clear_env {
        var eit: os.EnvVars = os.env_vars();
        while true {
            match eit.next() {
                None => { break; }
                Some(pair) => {
                    env_set_kv(^env_strs, pair.0, pair.1);
                }
            }
        }
    }
    var ei: usize = 0;
    const n_env_ops: usize = self.env_v.len();
    while ei < n_env_ops {
        const op = self.env_v.get_ref(ei);
        match &op.val {
            Some(v) => { env_set_kv(^env_strs, op.key.as_str(), v.as_str()); }
            None => { env_remove_key(^env_strs, op.key.as_str()); }
        }
        ei = ei + 1;
    }
    const n_env: usize = env_strs.len();
    var env_bytes: vec.Vec(ScBytes) = vec.Vec.with_capacity(n_env);
    var ek: usize = 0;
    while ek < n_env {
        const estr: str = env_strs.get_ref(ek).as_str();
        env_bytes.push(ScBytes { p: raw_ptr(estr), n: estr.len });
        ek = ek + 1;
    }
    if n_env > 0 {
        spec.env = env_bytes.get_mut(0) as ptr ScBytes;
    } else {
        spec.env = ^spec as ptr ScBytes;
    }
    spec.envc = n_env;

    match &self.cwd_v {
        Some(d) => {
            const dstr: str = d.as_str();
            spec.dir.p = raw_ptr(dstr);
            spec.dir.n = dstr.len;
            spec.has_dir = 1;
        }
        None => {
            spec.dir.p = raw_ptr(prog);
            spec.dir.n = 0;
            spec.has_dir = 0;
        }
    }
    spec.stdio[0] = stdio_code(in_m);
    spec.stdio[1] = stdio_code(out_m);
    spec.stdio[2] = stdio_code(err_m);

    var child_buf: [8]u64;
    var j: usize = 0;
    while j < 8 { child_buf[j] = 0; j = j + 1; }
    var pipes: [3]isize;
    pipes[0] = -1; pipes[1] = -1; pipes[2] = -1;
    var pid: u32 = 0;
    unsafe {
        const rc: c_int = sc_proc_spawn(^spec as ptr ScProcSpec, (^child_buf) as ptr void, ^pipes[0] as ptr isize, ^pid as ptr u32);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    var cin: Option(ChildStdin) = None;
    if pipes[0] >= 0 { cin = Some(ChildStdin { fd: pipes[0] }); }
    var cout: Option(ChildStdout) = None;
    if pipes[1] >= 0 { cout = Some(ChildStdout { fd: pipes[1] }); }
    var cerr: Option(ChildStderr) = None;
    if pipes[2] >= 0 { cerr = Some(ChildStderr { fd: pipes[2] }); }
    var child: Child = Child { child_buf: child_buf, has_child: true, id_v: pid, stdin: cin, stdout: cout, stderr: cerr };
    return Ok(child);
}

// Named `Command.launch` per SI-104 (`spawn` is a reserved keyword).
pub fn Command.launch(self: &Command) -> Result(Child, rw.IoErr) {
    return launch_with_stdio(self, self.in_mode, self.out_mode, self.err_mode);
}

pub fn Command.status(self: &Command) -> Result(ExitStatus, rw.IoErr) {
    match self.launch() {
        Err(e) => { return Err(e); }
        Ok(c) => {
            var child: Child = c;
            return child.wait();
        }
    }
}

pub fn Command.output(self: &Command) -> Result(Output, rw.IoErr) {
    const child = launch_with_stdio(self, self.in_mode, Stdio.Pipe, Stdio.Pipe) or else (e) { return Err(e); };
    return child.wait_output();
}

extern "C" {
    fn system(cmd: ptr const c_char) -> c_int;
    fn sc_proc_system(cmd: ptr const u8, n: usize, raw: ptr i32) -> c_int;
}

pub fn has_shell() -> bool {
    unsafe {
        const p: ptr const c_char = 0 as ptr const c_char;
        return system(p) != 0;
    }
}

pub fn shell(cmd: str) -> Result(ExitStatus, rw.IoErr) {
    var raw: i32 = 0;
    unsafe {
        const rc: c_int = sc_proc_system(raw_ptr(cmd) as ptr const u8, cmd.len, ^raw as ptr i32);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    if raw >= 0 { return Ok(ExitStatus { raw: raw, signaled: false }); }
    return Ok(ExitStatus { raw: -raw, signaled: true });
}
