// std/encoding: hex, Base64, percent-encoding and fixed-width integer bytes
// (spec/lib/encoding.md).
//
// Every operation works between caller-provided buffers and nothing
// allocates.  An encoder writes into `dst: ^[]u8` and returns the count
// written; on `Err(_)` it validates input and capacity before writing, so no
// byte of `dst` is modified.  `EncodingErr` satisfies `error.Error`.
//
// The fixed-width integer byte forms are assembled byte by byte, so they do
// not depend on the host's byte order, alignment or `memcpy` of an integer.
// The decoders are not constant time; none of this is for secret data.

use error = include(std/error.sc);

pub enum EncodingErr {
    OutOfSpace,
    InvalidLength,
    InvalidChar(usize),
    InvalidPadding,
    NonCanonical,
    InvalidEscape(usize),
}

pub struct Base64Cfg {
    pub url_safe: bool,
    pub pad: bool,
}

pub enum PercentSet {
    Unreserved,
    Path,
    Query,
    Form,
}

pub const BASE64_STD: Base64Cfg = Base64Cfg { url_safe: false, pad: true };
pub const BASE64_URL: Base64Cfg = Base64Cfg { url_safe: true, pad: true };
pub const BASE64_URL_NOPAD: Base64Cfg = Base64Cfg { url_safe: true, pad: false };

// ---- Error satisfaction ----

pub fn encoding_err_message(a: lifetime, self: ref(a, EncodingErr)) -> str(a) {
    return match *self {
        EncodingErr.OutOfSpace => { "destination too small" }
        EncodingErr.InvalidLength => { "invalid length" }
        EncodingErr.InvalidChar(_) => { "invalid character" }
        EncodingErr.InvalidPadding => { "invalid padding" }
        EncodingErr.NonCanonical => { "non-canonical encoding" }
        EncodingErr.InvalidEscape(_) => { "invalid percent escape" }
    };
}

satisfy error.Error(EncodingErr) { const message = encoding_err_message; }

// ---- Shared digit helpers ----

// The ASCII digit of a value 0..15, lower or upper case.
fn hex_char(v: u8, upper: bool) -> u8 {
    if v < 10 {
        return 48 + v;
    }
    if upper {
        return 65 + (v - 10);
    }
    return 97 + (v - 10);
}

// The value 0..15 of an ASCII hex digit, or -1 when it is not one.
fn hex_val(c: u8) -> i32 {
    if c >= 48 && c <= 57 {
        return (c - 48) as i32;
    }
    if c >= 97 && c <= 102 {
        return ((c - 97) + 10) as i32;
    }
    if c >= 65 && c <= 70 {
        return ((c - 65) + 10) as i32;
    }
    return -1;
}

pub fn hex_digit(c: u8) -> Option(u8) {
    const v: i32 = hex_val(c);
    if v < 0 {
        return Option.None;
    }
    return Option.Some(v as u8);
}

// ---- Hex ----

pub fn hex_encoded_len(n: usize) -> Option(usize) {
    const twice: usize = n * 2;
    if twice / 2 != n {
        return Option.None;
    }
    return Option.Some(twice);
}

pub fn hex_decoded_len(n: usize) -> usize {
    return n / 2;
}

pub fn hex_encode(src: []u8, dst: ^[]u8, upper: bool) -> Result(usize, EncodingErr) {
    const n: usize = src.len;
    const need_opt: Option(usize) = hex_encoded_len(n);
    match need_opt {
        None => { return Err(EncodingErr.OutOfSpace); }
        Some(need) => {
            if dst.len < need {
                return Err(EncodingErr.OutOfSpace);
            }
            var i: usize = 0;
            while i < n {
                const b: u8 = src[i];
                dst[i * 2] = hex_char(b >> 4, upper);
                dst[i * 2 + 1] = hex_char(b & 15, upper);
                i = i + 1;
            }
            return Ok(need);
        }
    }
}

