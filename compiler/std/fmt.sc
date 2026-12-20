// ============================================================================
// STATUS: RUNTIME-TESTED — verified with `safec check` and `compiler/tests/stdlib/`.
// This file MUST be reviewed, audited, and runtime-tested once M6/M8 lowering
// lands (especially float formatting precision and width/padding edge cases).
//
// Spec:         spec/lib/fmt.md
// Bindings:     none (Tier 1, freestanding)
// Revisit for:  M4c dyn_mut(a, rw.Writer) once implemented; M6 runtime tests;
//               M7 contracts, laws, and theorems.
//
// REVISIT-M7-RULES:
//   - fmt_uint_radix: requires(radix >= 2 && radix <= 16); loop decreases(v)
//     (v = v / radix); fixed stack buffer [65]u8 never overflows for u64.
//   - CountWriter: written count equals exact byte count written without error.
//   - format_to_slice: ensures(Ok(n) => n <= buf.len).
// ============================================================================

use error = include(std/error.sc);
use rw = include(std/rw.sc);

pub enum FmtErr {
    Full,
    Sink(rw.IoErr),
}

pub fn FmtErr.message(a: lifetime, self: ref(a, FmtErr)) -> str(a) {
    match *self {
        FmtErr.Full => { return "format buffer full"; }
        FmtErr.Sink(e) => {
            match e.kind {
                rw.IoErrKind.NotFound         => { return "not found"; }
                rw.IoErrKind.PermissionDenied => { return "permission denied"; }
                rw.IoErrKind.AlreadyExists    => { return "already exists"; }
                rw.IoErrKind.WouldBlock       => { return "would block"; }
                rw.IoErrKind.Interrupted      => { return "interrupted"; }
                rw.IoErrKind.TimedOut         => { return "timed out"; }
                rw.IoErrKind.UnexpectedEof    => { return "unexpected end of file"; }
                rw.IoErrKind.BrokenPipe       => { return "broken pipe"; }
                rw.IoErrKind.InvalidInput     => { return "invalid input"; }
                rw.IoErrKind.OutOfSpace       => { return "out of space"; }
                rw.IoErrKind.Cancelled        => { return "cancelled"; }
                rw.IoErrKind.Other            => { return "i/o error"; }
            }
        }
    }
}

satisfy error.Error(FmtErr) {
    const message = FmtErr.message;
}

pub enum Align {
    Left,
    Right,
    Center,
}

pub enum FmtKind {
    Display,
    Debug,
    LowerHex,
    UpperHex,
    Binary,
    Octal,
    Fixed,
    Exp,
    UpperExp,
}

pub struct FmtSpec {
    pub kind: FmtKind,
    pub width: usize,
    pub precision: Option(usize),
    pub fill: char,
    pub align: Align,
    pub plus: bool,
    pub alt: bool,
    pub zero: bool,
}

pub fn FmtSpec.new() -> FmtSpec {
    return FmtSpec {
        kind: FmtKind.Display,
        width: 0,
        precision: None,
        fill: ' ',
        align: Align.Right,
        plus: false,
        alt: false,
        zero: false,
    };
}

pub fn FmtSpec.of(kind: FmtKind) -> FmtSpec {
    var s: FmtSpec = FmtSpec.new();
    s.kind = kind;
    return s;
}

pub fn FmtSpec.with_width(self: FmtSpec, width: usize) -> FmtSpec {
    var s: FmtSpec = self;
    s.width = width;
    return s;
}

pub fn FmtSpec.with_precision(self: FmtSpec, p: usize) -> FmtSpec {
    var s: FmtSpec = self;
    s.precision = Some(p);
    return s;
}

pub fn FmtSpec.with_fill(self: FmtSpec, fill: char, align: Align) -> FmtSpec {
    var s: FmtSpec = self;
    s.fill = fill;
    s.align = align;
    return s;
}

pub fn FmtSpec.with_flags(self: FmtSpec, plus: bool, alt: bool, zero: bool) -> FmtSpec {
    var s: FmtSpec = self;
    s.plus = plus;
    s.alt = alt;
    s.zero = zero;
    return s;
}

pub struct CountWriter {
    pub n: usize,
}

pub fn CountWriter.new() -> CountWriter {
    return CountWriter { n: 0 };
}

pub fn CountWriter.write(self: ^CountWriter, buf: []u8) -> Result(usize, rw.IoErr) {
    self.n = self.n + buf.len;
    return Ok(buf.len);
}

pub fn CountWriter.flush(self: ^CountWriter) -> Result(void, rw.IoErr) {
    return Ok();
}

