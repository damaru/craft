// ============================================================================
// STATUS: RUNTIME-TESTED — verified with `safec check` and `compiler/tests/stdlib/`.
// This file MUST be reviewed, audited, and runtime-tested once M6/M8 lowering
// and bindings land.
//
// Spec:         spec/lib/rw.md
// Bindings:     none (Tier 1, freestanding)
// Revisit for:  M6 runtime tests; M7 contracts, laws, and theorems.
//
// REVISIT-M7-RULES:
//   - Reader.read: ensures(Ok(n) => n <= buf.len).
//   - Writer.write: ensures(Ok(n) => n <= buf.len).
//   - SliceReader: invariant pos <= data.len; remaining() == data.len - pos.
//   - SliceWriter: invariant len <= buf.len; written().len == len.
//   - read_exact / write_all / copy_all: loop termination decreases(rem)
//     assuming forward progress from Reader/Writer.
// ============================================================================

use error = include(std/error.sc);
use mem = include(std/mem.sc);

pub enum IoErrKind {
    NotFound,
    PermissionDenied,
    AlreadyExists,
    WouldBlock,
    Interrupted,
    TimedOut,
    UnexpectedEof,
    BrokenPipe,
    InvalidInput,
    OutOfSpace,
    Cancelled,
    Other,
}

pub struct IoErr {
    pub kind: IoErrKind,
    pub os: i32,
}

pub fn IoErr.message(a: lifetime, self: ref(a, IoErr)) -> str(a) {
    match self.kind {
        IoErrKind.NotFound         => { return "not found"; }
        IoErrKind.PermissionDenied => { return "permission denied"; }
        IoErrKind.AlreadyExists    => { return "already exists"; }
        IoErrKind.WouldBlock       => { return "would block"; }
        IoErrKind.Interrupted      => { return "interrupted"; }
        IoErrKind.TimedOut         => { return "timed out"; }
        IoErrKind.UnexpectedEof    => { return "unexpected end of file"; }
        IoErrKind.BrokenPipe       => { return "broken pipe"; }
        IoErrKind.InvalidInput     => { return "invalid input"; }
        IoErrKind.OutOfSpace       => { return "out of space"; }
        IoErrKind.Cancelled        => { return "cancelled"; }
        IoErrKind.Other            => { return "i/o error"; }
    }
}

satisfy error.Error(IoErr) {
    const message = IoErr.message;
}

pub fn IoErr.from_errno(e: c_int) -> IoErr {
    if e == 2 { return IoErr { kind: IoErrKind.NotFound, os: e as i32 }; }
    if e == 13 { return IoErr { kind: IoErrKind.PermissionDenied, os: e as i32 }; }
    if e == 17 { return IoErr { kind: IoErrKind.AlreadyExists, os: e as i32 }; }
    if e == 11 { return IoErr { kind: IoErrKind.WouldBlock, os: e as i32 }; }
    if e == 4 { return IoErr { kind: IoErrKind.Interrupted, os: e as i32 }; }
    if e == 110 { return IoErr { kind: IoErrKind.TimedOut, os: e as i32 }; }
    if e == 32 { return IoErr { kind: IoErrKind.BrokenPipe, os: e as i32 }; }
    if e == 22 { return IoErr { kind: IoErrKind.InvalidInput, os: e as i32 }; }
    if e == 28 { return IoErr { kind: IoErrKind.OutOfSpace, os: e as i32 }; }
    return IoErr { kind: IoErrKind.Other, os: e as i32 };
}

// Binding status codes (spec/bindings.md §3.2)
pub fn IoErr.from_status(status: c_int, raw: c_int) -> IoErr {
    var s: c_int = status;
    if s < 0 { s = -s; }
    if s == 1 { return IoErr { kind: IoErrKind.NotFound, os: raw as i32 }; }
    if s == 2 { return IoErr { kind: IoErrKind.PermissionDenied, os: raw as i32 }; }
    if s == 3 { return IoErr { kind: IoErrKind.AlreadyExists, os: raw as i32 }; }
    if s == 7 { return IoErr { kind: IoErrKind.InvalidInput, os: raw as i32 }; }
    if s == 8 { return IoErr { kind: IoErrKind.Interrupted, os: raw as i32 }; }
    if s == 9 { return IoErr { kind: IoErrKind.WouldBlock, os: raw as i32 }; }
    if s == 10 { return IoErr { kind: IoErrKind.TimedOut, os: raw as i32 }; }
    if s == 11 { return IoErr { kind: IoErrKind.BrokenPipe, os: raw as i32 }; }
    if s == 18 { return IoErr { kind: IoErrKind.Cancelled, os: raw as i32 }; }
    return IoErr { kind: IoErrKind.Other, os: raw as i32 };
}

// TODO(M7-RULES): Revisit in M7 to attach contract:
//   Reader.read: ensures(Ok(n) => n <= buf.len)
pub requirement Reader(R: type) {
    fn read(self: mut(R), buf: ^[]u8) -> Result(usize, IoErr);
}

// TODO(M7-RULES): Revisit in M7 to attach contract:
//   Writer.write: ensures(Ok(n) => n <= buf.len)
pub requirement Writer(W: type) {
    fn write(self: mut(W), buf: []u8) -> Result(usize, IoErr);
    fn flush(self: mut(W)) -> Result(void, IoErr);
}

pub struct SliceReader(a: lifetime) {
    data: slice(a, u8),
    pos: usize,
}

pub fn SliceReader(a: lifetime).new(data: slice(a, u8)) -> SliceReader(a) {
    return SliceReader { data: data, pos: 0 };
}