pub fn hex_decode(src: str, dst: ^[]u8) -> Result(usize, EncodingErr) {
    const n: usize = src.len;
    if n % 2 != 0 {
        return Err(EncodingErr.InvalidLength);
    }
    var i: usize = 0;
    while i < n {
        if hex_val(src[i]) < 0 {
            return Err(EncodingErr.InvalidChar(i));
        }
        i = i + 1;
    }
    const need: usize = n / 2;
    if dst.len < need {
        return Err(EncodingErr.OutOfSpace);
    }
    var k: usize = 0;
    while k < need {
        const hi: u8 = hex_val(src[k * 2]) as u8;
        const lo: u8 = hex_val(src[k * 2 + 1]) as u8;
        dst[k] = (hi << 4) | lo;
        k = k + 1;
    }
    return Ok(need);
}

pub fn hex_encode_str(a: lifetime, src: []u8, var dst: slice_mut(a, u8), upper: bool) -> Result(str(a), EncodingErr) {
    match hex_encode(src, dst, upper) {
        Ok(n) => { return Ok(str.from_bytes(dst[0..n])); }
        Err(e) => { return Err(e); }
    }
}

// ---- Base64 ----

fn b64_val(c: u8, url_safe: bool) -> i32 {
    if c >= 65 && c <= 90 {
        return (c - 65) as i32;
    }
    if c >= 97 && c <= 122 {
        return ((c - 97) + 26) as i32;
    }
    if c >= 48 && c <= 57 {
        return ((c - 48) + 52) as i32;
    }
    if url_safe {
        if c == 45 {
            return 62;
        }
        if c == 95 {
            return 63;
        }
        return -1;
    }
    if c == 43 {
        return 62;
    }
    if c == 47 {
        return 63;
    }
    return -1;
}

fn b64_char(v: u8, url_safe: bool) -> u8 {
    if v < 26 {
        return 65 + v;
    }
    if v < 52 {
        return 97 + (v - 26);
    }
    if v < 62 {
        return 48 + (v - 52);
    }
    if url_safe {
        if v == 62 {
            return 45;
        }
        return 95;
    }
    if v == 62 {
        return 43;
    }
    return 47;
}

pub fn base64_encoded_len(n: usize, cfg: Base64Cfg) -> Option(usize) {
    const full: usize = n / 3;
    const rem: usize = n % 3;
    if cfg.pad {
        var groups: usize = full;
        if rem != 0 {
            groups = groups + 1;
        }
        const total: usize = groups * 4;
        if total / 4 != groups {
            return Option.None;
        }
        return Option.Some(total);
    }
    const base: usize = full * 4;
    if base / 4 != full {
        return Option.None;
    }
    if rem == 0 {
        return Option.Some(base);
    }
    var extra: usize = 2;
    if rem == 2 {
        extra = 3;
    }
    const total: usize = base + extra;
    if total < base {
        return Option.None;
    }
    return Option.Some(total);
}

pub fn base64_decoded_max_len(n: usize) -> usize {
    return (n / 4) * 3 + ((n % 4) * 3) / 4;
}

pub fn base64_encode(src: []u8, dst: ^[]u8, cfg: Base64Cfg) -> Result(usize, EncodingErr) {
    const n: usize = src.len;
    const need_opt: Option(usize) = base64_encoded_len(n, cfg);
    match need_opt {
        None => { return Err(EncodingErr.OutOfSpace); }
        Some(need) => {
            if dst.len < need {
                return Err(EncodingErr.OutOfSpace);
            }
            var i: usize = 0;
            var o: usize = 0;
            while n - i >= 3 {
                const b0: u8 = src[i];
                const b1: u8 = src[i + 1];
                const b2: u8 = src[i + 2];
                dst[o] = b64_char(b0 >> 2, cfg.url_safe);
                dst[o + 1] = b64_char(((b0 & 3) << 4) | (b1 >> 4), cfg.url_safe);
                dst[o + 2] = b64_char(((b1 & 15) << 2) | (b2 >> 6), cfg.url_safe);
                dst[o + 3] = b64_char(b2 & 63, cfg.url_safe);
                i = i + 3;
                o = o + 4;
            }
            const rem: usize = n - i;
            if rem == 1 {
                const b0: u8 = src[i];
                dst[o] = b64_char(b0 >> 2, cfg.url_safe);
                dst[o + 1] = b64_char((b0 & 3) << 4, cfg.url_safe);
                if cfg.pad {
                    dst[o + 2] = 61;
                    dst[o + 3] = 61;
                }
            }
            if rem == 2 {
                const b0: u8 = src[i];
                const b1: u8 = src[i + 1];
                dst[o] = b64_char(b0 >> 2, cfg.url_safe);
                dst[o + 1] = b64_char(((b0 & 3) << 4) | (b1 >> 4), cfg.url_safe);
                dst[o + 2] = b64_char((b1 & 15) << 2, cfg.url_safe);
                if cfg.pad {
                    dst[o + 3] = 61;
                }
            }
            return Ok(need);
        }
    }
}