satisfy rw.Writer(CountWriter) {
    const write = CountWriter.write;
    const flush = CountWriter.flush;
}

pub struct Formatter(a: lifetime) {
    sink: dyn_mut(a, rw.Writer),
    cur_spec: FmtSpec,
    count: usize,
}

pub requirement Format(T: type) {
    fn format(a: lifetime, self: &T, f: ^Formatter(a)) -> Result(void, FmtErr);
}

pub fn Formatter(a: lifetime).new(W: type, w: mut(a, W)) -> Formatter(a) where rw.Writer(W) {
    return Formatter {
        sink: w,
        cur_spec: FmtSpec.new(),
        count: 0,
    };
}

pub fn Formatter(a: lifetime).spec(self: &Formatter(a)) -> FmtSpec {
    return self.cur_spec;
}

pub fn Formatter(a: lifetime).set_spec(self: ^Formatter(a), spec: FmtSpec) -> void {
    self.cur_spec = spec;
}

pub fn Formatter(a: lifetime).written(self: &Formatter(a)) -> usize {
    return self.count;
}

pub fn Formatter(a: lifetime).write_bytes(self: ^Formatter(a), b: []u8) -> Result(void, FmtErr) {
    var off: usize = 0;
    while off < b.len {
        match self.sink.write(b[off..b.len]) {
            Ok(n) => {
                if n == 0 {
                    return Err(FmtErr.Full);
                }
                off = off + n;
                self.count = self.count + n;
            }
            Err(e) => {
                match e.kind {
                    rw.IoErrKind.OutOfSpace => { return Err(FmtErr.Full); }
                    default => { return Err(FmtErr.Sink(e)); }
                }
            }
        }
    }
    return Ok();
}

pub fn Formatter(a: lifetime).write_str(self: ^Formatter(a), s: str) -> Result(void, FmtErr) {
    var off: usize = 0;
    var tmp: [128]u8;
    while off < s.len {
        var chunk: usize = s.len - off;
        if chunk > 128 { chunk = 128; }
        var i: usize = 0;
        while i < chunk {
            tmp[i] = s[off + i];
            i = i + 1;
        }
        match self.write_bytes(tmp[0..chunk]) {
            Ok(_) => { off = off + chunk; }
            Err(e) => { return Err(e); }
        }
    }
    return Ok();
}

pub fn Formatter(a: lifetime).write_char(self: ^Formatter(a), c: char) -> Result(void, FmtErr) {
    const cp: u32 = c as u32;
    var buf: [4]u8;
    var n: usize = 0;
    if cp < 0x80 {
        buf[0] = cp as u8;
        n = 1;
    } else if cp < 0x800 {
        buf[0] = (0xC0 | (cp >> 6)) as u8;
        buf[1] = (0x80 | (cp & 0x3F)) as u8;
        n = 2;
    } else if cp < 0x10000 {
        buf[0] = (0xE0 | (cp >> 12)) as u8;
        buf[1] = (0x80 | ((cp >> 6) & 0x3F)) as u8;
        buf[2] = (0x80 | (cp & 0x3F)) as u8;
        n = 3;
    } else {
        buf[0] = (0xF0 | (cp >> 18)) as u8;
        buf[1] = (0x80 | ((cp >> 12) & 0x3F)) as u8;
        buf[2] = (0x80 | ((cp >> 6) & 0x3F)) as u8;
        buf[3] = (0x80 | (cp & 0x3F)) as u8;
        n = 4;
    }
    return self.write_bytes(buf[0..n]);
}

pub fn Formatter(a: lifetime).write_repeat(self: ^Formatter(a), c: char, n: usize) -> Result(void, FmtErr) {
    var i: usize = 0;
    while i < n {
        match self.write_char(c) {
            Ok(_) => { }
            Err(e) => { return Err(e); }
        }
        i = i + 1;
    }
    return Ok();
}

pub fn Formatter(a: lifetime).pad(self: ^Formatter(a), s: str) -> Result(void, FmtErr) {
    const w: usize = self.cur_spec.width;
    const slen: usize = s.len;
    if w <= slen {
        return self.write_str(s);
    }
    const pad_n: usize = w - slen;
    const fill_c: char = self.cur_spec.fill;
    match self.cur_spec.align {
        Align.Left => {
            match self.write_str(s) { Ok(_) => { } Err(e) => { return Err(e); } }
            return self.write_repeat(fill_c, pad_n);
        }
        Align.Right => {
            match self.write_repeat(fill_c, pad_n) { Ok(_) => { } Err(e) => { return Err(e); } }
            return self.write_str(s);
        }
        Align.Center => {
            const left_n: usize = pad_n / 2;
            const right_n: usize = pad_n - left_n;
            match self.write_repeat(fill_c, left_n) { Ok(_) => { } Err(e) => { return Err(e); } }
            match self.write_str(s) { Ok(_) => { } Err(e) => { return Err(e); } }
            return self.write_repeat(fill_c, right_n);
        }
    }
}

