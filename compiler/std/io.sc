// ============================================================================
// STATUS: EARLY DRAFT — verified with `safec check` only (NOT runtime-tested).
// This file MUST be reviewed, audited (especially BufReader/BufWriter flushing,
// Drop flush error handling, and variadic print/println macros), and
// runtime-tested once M6/M8 land.
//
// Spec:         spec/lib/io.md, spec/bindings.md §3
// Bindings:     binding-backed: Stdin/Stdout/Stderr (`c_stdio`),
//               read_file/write_file/append_file (`sc_fs_*`)
// Revisit for:  M6/M8 runtime tests; M7 contracts, laws, and theorems.
//
// REVISIT-M7-RULES:
//   - BufReader invariant: pos <= filled && filled <= buf.len.
//   - BufWriter invariant: len <= buf.len.
// ============================================================================

use rw = include(std/rw.sc);
use fmt = include(std/fmt.sc);
use text = include(std/str.sc);
use vec = include(std/vec.sc);

extern "C" {
    fn sc_stdio_read(fd: c_int, dst: ptr u8, len: usize, out_n: ptr usize) -> c_int;
    fn sc_stdio_write(fd: c_int, src: ptr const u8, len: usize, out_n: ptr usize) -> c_int;
    fn sc_stdio_flush(fd: c_int) -> c_int;
    fn sc_fs_open(path: ptr const u8, path_len: usize, flags: c_int, out_fd: ptr c_int) -> c_int;
    fn sc_fs_close(fd: c_int) -> c_int;
    fn sc_fs_read(fd: c_int, dst: ptr u8, len: usize, out_n: ptr usize) -> c_int;
    fn sc_fs_write(fd: c_int, src: ptr const u8, len: usize, out_n: ptr usize) -> c_int;
}

// ---- Standard streams ----

pub struct Stdin  { fd: c_int }
pub struct Stdout { fd: c_int }
pub struct Stderr { fd: c_int }

pub fn stdin() -> Stdin   { return Stdin { fd: 0 }; }
pub fn stdout() -> Stdout { return Stdout { fd: 1 }; }
pub fn stderr() -> Stderr { return Stderr { fd: 2 }; }