pub fn base64_decode(src: str, dst: ^[]u8, cfg: Base64Cfg) -> Result(usize, EncodingErr) {
    const n: usize = src.len;
    if cfg.pad {
        if n % 4 != 0 {
            return Err(EncodingErr.InvalidLength);
        }
    } else {
        if n % 4 == 1 {
            return Err(EncodingErr.InvalidLength);
        }
    }
    // Characters from left to right: anything outside the alphabet, and `=`
    // when padding is not allowed, is InvalidChar(i).
    var i: usize = 0;
    while i < n {
        const c: u8 = src[i];
        if c == 61 {
            if !cfg.pad {
                return Err(EncodingErr.InvalidChar(i));
            }
        } else {
            if b64_val(c, cfg.url_safe) < 0 {
                return Err(EncodingErr.InvalidChar(i));
            }
        }
        i = i + 1;
    }
    // Padding placement: only one or two `=` at the very end of the text, and
    // never on a group that would have had more than two data characters.
    var pads: usize = 0;
    var data_end: usize = n;
    if cfg.pad {
        var p: usize = n;
        while p > 0 && src[p - 1] == 61 {
            p = p - 1;
        }
        pads = n - p;
        if pads > 2 {
            return Err(EncodingErr.InvalidPadding);
        }
        var j: usize = 0;
        while j < p {
            if src[j] == 61 {
                return Err(EncodingErr.InvalidPadding);
            }
            j = j + 1;
        }
        data_end = p;
        if pads > 0 {
            const rem4: usize = data_end % 4;
            if pads == 2 && rem4 != 2 {
                return Err(EncodingErr.InvalidPadding);
            }
            if pads == 1 && rem4 != 3 {
                return Err(EncodingErr.InvalidPadding);
            }
        }
    }
    // Canonical trailing bits: the low bits of the last data character must
    // be zero (RFC 4648 §3.5).
    const tail: usize = data_end % 4;
    if tail == 2 {
        const last: u8 = src[data_end - 1];
        const lv: i32 = b64_val(last, cfg.url_safe);
        if lv < 0 {
            return Err(EncodingErr.InvalidChar(data_end - 1));
        }
        const lv8: u8 = lv as u8;
        if (lv8 & 15) != 0 {
            return Err(EncodingErr.NonCanonical);
        }
    }
    if tail == 3 {
        const last: u8 = src[data_end - 1];
        const lv: i32 = b64_val(last, cfg.url_safe);
        if lv < 0 {
            return Err(EncodingErr.InvalidChar(data_end - 1));
        }
        const lv8: u8 = lv as u8;
        if (lv8 & 3) != 0 {
            return Err(EncodingErr.NonCanonical);
        }
    }
    // Capacity: decoded size from the number of data characters.
    const groups: usize = data_end / 4;
    var out_len: usize = groups * 3;
    if tail == 2 {
        out_len = out_len + 1;
    }
    if tail == 3 {
        out_len = out_len + 2;
    }
    if dst.len < out_len {
        return Err(EncodingErr.OutOfSpace);
    }
    // Write pass.
    var k: usize = 0;
    var o: usize = 0;
    while data_end - k >= 4 {
        const v0: u8 = b64_val(src[k], cfg.url_safe) as u8;
        const v1: u8 = b64_val(src[k + 1], cfg.url_safe) as u8;
        const v2: u8 = b64_val(src[k + 2], cfg.url_safe) as u8;
        const v3: u8 = b64_val(src[k + 3], cfg.url_safe) as u8;
        dst[o] = (v0 << 2) | (v1 >> 4);
        dst[o + 1] = ((v1 & 15) << 4) | (v2 >> 2);
        dst[o + 2] = ((v2 & 3) << 6) | v3;
        k = k + 4;
        o = o + 3;
    }
    if tail == 2 {
        const v0: u8 = b64_val(src[k], cfg.url_safe) as u8;
        const v1: u8 = b64_val(src[k + 1], cfg.url_safe) as u8;
        dst[o] = (v0 << 2) | (v1 >> 4);
    }
    if tail == 3 {
        const v0: u8 = b64_val(src[k], cfg.url_safe) as u8;
        const v1: u8 = b64_val(src[k + 1], cfg.url_safe) as u8;
        const v2: u8 = b64_val(src[k + 2], cfg.url_safe) as u8;
        dst[o] = (v0 << 2) | (v1 >> 4);
        dst[o + 1] = ((v1 & 15) << 4) | (v2 >> 2);
    }
    return Ok(out_len);
}

