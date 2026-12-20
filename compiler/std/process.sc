// ============================================================================
// STATUS: EARLY DRAFT — verified with `safec check` only (NOT runtime-tested).
// This module was drafted during the M6 stdlib prototype pass and MUST be
// reviewed, audited against spec/lib/process.md, and runtime-tested once M7/M8 land.
//
// REVISIT-M7-RULES:
//   - Child drop contract: dropping a Child without calling wait() invokes
//     sc_proc_detach(handle) so no OS handle leaks.
//   - ChildStdin/ChildStdout/ChildStderr close their pipe fd exactly once in Drop.
//   - ExitStatus.success() iff code == 0 && signal == 0 (by proof).
// ============================================================================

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
    pub code: i32,
    pub signal: i32,
}

// TODO(M7-RULES): ensures(r == (self.code == 0 && self.signal == 0)) by proof.
pub fn ExitStatus.success(self: ExitStatus) -> bool {
    return self.code == 0 && self.signal == 0;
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
        const rc: c_int = sc_fs_write(self.fd, raw_ptr(data), data.len, ^n as ptr usize, 0);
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
        const rc: c_int = sc_fs_read(self.fd, raw_ptr(buf), cap, ^n as ptr usize, 0);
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
        const rc: c_int = sc_fs_read(self.fd, raw_ptr(buf), cap, ^n as ptr usize, 0);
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
    pub stdin: Option(ChildStdin),
    pub stdout: Option(ChildStdout),
    pub stderr: Option(ChildStderr),
}

pub fn Child.wait(self: ^Child) -> Result(ExitStatus, rw.IoErr) {
    var code: i32 = 0;
    var sig: i32 = 0;
    unsafe {
        const rc: c_int = sc_proc_wait((&self.child_buf as ptr const [8]u64) as ptr void, 0, 0, 1, ^code as ptr i32, ^sig as ptr i32);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    self.has_child = false;
    return Ok(ExitStatus { code: code, signal: sig });
}

pub fn Child.try_wait(self: ^Child) -> Result(Option(ExitStatus), rw.IoErr) {
    var done: c_int = 0;
    var code: i32 = 0;
    var sig: i32 = 0;
    unsafe {
        const rc: c_int = sc_proc_try_wait((&self.child_buf as ptr const [8]u64) as ptr void, ^done as ptr c_int,
                                           ^code as ptr i32, ^sig as ptr i32);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    if done == 0 { return Ok(None); }
    self.has_child = false;
    return Ok(Some(ExitStatus { code: code, signal: sig }));
}

pub fn Child.kill(self: ^Child) -> Result(void, rw.IoErr) {
    unsafe {
        const rc: c_int = sc_proc_kill((&self.child_buf as ptr const [8]u64) as ptr void, 0);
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

pub struct Command {
    program: text.String,
    args_v: vec.Vec(text.String),
    cwd_v: Option(text.String),
    in_mode: Stdio,
    out_mode: Stdio,
    err_mode: Stdio,
}

pub fn Command.new(program: str) -> Command {
    return Command {
        program: text.String.from_str(program),
        args_v: vec.Vec.new(),
        cwd_v: None,
        in_mode: Stdio.Inherit,
        out_mode: Stdio.Inherit,
        err_mode: Stdio.Inherit,
    };
}

pub fn Command.arg(self: ^Command, a: str) -> void {
    self.args_v.push(text.String.from_str(a));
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

// Named `Command.launch` per SI-104 (`spawn` is a reserved keyword).
// is currently a reserved keyword (E113). Rename back once lexer/spec aligns.
pub fn Command.launch(self: &Command) -> Result(Child, rw.IoErr) {
    var spec: ScProcSpec;
    const prog: str = self.program.as_str();
    spec.prog.p = raw_ptr(prog);
    spec.prog.n = prog.len;
    var argv: [64]ScBytes;
    var argc: usize = 0;
    var i: usize = 0;
    const n_args: usize = self.args_v.len();
    while i < n_args && i < 64 {
        const sref = self.args_v.get_ref(i);
        const astr: str = sref.as_str();
        argv[i].p = raw_ptr(astr);
        argv[i].n = astr.len;
        argc = argc + 1;
        i = i + 1;
    }
    if argc > 0 {
        spec.argv = ^argv[0] as ptr ScBytes;
    } else {
        spec.argv = ^spec as ptr ScBytes;
    }
    spec.argc = argc;
    spec.env = ^spec as ptr ScBytes;
    spec.envc = 0;
    spec.dir.p = raw_ptr(prog);
    spec.dir.n = 0;
    spec.has_dir = 0;
    spec.stdio[0] = stdio_code(self.in_mode);
    spec.stdio[1] = stdio_code(self.out_mode);
    spec.stdio[2] = stdio_code(self.err_mode);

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
    var child: Child = Child { child_buf: child_buf, has_child: true, stdin: cin, stdout: cout, stderr: cerr };
    return Ok(child);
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