// TODO(M7-RULES): Revisit in M7: invariant self.pos <= self.data.len;
//   ensures(Ok(n) => n <= buf.len && self.pos == old(self.pos) + n)
pub fn SliceReader(a: lifetime).read(self: mut(SliceReader(a)), buf: ^[]u8) -> Result(usize, IoErr) {
    const avail: usize = self.data.len - self.pos;
    var n: usize = buf.len;
    if avail < n {
        n = avail;
    }
    var i: usize = 0;
    while i < n {
        buf[i] = self.data[self.pos + i];
        i = i + 1;
    }
    self.pos = self.pos + n;
    return Ok(n);
}

pub fn SliceReader(a: lifetime).remaining(self: ref(SliceReader(a))) -> usize {
    return self.data.len - self.pos;
}

satisfy(a: lifetime) Reader(SliceReader(a)) {
    const read = SliceReader.read;
}

pub struct SliceWriter(a: lifetime) {
    buf: slice_mut(a, u8),
    written_len: usize,
}

pub fn SliceWriter(a: lifetime).new(buf: slice_mut(a, u8)) -> SliceWriter(a) {
    return SliceWriter { buf: buf, written_len: 0 };
}

// TODO(M7-RULES): Revisit in M7: invariant self.written_len <= self.buf.len
pub fn SliceWriter(a: lifetime).write(self: mut(SliceWriter(a)), src: []u8) -> Result(usize, IoErr) {
    const avail: usize = self.buf.len - self.written_len;
    if src.len > avail {
        return Err(IoErr { kind: IoErrKind.OutOfSpace, os: 0 });
    }
    var i: usize = 0;
    while i < src.len {
        self.buf[self.written_len + i] = src[i];
        i = i + 1;
    }
    self.written_len = self.written_len + src.len;
    return Ok(src.len);
}

pub fn SliceWriter(a: lifetime).flush(self: mut(SliceWriter(a))) -> Result(void, IoErr) {
    return Ok();
}

pub fn SliceWriter(a: lifetime).written(a2: lifetime, self: ref(a2, SliceWriter(a))) -> slice(a2, u8) {
    return self.buf[0..self.written_len];
}

pub fn SliceWriter(a: lifetime).len(self: ref(SliceWriter(a))) -> usize {
    return self.written_len;
}

satisfy(a: lifetime) Writer(SliceWriter(a)) {
    const write = SliceWriter.write;
    const flush = SliceWriter.flush;
}

// TODO(M7-RULES): Revisit in M7: loop decreases(buf.len - off) assuming Reader progress
pub fn read_exact(R: type, r: mut(R), buf: ^[]u8) -> Result(void, IoErr) where Reader(R) {
    var off: usize = 0;
    while off < buf.len {
        match r.read(^buf[off..buf.len]) {
            Ok(n) => {
                if n == 0 {
                    return Err(IoErr { kind: IoErrKind.UnexpectedEof, os: 0 });
                }
                off = off + n;
            }
            Err(e) => {
                match e.kind {
                    IoErrKind.Interrupted => { }
                    default => { return Err(e); }
                }
            }
        }
    }
    return Ok();
}

// TODO(M7-RULES): Revisit in M7: loop decreases(buf.len - off) assuming Writer progress
pub fn write_all(W: type, w: mut(W), buf: []u8) -> Result(void, IoErr) where Writer(W) {
    var off: usize = 0;
    while off < buf.len {
        match w.write(buf[off..buf.len]) {
            Ok(n) => {
                if n == 0 {
                    return Err(IoErr { kind: IoErrKind.OutOfSpace, os: 0 });
                }
                off = off + n;
            }
            Err(e) => {
                match e.kind {
                    IoErrKind.Interrupted => { }
                    default => { return Err(e); }
                }
            }
        }
    }
    return Ok();
}

pub fn write_str(W: type, w: mut(W), s: str) -> Result(void, IoErr) where Writer(W) {
    var off: usize = 0;
    var tmp: [256]u8;
    while off < s.len {
        var chunk: usize = s.len - off;
        if chunk > 256 { chunk = 256; }
        var i: usize = 0;
        while i < chunk {
            tmp[i] = s[off + i];
            i = i + 1;
        }
        var sent: usize = 0;
        while sent < chunk {
            match w.write(tmp[sent..chunk]) {
                Ok(n) => {
                    if n == 0 {
                        return Err(IoErr { kind: IoErrKind.OutOfSpace, os: 0 });
                    }
                    sent = sent + n;
                }
                Err(e) => {
                    match e.kind {
                        IoErrKind.Interrupted => { }
                        default => { return Err(e); }
                    }
                }
            }
        }
        off = off + chunk;
    }
    return Ok();
}

// TODO(M7-RULES): Revisit in M7: termination assumes finite Reader stream
pub fn copy_all(R: type, W: type, r: mut(R), w: mut(W)) -> Result(u64, IoErr) where Reader(R), Writer(W) {
    var scratch: [1024]u8;
    var total: u64 = 0;
    while true {
        match r.read(^scratch[0..1024]) {
            Ok(n) => {
                if n == 0 {
                    return Ok(total);
                }
                var off: usize = 0;
                while off < n {
                    match w.write(scratch[off..n]) {
                        Ok(wn) => {
                            if wn == 0 {
                                return Err(IoErr { kind: IoErrKind.OutOfSpace, os: 0 });
                            }
                            off = off + wn;
                        }
                        Err(e) => {
                            match e.kind {
                                IoErrKind.Interrupted => { }
                                default => { return Err(e); }
                            }
                        }
                    }
                }
                total = total + (n as u64);
            }
            Err(e) => {
                match e.kind {
                    IoErrKind.Interrupted => { }
                    default => { return Err(e); }
                }
            }
        }
    }
}