pub fn base64_encode_str(a: lifetime, src: []u8, var dst: slice_mut(a, u8), cfg: Base64Cfg) -> Result(str(a), EncodingErr) {
    match base64_encode(src, dst, cfg) {
        Ok(n) => { return Ok(str.from_bytes(dst[0..n])); }
        Err(e) => { return Err(e); }
    }
}

// ---- Percent-encoding ----

fn set_code(set: PercentSet) -> u8 {
    if set == PercentSet.Unreserved {
        return 0;
    }
    if set == PercentSet.Path {
        return 1;
    }
    if set == PercentSet.Query {
        return 2;
    }
    return 3;
}

fn pct_literal(c: u8, kind: u8) -> bool {
    if (c >= 65 && c <= 90) || (c >= 97 && c <= 122) || (c >= 48 && c <= 57) {
        return true;
    }
    if kind == 3 {
        // Form: letters, digits and * - . _ only (a space becomes +).
        return c == 42 || c == 45 || c == 46 || c == 95;
    }
    if c == 45 || c == 46 || c == 95 || c == 126 {
        return true;
    }
    if kind == 0 {
        return false;
    }
    // sub-delims ! $ & ' ( ) * + , ; =
    if c == 33 || c == 36 || c == 38 || c == 39 || c == 40 || c == 41 ||
       c == 42 || c == 43 || c == 44 || c == 59 || c == 61 {
        return true;
    }
    // Path and Query: : @ /
    if c == 58 || c == 64 || c == 47 {
        return true;
    }
    // Query: ?
    if kind == 2 && c == 63 {
        return true;
    }
    return false;
}

pub fn percent_encoded_len(src: []u8, set: PercentSet) -> Option(usize) {
    const kind: u8 = set_code(set);
    const n: usize = src.len;
    var acc: usize = 0;
    var i: usize = 0;
    while i < n {
        const c: u8 = src[i];
        var add: usize = 3;
        if pct_literal(c, kind) {
            add = 1;
        } else if kind == 3 && c == 32 {
            add = 1;
        }
        const next: usize = acc + add;
        if next < acc {
            return Option.None;
        }
        acc = next;
        i = i + 1;
    }
    return Option.Some(acc);
}

