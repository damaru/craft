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

extern "C" {
    fn sc_proc_spawn(prog: ptr u8, prog_len: usize,
                     in_mode: c_int, out_mode: c_int, err_mode: c_int,
                     out_handle: ptr isize,
                     out_in_fd: ptr isize, out_out_fd: ptr isize, out_err_fd: ptr isize) -> c_int;
    fn sc_proc_wait(h: isize, out_code: ptr i32, out_sig: ptr i32) -> c_int;
    fn sc_proc_try_wait(h: isize, out_done: ptr c_int, out_code: ptr i32, out_sig: ptr i32) -> c_int;
    fn sc_proc_kill(h: isize) -> c_int;
    fn sc_proc_detach(h: isize) -> void;
    fn sc_proc_pipe_read(fd: isize, buf: ptr u8, cap: usize, out_n: ptr usize) -> c_int;
    fn sc_proc_pipe_write(fd: isize, buf: ptr u8, len: usize, out_n: ptr usize) -> c_int;
    fn sc_proc_pipe_close(fd: isize) -> void;
}

pub enum Stdio {
    Inherit,
    Pipe,
    Null,
}

fn stdio_code(s: Stdio) -> c_int {
    match s {
        Stdio.Inherit => { return 0; }
        Stdio.Pipe    => { return 1; }
        Stdio.Null    => { return 2; }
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
        const rc: c_int = sc_proc_pipe_write(self.fd, raw_ptr(data), data.len, ^n as ptr usize);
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
        unsafe { sc_proc_pipe_close(self.fd); }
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
        const rc: c_int = sc_proc_pipe_read(self.fd, raw_ptr(buf), cap, ^n as ptr usize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(n);
}

pub fn ChildStdout.drop(self: ^ChildStdout) -> void {
    if self.fd >= 0 {
        unsafe { sc_proc_pipe_close(self.fd); }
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
        const rc: c_int = sc_proc_pipe_read(self.fd, raw_ptr(buf), cap, ^n as ptr usize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(n);
}

pub fn ChildStderr.drop(self: ^ChildStderr) -> void {
    if self.fd >= 0 {
        unsafe { sc_proc_pipe_close(self.fd); }
        self.fd = -1;
    }
}

satisfy Drop(ChildStderr) { const drop = ChildStderr.drop; }
satisfy rw.Reader(ChildStderr) { const read = ChildStderr.read; }

// ---- Child handle ----

// TODO(M7-RULES): Drop contract: if handle >= 0 (not yet waited), calls
// sc_proc_detach(handle) and sets handle = -1.
pub struct Child {
    handle: isize,
    pub stdin: Option(ChildStdin),
    pub stdout: Option(ChildStdout),
    pub stderr: Option(ChildStderr),
}

pub fn Child.wait(self: ^Child) -> Result(ExitStatus, rw.IoErr) {
    var code: i32 = 0;
    var sig: i32 = 0;
    unsafe {
        const rc: c_int = sc_proc_wait(self.handle, ^code as ptr i32, ^sig as ptr i32);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    self.handle = -1;
    return Ok(ExitStatus { code: code, signal: sig });
}

pub fn Child.try_wait(self: ^Child) -> Result(Option(ExitStatus), rw.IoErr) {
    var done: c_int = 0;
    var code: i32 = 0;
    var sig: i32 = 0;
    unsafe {
        const rc: c_int = sc_proc_try_wait(self.handle, ^done as ptr c_int,
                                           ^code as ptr i32, ^sig as ptr i32);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    if done == 0 { return Ok(None); }
    self.handle = -1;
    return Ok(Some(ExitStatus { code: code, signal: sig }));
}

pub fn Child.kill(self: ^Child) -> Result(void, rw.IoErr) {
    unsafe {
        const rc: c_int = sc_proc_kill(self.handle);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok();
}

pub fn Child.drop(self: ^Child) -> void {
    if self.handle >= 0 {
        unsafe { sc_proc_detach(self.handle); }
        self.handle = -1;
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

// TODO(CB-014): spec/lib/process.md names this `Command.spawn`, but `spawn`
// is currently a reserved keyword (E113). Rename back once lexer/spec aligns.
pub fn Command.launch(self: &Command) -> Result(Child, rw.IoErr) {
    var h: isize = -1;
    var ifd: isize = -1;
    var ofd: isize = -1;
    var efd: isize = -1;
    const prog: str = self.program.as_str();
    unsafe {
        const rc: c_int = sc_proc_spawn(raw_ptr(prog), prog.len,
                                        stdio_code(self.in_mode),
                                        stdio_code(self.out_mode),
                                        stdio_code(self.err_mode),
                                        ^h as ptr isize,
                                        ^ifd as ptr isize,
                                        ^ofd as ptr isize,
                                        ^efd as ptr isize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    var cin: Option(ChildStdin) = None;
    if ifd >= 0 { cin = Some(ChildStdin { fd: ifd }); }
    var cout: Option(ChildStdout) = None;
    if ofd >= 0 { cout = Some(ChildStdout { fd: ofd }); }
    var cerr: Option(ChildStderr) = None;
    if efd >= 0 { cerr = Some(ChildStderr { fd: efd }); }
    return Ok(Child { handle: h, stdin: cin, stdout: cout, stderr: cerr });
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
