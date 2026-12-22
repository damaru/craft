// ============================================================================
// STATUS: RUNTIME-TESTED — verified with `safec check` and `compiler/tests/stdlib/`.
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
use cstdio = cinclude("stdio.h");

extern "C" {
    fn sc_stdio_lock() -> void;
    fn sc_stdio_unlock() -> void;
    fn sc_errno_get() -> c_int;
    fn sc_fs_open(p: ptr const u8, n: usize, flags: u32, mode: u32, out_h: ptr isize) -> c_int;
    fn sc_fs_close(h: isize) -> c_int;
    fn sc_fs_read(h: isize, buf: ptr u8, n: usize, got: ptr usize, cancellable: c_int) -> c_int;
    fn sc_fs_write(h: isize, buf: ptr const u8, n: usize, sent: ptr usize, cancellable: c_int) -> c_int;
    fn sc_fs_sync(h: isize, data_only: c_int) -> c_int;
}

// ---- Standard streams ----
// C99 stdin/stdout/stderr objects (spec/lib/io.md §9); the handles are
// zero-sized markers and share the C stream state.

pub struct Stdin  { }
pub struct Stdout { }
pub struct Stderr { }

pub fn stdin() -> Stdin   { return Stdin { }; }
pub fn stdout() -> Stdout { return Stdout { }; }
pub fn stderr() -> Stderr { return Stderr { }; }

pub fn Stdin.read(self: ^Stdin, buf: ^[]u8) -> Result(usize, rw.IoErr) {
    const _ = self;
    const ncap: usize = buf.len;
    var n: usize = 0;
    var bad: c_int = 0;
    unsafe {
        n = cstdio.fread(raw_ptr(buf) as ptr void, 1, ncap, cstdio.stdin);
        if n < ncap { bad = cstdio.ferror(cstdio.stdin); }
    }
    if bad != 0 {
        unsafe { return Err(rw.IoErr.from_errno(sc_errno_get())); }
    }
    return Ok(n);
}

satisfy rw.Reader(Stdin) { const read = Stdin.read; }

pub fn Stdout.write(self: ^Stdout, buf: []u8) -> Result(usize, rw.IoErr) {
    const _ = self;
    var n: usize = 0;
    var bad: c_int = 0;
    unsafe {
        n = cstdio.fwrite(raw_ptr(buf) as ptr const void, 1, buf.len, cstdio.stdout);
        if n < buf.len { bad = cstdio.ferror(cstdio.stdout); }
    }
    if bad != 0 {
        unsafe { return Err(rw.IoErr.from_errno(sc_errno_get())); }
    }
    return Ok(n);
}

pub fn Stdout.flush(self: ^Stdout) -> Result(void, rw.IoErr) {
    const _ = self;
    var rc: c_int = 0;
    unsafe { rc = cstdio.fflush(cstdio.stdout); }
    if rc != 0 {
        unsafe { return Err(rw.IoErr.from_errno(sc_errno_get())); }
    }
    return Ok();
}

satisfy rw.Writer(Stdout) {
    const write = Stdout.write;
    const flush = Stdout.flush;
}

pub fn Stderr.write(self: ^Stderr, buf: []u8) -> Result(usize, rw.IoErr) {
    const _ = self;
    var n: usize = 0;
    var bad: c_int = 0;
    unsafe {
        n = cstdio.fwrite(raw_ptr(buf) as ptr const void, 1, buf.len, cstdio.stderr);
        if n < buf.len { bad = cstdio.ferror(cstdio.stderr); }
    }
    if bad != 0 {
        unsafe { return Err(rw.IoErr.from_errno(sc_errno_get())); }
    }
    return Ok(n);
}