pub fn percent_encode(src: []u8, dst: ^[]u8, set: PercentSet) -> Result(usize, EncodingErr) {
    const kind: u8 = set_code(set);
    const n: usize = src.len;
    const need_opt: Option(usize) = percent_encoded_len(src, set);
    match need_opt {
        None => { return Err(EncodingErr.OutOfSpace); }
        Some(need) => {
            if dst.len < need {
                return Err(EncodingErr.OutOfSpace);
            }
            var i: usize = 0;
            var o: usize = 0;
            while i < n {
                const c: u8 = src[i];
                if pct_literal(c, kind) {
                    dst[o] = c;
                    o = o + 1;
                } else if kind == 3 && c == 32 {
                    dst[o] = 43;
                    o = o + 1;
                } else {
                    dst[o] = 37;
                    dst[o + 1] = hex_char(c >> 4, true);
                    dst[o + 2] = hex_char(c & 15, true);
                    o = o + 3;
                }
                i = i + 1;
            }
            return Ok(need);
        }
    }
}

pub fn percent_decode(src: str, dst: ^[]u8, plus_as_space: bool) -> Result(usize, EncodingErr) {
    const n: usize = src.len;
    // Validation and size pass: every `%` must be followed by two hex digits.
    var out_len: usize = 0;
    var i: usize = 0;
    while i < n {
        const c: u8 = src[i];
        if c == 37 {
            if n - i < 3 {
                return Err(EncodingErr.InvalidEscape(i));
            }
            if hex_val(src[i + 1]) < 0 || hex_val(src[i + 2]) < 0 {
                return Err(EncodingErr.InvalidEscape(i));
            }
            out_len = out_len + 1;
            i = i + 3;
        } else if plus_as_space && c == 43 {
            out_len = out_len + 1;
            i = i + 1;
        } else {
            out_len = out_len + 1;
            i = i + 1;
        }
    }
    if dst.len < out_len {
        return Err(EncodingErr.OutOfSpace);
    }
    // Write pass.
    var k: usize = 0;
    var o: usize = 0;
    while k < n {
        const c: u8 = src[k];
        if c == 37 {
            const hi: u8 = hex_val(src[k + 1]) as u8;
            const lo: u8 = hex_val(src[k + 2]) as u8;
            dst[o] = (hi << 4) | lo;
            o = o + 1;
            k = k + 3;
        } else if plus_as_space && c == 43 {
            dst[o] = 32;
            o = o + 1;
            k = k + 1;
        } else {
            dst[o] = c;
            o = o + 1;
            k = k + 1;
        }
    }
    return Ok(out_len);
}

pub fn percent_encode_str(a: lifetime, src: []u8, var dst: slice_mut(a, u8), set: PercentSet) -> Result(str(a), EncodingErr) {
    match percent_encode(src, dst, set) {
        Ok(n) => { return Ok(str.from_bytes(dst[0..n])); }
        Err(e) => { return Err(e); }
    }
}

// ---- Fixed-width integers ----

pub fn u16_to_le(v: u16) -> [2]u8 {
    return [(v & 255) as u8, (v >> 8) as u8];
}

pub fn u16_to_be(v: u16) -> [2]u8 {
    return [(v >> 8) as u8, (v & 255) as u8];
}

pub fn u16_from_le(b: [2]u8) -> u16 {
    return (b[0] as u16) | ((b[1] as u16) << 8);
}

pub fn u16_from_be(b: [2]u8) -> u16 {
    return (b[1] as u16) | ((b[0] as u16) << 8);
}

pub fn u32_to_le(v: u32) -> [4]u8 {
    return [
        (v & 255) as u8,
        ((v >> 8) & 255) as u8,
        ((v >> 16) & 255) as u8,
        (v >> 24) as u8,
    ];
}

pub fn u32_to_be(v: u32) -> [4]u8 {
    return [
        (v >> 24) as u8,
        ((v >> 16) & 255) as u8,
        ((v >> 8) & 255) as u8,
        (v & 255) as u8,
    ];
}

pub fn u32_from_le(b: [4]u8) -> u32 {
    return (b[0] as u32) | ((b[1] as u32) << 8) | ((b[2] as u32) << 16) |
           ((b[3] as u32) << 24);
}

pub fn u32_from_be(b: [4]u8) -> u32 {
    return ((b[0] as u32) << 24) | ((b[1] as u32) << 16) |
           ((b[2] as u32) << 8) | (b[3] as u32);
}