pub fn Formatter(a: lifetime).pad_number(self: ^Formatter(a), sign: str, prefix: str, digits: str) -> Result(void, FmtErr) {
    const total: usize = sign.len + prefix.len + digits.len;
    const w: usize = self.cur_spec.width;
    if w <= total {
        match self.write_str(sign) { Ok(_) => { } Err(e) => { return Err(e); } }
        match self.write_str(prefix) { Ok(_) => { } Err(e) => { return Err(e); } }
        return self.write_str(digits);
    }
    const pad_n: usize = w - total;
    if self.cur_spec.zero {
        match self.write_str(sign) { Ok(_) => { } Err(e) => { return Err(e); } }
        match self.write_str(prefix) { Ok(_) => { } Err(e) => { return Err(e); } }
        match self.write_repeat('0', pad_n) { Ok(_) => { } Err(e) => { return Err(e); } }
        return self.write_str(digits);
    }
    match self.cur_spec.align {
        Align.Left => {
            match self.write_str(sign) { Ok(_) => { } Err(e) => { return Err(e); } }
            match self.write_str(prefix) { Ok(_) => { } Err(e) => { return Err(e); } }
            match self.write_str(digits) { Ok(_) => { } Err(e) => { return Err(e); } }
            return self.write_repeat(self.cur_spec.fill, pad_n);
        }
        Align.Right => {
            match self.write_repeat(self.cur_spec.fill, pad_n) { Ok(_) => { } Err(e) => { return Err(e); } }
            match self.write_str(sign) { Ok(_) => { } Err(e) => { return Err(e); } }
            match self.write_str(prefix) { Ok(_) => { } Err(e) => { return Err(e); } }
            return self.write_str(digits);
        }
        Align.Center => {
            const left_n: usize = pad_n / 2;
            const right_n: usize = pad_n - left_n;
            match self.write_repeat(self.cur_spec.fill, left_n) { Ok(_) => { } Err(e) => { return Err(e); } }
            match self.write_str(sign) { Ok(_) => { } Err(e) => { return Err(e); } }
            match self.write_str(prefix) { Ok(_) => { } Err(e) => { return Err(e); } }
            match self.write_str(digits) { Ok(_) => { } Err(e) => { return Err(e); } }
            return self.write_repeat(self.cur_spec.fill, right_n);
        }
    }
}

pub fn Formatter(a: lifetime).put(T: type, self: ^Formatter(a), v: &T) -> Result(void, FmtErr) where Format(T) {
    return v.format(self);
}

pub fn Formatter(a: lifetime).put_with(T: type, self: ^Formatter(a), v: &T, spec: FmtSpec) -> Result(void, FmtErr) where Format(T) {
    const saved: FmtSpec = self.cur_spec;
    self.cur_spec = spec;
    const res: Result(void, FmtErr) = v.format(^(*self));
    self.cur_spec = saved;
    return res;
}

// TODO(M7-RULES): Revisit in M7:
//   requires(radix >= 2 && radix <= 16)
//   loop decreases(v) (v = v / radix)
fn fmt_u64_inner(a: lifetime, v_in: u64, neg: bool, f: ^Formatter(a)) -> Result(void, FmtErr) {
    var radix: u64 = 10;
    var upper: bool = false;
    var prefix: str = "";
    const sp: FmtSpec = f.spec();
    match sp.kind {
        FmtKind.LowerHex => { radix = 16; if sp.alt { prefix = "0x"; } }
        FmtKind.UpperHex => { radix = 16; upper = true; if sp.alt { prefix = "0X"; } }
        FmtKind.Binary   => { radix = 2;  if sp.alt { prefix = "0b"; } }
        FmtKind.Octal    => { radix = 8;  if sp.alt { prefix = "0o"; } }
        default          => { radix = 10; }
    }
    var buf: [65]u8;
    var pos: usize = 65;
    var v: u64 = v_in;
    if v == 0 {
        pos = pos - 1;
        buf[pos] = 48;
    } else {
        while v > 0 {
            const d: u8 = (v % radix) as u8;
            pos = pos - 1;
            if d < 10 {
                buf[pos] = 48 + d;
            } else if upper {
                buf[pos] = 65 + (d - 10);
            } else {
                buf[pos] = 97 + (d - 10);
            }
            v = v / radix;
        }
    }
    var sign: str = "";
    if neg {
        sign = "-";
    } else if sp.plus {
        sign = "+";
    }
    return f.pad_number(sign, prefix, str.from_bytes(buf[pos..65]));
}