pub fn Stderr.flush(self: ^Stderr) -> Result(void, rw.IoErr) {
    const _ = self;
    var rc: c_int = 0;
    unsafe { rc = cstdio.fflush(cstdio.stderr); }
    if rc != 0 {
        unsafe { return Err(rw.IoErr.from_errno(sc_errno_get())); }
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
    buf: vec.Vec(u8),
    pos: usize,
    filled: usize,
}

pub fn BufReader(R: type).new(r: R) -> BufReader(R) where rw.Reader(R) {
    return BufReader.with_capacity(8192, r);
}

pub fn BufReader(R: type).with_capacity(cap: usize, r: R) -> BufReader(R) where rw.Reader(R) {
    var c: usize = cap;
    if c == 0 { c = 1; }
    var b: vec.Vec(u8) = vec.Vec.with_capacity(c);
    b.resize(c, 0);
    return BufReader { inner: r, buf: b, pos: 0, filled: 0 };
}

pub fn BufReader(R: type).read(self: ^BufReader(R), dst: ^[]u8) -> Result(usize, rw.IoErr) where rw.Reader(R) {
    if dst.len == 0 { return Ok(0); }
    if self.pos >= self.filled {
        self.pos = 0;
        self.filled = 0;
        const buf_sl: ^[]u8 = self.buf.as_slice_mut();
        match self.inner.read(buf_sl) {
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

pub fn BufReader(R: type).buffered(self: ref(BufReader(R))) -> usize where rw.Reader(R) {
    return self.filled - self.pos;
}

pub fn BufReader(R: type).fill_buf(a: lifetime, self: mut(a, BufReader(R))) -> Result(slice(a, u8), rw.IoErr) where rw.Reader(R) {
    if self.pos >= self.filled {
        self.pos = 0;
        self.filled = 0;
        const buf_sl: ^[]u8 = self.buf.as_slice_mut();
        match self.inner.read(buf_sl) {
            Err(e) => { return Err(e); }
            Ok(n) => { self.filled = n; }
        }
    }
    const s: slice(a, u8) = self.buf[self.pos..self.filled];
    return Ok(s);
}

pub fn BufReader(R: type).consume(self: mut(BufReader(R)), n: usize) -> void where rw.Reader(R) {
    if n > self.buffered() { trap("BufReader.consume: n exceeds buffered bytes"); }
    self.pos = self.pos + n;
}

pub fn BufReader(R: type).read_until(self: mut(BufReader(R)), delim: u8, out: ^vec.Vec(u8)) -> Result(usize, rw.IoErr) where rw.Reader(R) {
    var total: usize = 0;
    var one: [1]u8;
    while true {
        match self.read(^one[0..1]) {
            Ok(n) => {
                if n == 0 { return Ok(total); }
                const b: u8 = one[0];
                out.push(b);
                total = total + 1;
                if b == delim { return Ok(total); }
            }
            Err(e) => {
                if e.kind == rw.IoErrKind.Interrupted { continue; }
                return Err(e);
            }
        }
    }
    return Ok(total);
}

pub fn BufReader(R: type).read_line(self: mut(BufReader(R)), out: ^vec.Vec(u8)) -> Result(usize, rw.IoErr) where rw.Reader(R) {
    return self.read_until(10, out);
}

pub fn BufReader(R: type).into_inner(self: BufReader(R)) -> R where rw.Reader(R) {
    const BufReader { inner, buf, pos: _, filled: _ } = self;
    drop(buf);
    return inner;
}

satisfy(R: type) rw.Reader(BufReader(R)) where rw.Reader(R) {
    const read = BufReader.read;
}

pub struct BufWriter(W: type) where rw.Writer(W) {
    inner: Option(W),
    buf: vec.Vec(u8),
    len_v: usize,
}

pub fn BufWriter(W: type).new(w: W) -> BufWriter(W) where rw.Writer(W) {
    return BufWriter.with_capacity(8192, w);
}

pub fn BufWriter(W: type).with_capacity(cap: usize, w: W) -> BufWriter(W) where rw.Writer(W) {
    var c: usize = cap;
    if c == 0 { c = 1; }
    var b: vec.Vec(u8) = vec.Vec.with_capacity(c);
    b.resize(c, 0);
    return BufWriter { inner: Some(w), buf: b, len_v: 0 };
}
pub fn BufWriter(W: type).flush(self: ^BufWriter(W)) -> Result(void, rw.IoErr) where rw.Writer(W) {
    var off: usize = 0;
    while off < self.len_v {
        match ^self.inner {
            Option.Some(win) => {
                const all: []u8 = self.buf.as_slice();
                const chunk: []u8 = all[off..self.len_v];
                match rw.Writer.write(^win, chunk) {
                    Err(e) => {
                        if e.kind == rw.IoErrKind.Interrupted { continue; }
                        if off > 0 {
                            const rem: usize = self.len_v - off;
                            var i: usize = 0;
                            while i < rem {
                                self.buf[i] = self.buf[off + i];
                                i = i + 1;
                            }
                            self.len_v = rem;
                        }
                        return Err(e);
                    }
                    Ok(n) => {
                        if n == 0 {
                            if off > 0 {
                                const rem: usize = self.len_v - off;
                                var i: usize = 0;
                                while i < rem {
                                    self.buf[i] = self.buf[off + i];
                                    i = i + 1;
                                }
                                self.len_v = rem;
                            }
                            return Err(rw.IoErr { kind: rw.IoErrKind.Other, os: 0 });
                        }
                        off = off + n;
                    }
                }
            }
            Option.None => {
                return Err(rw.IoErr { kind: rw.IoErrKind.Other, os: 0 });
            }
        }
    }
    self.len_v = 0;
    match ^self.inner {
        Option.Some(win) => { return rw.Writer.flush(^win); }
        Option.None => { return Err(rw.IoErr { kind: rw.IoErrKind.Other, os: 0 }); }
    }
}

pub fn buf_writer_drop(W: type, self: ^BufWriter(W)) -> void where rw.Writer(W) {
    if self.len_v > 0 {
        const _ = self.flush();
    }
}

satisfy(W: type) Drop(BufWriter(W)) where rw.Writer(W) {
    const drop = buf_writer_drop;
}

pub fn BufWriter(W: type).write(self: ^BufWriter(W), src: []u8) -> Result(usize, rw.IoErr) where rw.Writer(W) {
    const cap: usize = self.buf.len();
    if src.len > cap - self.len_v {
        match self.flush() { Err(e) => { return Err(e); } Ok(_) => { } }
    }
    if src.len >= cap {
        match ^self.inner {
            Option.Some(win) => { return rw.Writer.write(win, src); }
            Option.None => { return Err(rw.IoErr { kind: rw.IoErrKind.Other, os: 0 }); }
        }
    }
    var i: usize = 0;
    while i < src.len {
        self.buf[self.len_v + i] = src[i];
        i = i + 1;
    }
    self.len_v = self.len_v + src.len;
    return Ok(src.len);
}

pub fn BufWriter(W: type).into_inner(self: BufWriter(W)) -> Result(W, rw.IoErr) where rw.Writer(W) {
    var s: BufWriter(W) = self;
    match s.flush() {
        Err(e) => { return Err(e); }
        Ok(_) => { }
    }
    const opt: Option(W) = take(^s.inner);
    match opt {
        Option.Some(w) => { return Ok(w); }
        Option.None => { return Err(rw.IoErr { kind: rw.IoErrKind.Other, os: 0 }); }
    }
}

satisfy(W: type) rw.Writer(BufWriter(W)) where rw.Writer(W) {
    const write = BufWriter.write;
    const flush = BufWriter.flush;
}

// ---- Convenience file helpers ----

pub fn read_file_bytes(path: str) -> Result(vec.Vec(u8), rw.IoErr) {
    var fd: isize = -1;
    unsafe {
        const rc: c_int = sc_fs_open(raw_ptr(path), path.len, 1, 0, ^fd as ptr isize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    var out: vec.Vec(u8) = vec.Vec.new();
    var chunk: [4096]u8;
    while true {
        var n: usize = 0;
        unsafe {
            const rc: c_int = sc_fs_read(fd, raw_ptr(chunk), 4096, ^n as ptr usize, 0);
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
    var fd: isize = -1;
    unsafe {
        const rc: c_int = sc_fs_open(raw_ptr(path), path.len, 26, 420, ^fd as ptr isize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    var off: usize = 0;
    while off < data.len {
        var n: usize = 0;
        const sub: []u8 = data[off..data.len];
        unsafe {
            const rc: c_int = sc_fs_write(fd, raw_ptr(sub), data.len - off, ^n as ptr usize, 0);
            if rc != 0 {
                const _ = sc_fs_close(fd);
                return Err(rw.IoErr.from_status(rc, 0));
            }
        }
        if n == 0 {
            unsafe { const _ = sc_fs_close(fd); }
            return Err(rw.IoErr { kind: rw.IoErrKind.Other, os: 0 });
        }
        off = off + n;
    }
    unsafe {
        const crc: c_int = sc_fs_close(fd);
        if crc != 0 { return Err(rw.IoErr.from_status(crc, 0)); }
    }
    return Ok();
}

pub fn append_file(path: str, data: []u8) -> Result(void, rw.IoErr) {
    var fd: isize = -1;
    unsafe {
        const rc: c_int = sc_fs_open(raw_ptr(path), path.len, 22, 420, ^fd as ptr isize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    var off: usize = 0;
    while off < data.len {
        var n: usize = 0;
        const sub: []u8 = data[off..data.len];
        unsafe {
            const rc: c_int = sc_fs_write(fd, raw_ptr(sub), data.len - off, ^n as ptr usize, 0);
            if rc != 0 {
                const _ = sc_fs_close(fd);
                return Err(rw.IoErr.from_status(rc, 0));
            }
        }
        if n == 0 {
            unsafe { const _ = sc_fs_close(fd); }
            return Err(rw.IoErr { kind: rw.IoErrKind.Other, os: 0 });
        }
        off = off + n;
    }
    unsafe {
        const crc: c_int = sc_fs_close(fd);
        if crc != 0 { return Err(rw.IoErr.from_status(crc, 0)); }
    }
    return Ok();
}

// ---- Print helpers ----

// Expansion helper shared by print/println/eprint/eprintln and try_print*.
// Each recursive step removes one `rest` argument, so the recursion is
// structurally decreasing and ends after rest.len steps (also bounded by the
// compiler's compile-time fuel and depth limits).
comptime fn print_args(pn: token, first: expr, rest: ...expr) -> stmt {
    if rest.len == 0 {
        return quote {
            $pn.arg(&($first));
        };
    }
    return quote {
        $pn.arg(&($first));
        print_args($pn, $rest);
    };
}

pub comptime fn println(xs: ...expr) -> stmt {
    const pn: token = quote { io_p };
    if xs.len == 0 {
        return quote {
            {
                var $pn = Printer.begin(false);
                const _ = $pn.end(true);
            }
        };
    }
    return quote {
        {
            var $pn = Printer.begin(false);
            print_args($pn, $xs);
            const _ = $pn.end(true);
        }
    };
}

pub comptime fn eprintln(xs: ...expr) -> stmt {
    const pn: token = quote { io_p };
    if xs.len == 0 {
        return quote {
            {
                var $pn = Printer.begin(true);
                const _ = $pn.end(true);
            }
        };
    }
    return quote {
        {
            var $pn = Printer.begin(true);
            print_args($pn, $xs);
            const _ = $pn.end(true);
        }
    };
}

pub comptime fn print(xs: ...expr) -> stmt {
    const pn: token = quote { io_p };
    if xs.len == 0 {
        return quote {
            {
                var $pn = Printer.begin(false);
                const _ = $pn.end(false);
            }
        };
    }
    return quote {
        {
            var $pn = Printer.begin(false);
            print_args($pn, $xs);
            const _ = $pn.end(false);
        }
    };
}

pub comptime fn eprint(xs: ...expr) -> stmt {
    const pn: token = quote { io_p };
    if xs.len == 0 {
        return quote {
            {
                var $pn = Printer.begin(true);
                const _ = $pn.end(false);
            }
        };
    }
    return quote {
        {
            var $pn = Printer.begin(true);
            print_args($pn, $xs);
            const _ = $pn.end(false);
        }
    };
}

// ---- P2 surface: flush, read_to_end, Printer, Lines, try_print* ----

pub fn flush_stdout() -> Result(void, rw.IoErr) {
    var out: Stdout = stdout();
    return out.flush();
}

pub fn read_to_end(R: type, r: mut(R), out: mut(vec.Vec(u8))) -> Result(usize, rw.IoErr) where rw.Reader(R) {
    var total: usize = 0;
    var buf: [4096]u8;
    while true {
        match r.read(^buf[0..4096]) {
            Ok(n) => {
                if n == 0 { return Ok(total); }
                out.extend_from_slice(buf[0..n]);
                total = total + n;
            }
            Err(e) => {
                if e.kind == rw.IoErrKind.Interrupted { continue; }
                return Err(e);
            }
        }
    }
}

pub struct Printer {
    to_stderr: bool,
    first: bool,
    err: Option(rw.IoErr),
    held: bool,
}

pub fn Printer.begin(to_stderr: bool) -> Printer {
    unsafe { sc_stdio_lock(); }
    return Printer { to_stderr: to_stderr, first: true, err: None, held: true };
}

pub fn Printer.arg(T: type, self: ^Printer, v: ref(T)) where fmt.Format(T) {
    match self.err {
        Some(_) => { return; }
        None => { }
    }
    const sep: bool = !self.first;
    self.first = false;
    if self.to_stderr {
        var w: Stderr = stderr();
        if sep {
            var sp: [1]u8 = [32];
            match rw.write_all(^w, sp[0..1]) {
                Err(e) => { self.err = Some(e); return; }
                Ok(_) => { }
            }
        }
        match fmt.write(^w, v) {
            Err(e) => { self.err = Some(fmt_to_ioerr(e)); }
            Ok(_) => { }
        }
    } else {
        var w: Stdout = stdout();
        if sep {
            var sp: [1]u8 = [32];
            match rw.write_all(^w, sp[0..1]) {
                Err(e) => { self.err = Some(e); return; }
                Ok(_) => { }
            }
        }
        match fmt.write(^w, v) {
            Err(e) => { self.err = Some(fmt_to_ioerr(e)); }
            Ok(_) => { }
        }
    }
}

fn fmt_to_ioerr(e: fmt.FmtErr) -> rw.IoErr {
    match e {
        fmt.FmtErr.Full => { return rw.IoErr { kind: rw.IoErrKind.OutOfSpace, os: 0 }; }
        fmt.FmtErr.Sink(ioe) => { return ioe; }
    }
}

fn write_one_byte(to_stderr: bool, b: u8) -> Result(void, rw.IoErr) {
    var tmp: [1]u8 = [b];
    if to_stderr {
        var w: Stderr = stderr();
        match rw.write_all(^w, tmp[0..1]) {
            Ok(_) => { return Ok(); }
            Err(e) => { return Err(e); }
        }
    } else {
        var w: Stdout = stdout();
        match rw.write_all(^w, tmp[0..1]) {
            Ok(_) => { return Ok(); }
            Err(e) => { return Err(e); }
        }
    }
}

pub fn Printer.end(self: ^Printer, newline: bool) -> Result(void, rw.IoErr) {
    const had_err: Option(rw.IoErr) = self.err;
    match had_err {
        Some(e) => {
            self.release();
            return Err(e);
        }
        None => { }
    }
    if newline {
        match write_one_byte(self.to_stderr, 10) {
            Err(e) => { self.release(); return Err(e); }
            Ok(_) => { }
        }
    }
    self.release();
    return Ok();
}

pub fn Printer.release(self: ^Printer) {
    if self.held {
        self.held = false;
        unsafe { sc_stdio_unlock(); }
    }
}

pub fn Printer.drop(self: ^Printer) -> void {
    self.release();
}

satisfy Drop(Printer) {
    const drop = Printer.drop;
}

pub comptime fn try_print(xs: ...expr) -> expr {
    const pn: token = quote { io_p };
    if xs.len == 0 {
        return quote {
            {
                var $pn = Printer.begin(false);
                $pn.end(false)
            }
        };
    }
    return quote {
        {
            var $pn = Printer.begin(false);
            print_args($pn, $xs);
            $pn.end(false)
        }
    };
}

pub comptime fn try_println(xs: ...expr) -> expr {
    const pn: token = quote { io_p };
    if xs.len == 0 {
        return quote {
            {
                var $pn = Printer.begin(false);
                $pn.end(true)
            }
        };
    }
    return quote {
        {
            var $pn = Printer.begin(false);
            print_args($pn, $xs);
            $pn.end(true)
        }
    };
}

pub struct Lines(a: lifetime, R: type) where rw.Reader(R) {
    reader: mut(a, BufReader(R)),
    done: bool,
}

pub fn BufReader(R: type).lines(a: lifetime, self: mut(a, BufReader(R))) -> Lines(a, R) where rw.Reader(R) {
    return Lines { reader: self, done: false };
}

pub fn Lines(a: lifetime, R: type).next(self: ^Lines(a, R)) -> Option(Result(text.String, rw.IoErr)) where rw.Reader(R) {
    if self.done { return None; }
    var out: text.String = text.String.new();
    var one: [1]u8;
    while true {
        match self.reader.read(^one[0..1]) {
            Ok(n) => {
                if n == 0 {
                    self.done = true;
                    if out.len() == 0 { return None; }
                    return Some(Ok(out));
                }
                const b: u8 = one[0];
                if b == 10 {
                    var strip: bool = false;
                    if out.len() > 0 {
                        const bs: []u8 = out.as_bytes();
                        if bs[out.len() - 1] == 13 { strip = true; }
                    }
                    if strip { out.truncate(out.len() - 1); }
                    return Some(Ok(out));
                }
                out.push_byte(b);
            }
            Err(e) => {
                if e.kind == rw.IoErrKind.Interrupted { continue; }
                self.done = true;
                return Some(Err(e));
            }
        }
    }
    return None;
}