pub fn u64_to_le(v: u64) -> [8]u8 {
    return [
        (v & 255) as u8,
        ((v >> 8) & 255) as u8,
        ((v >> 16) & 255) as u8,
        ((v >> 24) & 255) as u8,
        ((v >> 32) & 255) as u8,
        ((v >> 40) & 255) as u8,
        ((v >> 48) & 255) as u8,
        (v >> 56) as u8,
    ];
}

pub fn u64_to_be(v: u64) -> [8]u8 {
    return [
        (v >> 56) as u8,
        ((v >> 48) & 255) as u8,
        ((v >> 40) & 255) as u8,
        ((v >> 32) & 255) as u8,
        ((v >> 24) & 255) as u8,
        ((v >> 16) & 255) as u8,
        ((v >> 8) & 255) as u8,
        (v & 255) as u8,
    ];
}

pub fn u64_from_le(b: [8]u8) -> u64 {
    return (b[0] as u64) | ((b[1] as u64) << 8) | ((b[2] as u64) << 16) |
           ((b[3] as u64) << 24) | ((b[4] as u64) << 32) |
           ((b[5] as u64) << 40) | ((b[6] as u64) << 48) |
           ((b[7] as u64) << 56);
}

pub fn u64_from_be(b: [8]u8) -> u64 {
    return ((b[0] as u64) << 56) | ((b[1] as u64) << 48) |
           ((b[2] as u64) << 40) | ((b[3] as u64) << 32) |
           ((b[4] as u64) << 24) | ((b[5] as u64) << 16) |
           ((b[6] as u64) << 8) | (b[7] as u64);
}

pub fn get_u16_le(src: []u8, off: usize) -> Option(u16) {
    if off > src.len || src.len - off < 2 {
        return Option.None;
    }
    const v: u16 = (src[off] as u16) | ((src[off + 1] as u16) << 8);
    return Option.Some(v);
}

pub fn get_u16_be(src: []u8, off: usize) -> Option(u16) {
    if off > src.len || src.len - off < 2 {
        return Option.None;
    }
    const v: u16 = ((src[off] as u16) << 8) | (src[off + 1] as u16);
    return Option.Some(v);
}

pub fn get_u32_le(src: []u8, off: usize) -> Option(u32) {
    if off > src.len || src.len - off < 4 {
        return Option.None;
    }
    const v: u32 = (src[off] as u32) | ((src[off + 1] as u32) << 8) |
                   ((src[off + 2] as u32) << 16) |
                   ((src[off + 3] as u32) << 24);
    return Option.Some(v);
}

pub fn get_u32_be(src: []u8, off: usize) -> Option(u32) {
    if off > src.len || src.len - off < 4 {
        return Option.None;
    }
    const v: u32 = ((src[off] as u32) << 24) |
                   ((src[off + 1] as u32) << 16) |
                   ((src[off + 2] as u32) << 8) | (src[off + 3] as u32);
    return Option.Some(v);
}

pub fn get_u64_le(src: []u8, off: usize) -> Option(u64) {
    if off > src.len || src.len - off < 8 {
        return Option.None;
    }
    const v: u64 = (src[off] as u64) | ((src[off + 1] as u64) << 8) |
                   ((src[off + 2] as u64) << 16) |
                   ((src[off + 3] as u64) << 24) |
                   ((src[off + 4] as u64) << 32) |
                   ((src[off + 5] as u64) << 40) |
                   ((src[off + 6] as u64) << 48) |
                   ((src[off + 7] as u64) << 56);
    return Option.Some(v);
}

pub fn get_u64_be(src: []u8, off: usize) -> Option(u64) {
    if off > src.len || src.len - off < 8 {
        return Option.None;
    }
    const v: u64 = ((src[off] as u64) << 56) |
                   ((src[off + 1] as u64) << 48) |
                   ((src[off + 2] as u64) << 40) |
                   ((src[off + 3] as u64) << 32) |
                   ((src[off + 4] as u64) << 24) |
                   ((src[off + 5] as u64) << 16) |
                   ((src[off + 6] as u64) << 8) |
                   (src[off + 7] as u64);
    return Option.Some(v);
}