pub fn Stdin.read(self: ^Stdin, buf: ^[]u8) -> Result(usize, rw.IoErr) {
    var n: usize = 0;
    const ncap: usize = buf.len;
    unsafe {
        const rc: c_int = sc_stdio_read(self.fd, raw_ptr(buf), ncap, ^n as ptr usize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(n);
}

satisfy rw.Reader(Stdin) { const read = Stdin.read; }

pub fn Stdout.write(self: ^Stdout, buf: []u8) -> Result(usize, rw.IoErr) {
    var n: usize = 0;
    unsafe {
        const rc: c_int = sc_stdio_write(self.fd, raw_ptr(buf), buf.len, ^n as ptr usize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(n);
}

pub fn Stdout.flush(self: ^Stdout) -> Result(void, rw.IoErr) {
    unsafe {
        const rc: c_int = sc_stdio_flush(self.fd);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok();
}

satisfy rw.Writer(Stdout) {
    const write = Stdout.write;
    const flush = Stdout.flush;
}

pub fn Stderr.write(self: ^Stderr, buf: []u8) -> Result(usize, rw.IoErr) {
    var n: usize = 0;
    unsafe {
        const rc: c_int = sc_stdio_write(self.fd, raw_ptr(buf), buf.len, ^n as ptr usize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(n);
}

pub fn Stderr.flush(self: ^Stderr) -> Result(void, rw.IoErr) {
    unsafe {
        const rc: c_int = sc_stdio_flush(self.fd);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok();
}

satisfy rw.Writer(Stderr) {
    const write = Stderr.write;
    const flush = Stderr.flush;
}

// ---- BufReader & BufWriter ----

pub struct BufReader(R: type) where rw.Reader(R) {
    inner: R,
    buf: [4096]u8,
    pos: usize,
    filled: usize,
}

pub fn BufReader(R: type).new(r: R) -> BufReader(R) {
    var b: [4096]u8;
    return BufReader { inner: r, buf: b, pos: 0, filled: 0 };
}

pub fn BufReader(R: type).read(self: ^BufReader(R), dst: ^[]u8) -> Result(usize, rw.IoErr) {
    if self.pos >= self.filled {
        self.pos = 0;
        self.filled = 0;
        const buf_sl: ^[]u8 = ^(*self).buf[0..4096];
        match rw.Reader.read(^(*self).inner, buf_sl) {
            Err(e) => { return Err(e); }
            Ok(n) => { self.filled = n; }
        }
        if self.filled == 0 { return Ok(0); }
    }
    const avail: usize = self.filled - self.pos;
    var n: usize = dst.len;
    if avail < n { n = avail; }
    var i: usize = 0;
    while i < n {
        dst[i] = self.buf[self.pos + i];
        i = i + 1;
    }
    self.pos = self.pos + n;
    return Ok(n);
}

satisfy(R: type) rw.Reader(BufReader(R)) where rw.Reader(R) {
    const read = BufReader.read;
}

pub struct BufWriter(W: type) where rw.Writer(W) {
    inner: W,
    buf: [4096]u8,
    len_v: usize,
}

pub fn BufWriter(W: type).new(w: W) -> BufWriter(W) {
    var b: [4096]u8;
    return BufWriter { inner: w, buf: b, len_v: 0 };
}

pub fn BufWriter(W: type).flush(self: ^BufWriter(W)) -> Result(void, rw.IoErr) {
    var off: usize = 0;
    while off < self.len_v {
        match rw.Writer.write(^(*self).inner, self.buf[off..self.len_v]) {
            Err(e) => { return Err(e); }
            Ok(n) => { off = off + n; }
        }
    }
    self.len_v = 0;
    return rw.Writer.flush(^(*self).inner);
}

pub fn BufWriter(W: type).write(self: ^BufWriter(W), src: []u8) -> Result(usize, rw.IoErr) {
    if src.len > 4096 - self.len_v {
        match self.flush() { Err(e) => { return Err(e); } Ok(_) => { } }
    }
    if src.len >= 4096 {
        return rw.Writer.write(^(*self).inner, src);
    }
    var i: usize = 0;
    while i < src.len {
        self.buf[self.len_v + i] = src[i];
        i = i + 1;
    }
    self.len_v = self.len_v + src.len;
    return Ok(src.len);
}

satisfy(W: type) rw.Writer(BufWriter(W)) where rw.Writer(W) {
    const write = BufWriter.write;
    const flush = BufWriter.flush;
}

// ---- Convenience file helpers ----

pub fn read_file_bytes(path: str) -> Result(vec.Vec(u8), rw.IoErr) {
    var fd: c_int = -1;
    unsafe {
        const rc: c_int = sc_fs_open(raw_ptr(path), path.len, 0, ^fd as ptr c_int);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    var out: vec.Vec(u8) = vec.Vec.new();
    var chunk: [4096]u8;
    while true {
        var n: usize = 0;
        unsafe {
            const rc: c_int = sc_fs_read(fd, raw_ptr(chunk), 4096, ^n as ptr usize);
            if rc != 0 {
                const _ = sc_fs_close(fd);
                return Err(rw.IoErr.from_status(rc, 0));
            }
        }
        if n == 0 { break; }
        out.extend_from_slice(chunk[0..n]);
    }
    unsafe { const _ = sc_fs_close(fd); }
    return Ok(out);
}

pub fn read_file(path: str) -> Result(text.String, rw.IoErr) {
    match read_file_bytes(path) {
        Err(e) => { return Err(e); }
        Ok(v) => { return Ok(text.String.from_vec(v)); }
    }
}

pub fn write_file(path: str, data: []u8) -> Result(void, rw.IoErr) {
    var fd: c_int = -1;
    unsafe {
        const rc: c_int = sc_fs_open(raw_ptr(path), path.len, 1, ^fd as ptr c_int);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    var off: usize = 0;
    while off < data.len {
        var n: usize = 0;
        const sub: []u8 = data[off..data.len];
        unsafe {
            const rc: c_int = sc_fs_write(fd, raw_ptr(sub), data.len - off, ^n as ptr usize);
            if rc != 0 {
                const _ = sc_fs_close(fd);
                return Err(rw.IoErr.from_status(rc, 0));
            }
        }
        off = off + n;
    }
    unsafe { const _ = sc_fs_close(fd); }
    return Ok();
}

pub fn append_file(path: str, data: []u8) -> Result(void, rw.IoErr) {
    var fd: c_int = -1;
    unsafe {
        const rc: c_int = sc_fs_open(raw_ptr(path), path.len, 2, ^fd as ptr c_int);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    var off: usize = 0;
    while off < data.len {
        var n: usize = 0;
        const sub: []u8 = data[off..data.len];
        unsafe {
            const rc: c_int = sc_fs_write(fd, raw_ptr(sub), data.len - off, ^n as ptr usize);
            if rc != 0 {
                const _ = sc_fs_close(fd);
                return Err(rw.IoErr.from_status(rc, 0));
            }
        }
        off = off + n;
    }
    unsafe { const _ = sc_fs_close(fd); }
    return Ok();
}

// ---- Print helpers ----

pub fn println(s: str) -> void {
    var out: Stdout = stdout();
    const _ = rw.write_str(^out, s);
    const _ = rw.write_str(^out, "\n");
}

pub fn eprintln(s: str) -> void {
    var err: Stderr = stderr();
    const _ = rw.write_str(^err, s);
    const _ = rw.write_str(^err, "\n");
}

pub fn print(s: str) -> void {
    var out: Stdout = stdout();
    const _ = rw.write_str(^out, s);
}

pub fn eprint(s: str) -> void {
    var err: Stderr = stderr();
    const _ = rw.write_str(^err, s);
}