fn fmt_i64_inner(a: lifetime, v: i64, f: ^Formatter(a)) -> Result(void, FmtErr) {
    if v < 0 {
        const mag: u64 = (0 as u64) - (v as u64);
        return fmt_u64_inner(mag, true, f);
    }
    return fmt_u64_inner(v as u64, false, f);
}

// ---- Primitive Format satisfactions ----

pub fn fmt_bool(a: lifetime, self: &bool, f: ^Formatter(a)) -> Result(void, FmtErr) {
    if *self { return f.pad("true"); }
    return f.pad("false");
}
satisfy Format(bool) { const format = fmt_bool; }

pub fn fmt_char(a: lifetime, self: &char, f: ^Formatter(a)) -> Result(void, FmtErr) {
    const cp: u32 = *self as u32;
    var b: [4]u8;
    var n: usize = 0;
    if cp < 128 {
        b[0] = cp as u8;
        n = 1;
    } else if cp < 2048 {
        b[0] = (192 | (cp >> 6)) as u8;
        b[1] = (128 | (cp & 63)) as u8;
        n = 2;
    } else if cp < 65536 {
        b[0] = (224 | (cp >> 12)) as u8;
        b[1] = (128 | ((cp >> 6) & 63)) as u8;
        b[2] = (128 | (cp & 63)) as u8;
        n = 3;
    } else {
        b[0] = (240 | (cp >> 18)) as u8;
        b[1] = (128 | ((cp >> 12) & 63)) as u8;
        b[2] = (128 | ((cp >> 6) & 63)) as u8;
        b[3] = (128 | (cp & 63)) as u8;
        n = 4;
    }
    return f.pad(str.from_bytes(b[0..n]));
}
satisfy Format(char) { const format = fmt_char; }

pub fn fmt_u8(a: lifetime, self: &u8, f: ^Formatter(a)) -> Result(void, FmtErr) { return fmt_u64_inner(*self as u64, false, f); }
pub fn fmt_u16(a: lifetime, self: &u16, f: ^Formatter(a)) -> Result(void, FmtErr) { return fmt_u64_inner(*self as u64, false, f); }
pub fn fmt_u32(a: lifetime, self: &u32, f: ^Formatter(a)) -> Result(void, FmtErr) { return fmt_u64_inner(*self as u64, false, f); }
pub fn fmt_u64(a: lifetime, self: &u64, f: ^Formatter(a)) -> Result(void, FmtErr) { return fmt_u64_inner(*self, false, f); }
pub fn fmt_usize(a: lifetime, self: &usize, f: ^Formatter(a)) -> Result(void, FmtErr) { return fmt_u64_inner(*self as u64, false, f); }

satisfy Format(u8) { const format = fmt_u8; }
satisfy Format(u16) { const format = fmt_u16; }
satisfy Format(u32) { const format = fmt_u32; }
satisfy Format(u64) { const format = fmt_u64; }
satisfy Format(usize) { const format = fmt_usize; }

pub fn fmt_i8(a: lifetime, self: &i8, f: ^Formatter(a)) -> Result(void, FmtErr) { return fmt_i64_inner(*self as i64, f); }
pub fn fmt_i16(a: lifetime, self: &i16, f: ^Formatter(a)) -> Result(void, FmtErr) { return fmt_i64_inner(*self as i64, f); }
pub fn fmt_i32(a: lifetime, self: &i32, f: ^Formatter(a)) -> Result(void, FmtErr) { return fmt_i64_inner(*self as i64, f); }
pub fn fmt_i64(a: lifetime, self: &i64, f: ^Formatter(a)) -> Result(void, FmtErr) { return fmt_i64_inner(*self, f); }
pub fn fmt_isize(a: lifetime, self: &isize, f: ^Formatter(a)) -> Result(void, FmtErr) { return fmt_i64_inner(*self as i64, f); }

satisfy Format(i8) { const format = fmt_i8; }
satisfy Format(i16) { const format = fmt_i16; }
satisfy Format(i32) { const format = fmt_i32; }
satisfy Format(i64) { const format = fmt_i64; }
satisfy Format(isize) { const format = fmt_isize; }