pub fn put_u16_le(dst: ^[]u8, off: usize, v: u16) -> Result(void, EncodingErr) {
    if off > dst.len || dst.len - off < 2 {
        return Err(EncodingErr.OutOfSpace);
    }
    dst[off] = (v & 255) as u8;
    dst[off + 1] = (v >> 8) as u8;
    return Result.Ok();
}

pub fn put_u16_be(dst: ^[]u8, off: usize, v: u16) -> Result(void, EncodingErr) {
    if off > dst.len || dst.len - off < 2 {
        return Err(EncodingErr.OutOfSpace);
    }
    dst[off] = (v >> 8) as u8;
    dst[off + 1] = (v & 255) as u8;
    return Result.Ok();
}

pub fn put_u32_le(dst: ^[]u8, off: usize, v: u32) -> Result(void, EncodingErr) {
    if off > dst.len || dst.len - off < 4 {
        return Err(EncodingErr.OutOfSpace);
    }
    dst[off] = (v & 255) as u8;
    dst[off + 1] = ((v >> 8) & 255) as u8;
    dst[off + 2] = ((v >> 16) & 255) as u8;
    dst[off + 3] = (v >> 24) as u8;
    return Result.Ok();
}

pub fn put_u32_be(dst: ^[]u8, off: usize, v: u32) -> Result(void, EncodingErr) {
    if off > dst.len || dst.len - off < 4 {
        return Err(EncodingErr.OutOfSpace);
    }
    dst[off] = (v >> 24) as u8;
    dst[off + 1] = ((v >> 16) & 255) as u8;
    dst[off + 2] = ((v >> 8) & 255) as u8;
    dst[off + 3] = (v & 255) as u8;
    return Result.Ok();
}

pub fn put_u64_le(dst: ^[]u8, off: usize, v: u64) -> Result(void, EncodingErr) {
    if off > dst.len || dst.len - off < 8 {
        return Err(EncodingErr.OutOfSpace);
    }
    dst[off] = (v & 255) as u8;
    dst[off + 1] = ((v >> 8) & 255) as u8;
    dst[off + 2] = ((v >> 16) & 255) as u8;
    dst[off + 3] = ((v >> 24) & 255) as u8;
    dst[off + 4] = ((v >> 32) & 255) as u8;
    dst[off + 5] = ((v >> 40) & 255) as u8;
    dst[off + 6] = ((v >> 48) & 255) as u8;
    dst[off + 7] = (v >> 56) as u8;
    return Result.Ok();
}

pub fn put_u64_be(dst: ^[]u8, off: usize, v: u64) -> Result(void, EncodingErr) {
    if off > dst.len || dst.len - off < 8 {
        return Err(EncodingErr.OutOfSpace);
    }
    dst[off] = (v >> 56) as u8;
    dst[off + 1] = ((v >> 48) & 255) as u8;
    dst[off + 2] = ((v >> 40) & 255) as u8;
    dst[off + 3] = ((v >> 32) & 255) as u8;
    dst[off + 4] = ((v >> 24) & 255) as u8;
    dst[off + 5] = ((v >> 16) & 255) as u8;
    dst[off + 6] = ((v >> 8) & 255) as u8;
    dst[off + 7] = (v & 255) as u8;
    return Result.Ok();
}

pub fn bswap16(v: u16) -> u16 {
    return (v << 8) | (v >> 8);
}

pub fn bswap32(v: u32) -> u32 {
    return ((v & 255) << 24) | (((v >> 8) & 255) << 16) |
           (((v >> 16) & 255) << 8) | ((v >> 24) & 255);
}

pub fn bswap64(v: u64) -> u64 {
    return ((v & 255) << 56) | (((v >> 8) & 255) << 48) |
           (((v >> 16) & 255) << 40) | (((v >> 24) & 255) << 32) |
           (((v >> 32) & 255) << 24) | (((v >> 40) & 255) << 16) |
           (((v >> 48) & 255) << 8) | ((v >> 56) & 255);
}