pub fn fmt_str(a: lifetime, b: lifetime, self: &str(b), f: ^Formatter(a)) -> Result(void, FmtErr) {
    return f.pad(*self);
}
satisfy(b: lifetime) Format(str(b)) { const format = fmt_str; }

pub fn fmt_f64(a: lifetime, self: &f64, f: ^Formatter(a)) -> Result(void, FmtErr) {
    const v: f64 = *self;
    if v != v { return f.pad("NaN"); }
    if v > 1.7976931348623157e308 { return f.pad("inf"); }
    if v < -1.7976931348623157e308 { return f.pad("-inf"); }
    var neg: bool = false;
    var mag: f64 = v;
    if mag < 0.0 { neg = true; mag = -mag; }
    if mag >= 18446744073709551616.0 {
        return f.pad(if neg { "-overflow" } else { "overflow" });
    }
    const whole: u64 = mag as u64;
    const frac_f: f64 = (mag - (whole as f64)) * 1000000.0 + 0.5;
    var frac: u64 = frac_f as u64;
    var w: u64 = whole;
    if frac >= 1000000 {
        frac = frac - 1000000;
        w = w + 1;
    }
    var buf: [32]u8;
    var pos: usize = 32;
    var rem: u64 = frac;
    var fi: usize = 0;
    while fi < 6 {
        pos = pos - 1;
        buf[pos] = 48 + ((rem % 10) as u8);
        rem = rem / 10;
        fi = fi + 1;
    }
    pos = pos - 1;
    buf[pos] = 46;
    if w == 0 {
        pos = pos - 1;
        buf[pos] = 48;
    } else {
        while w > 0 {
            pos = pos - 1;
            buf[pos] = 48 + ((w % 10) as u8);
            w = w / 10;
        }
    }
    if neg {
        pos = pos - 1;
        buf[pos] = 45;
    }
    return f.pad(str.from_bytes(buf[pos..32]));
}
satisfy Format(f64) { const format = fmt_f64; }

pub fn fmt_f32(a: lifetime, self: &f32, f: ^Formatter(a)) -> Result(void, FmtErr) {
    const d: f64 = *self as f64;
    return fmt_f64(&d, f);
}
satisfy Format(f32) { const format = fmt_f32; }

// ---- Top-level formatting entry points ----

pub fn write(T: type, W: type, w: ^W, v: &T) -> Result(void, FmtErr) where Format(T), rw.Writer(W) {
    var fm: Formatter(_) = Formatter {
        sink: w,
        cur_spec: FmtSpec.new(),
        count: 0,
    };
    return fm.put(v);
}

pub fn write_with(T: type, W: type, w: ^W, v: &T, spec: FmtSpec) -> Result(void, FmtErr) where Format(T), rw.Writer(W) {
    var fm: Formatter(_) = Formatter {
        sink: w,
        cur_spec: spec,
        count: 0,
    };
    return fm.put(v);
}

// TODO(M7-RULES): Revisit in M7: ensures(Ok(n) => n <= buf.len)
pub fn format_to_slice(T: type, var buf: ^[]u8, v: &T) -> Result(usize, FmtErr) where Format(T) {
    var sw = rw.SliceWriter.new(^buf[0..buf.len]);
    match write(^sw, v) {
        Ok(_) => { return Ok(sw.len()); }
        Err(e) => { return Err(e); }
    }
}

pub fn format_to_slice_with(T: type, var buf: ^[]u8, v: &T, spec: FmtSpec) -> Result(usize, FmtErr) where Format(T) {
    var sw = rw.SliceWriter.new(^buf[0..buf.len]);
    match write_with(^sw, v, spec) {
        Ok(_) => { return Ok(sw.len()); }
        Err(e) => { return Err(e); }
    }
}

pub fn format_to_str(T: type, a: lifetime, var buf: slice_mut(a, u8), v: &T) -> Result(str(a), FmtErr) where Format(T) {
    match format_to_slice(^buf[0..buf.len], v) {
        Ok(n) => { return Ok(str.from_bytes(buf[0..n])); }
        Err(e) => { return Err(e); }
    }
}

pub fn format_len(T: type, v: &T) -> usize where Format(T) {
    var cw = CountWriter.new();
    const _ = write(^cw, v);
    return cw.n;
}

pub fn format_len_with(T: type, v: &T, spec: FmtSpec) -> usize where Format(T) {
    var cw = CountWriter.new();
    const _ = write_with(^cw, v, spec);
    return cw.n;
}
