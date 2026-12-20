// ============================================================================
// STATUS: RUNTIME-TESTED — verified with `safec check` and `compiler/tests/stdlib/`.
// (compiler/tests/stdlib/ok_std_utf8.sh), including maximal-subpart
// replacement, overlong/surrogate/out-of-range/truncated validation errors.
//
// Spec:         spec/lib/utf8.md
// Bindings:     none (Tier 1, freestanding)
// Revisit for:  M6 runtime tests; M7 contracts, laws, and theorems.
//
// REVISIT-M7-RULES:
//   - len_utf8: ensures((n) => n >= 1 && n <= 4) by proof.
//   - encode / decode round-trip:
//     theorem utf8_roundtrip(c: char) -> ... by test(all())
//   - encode_into: requires(dst.len >= len_utf8(c)); ensures((n) => n == len_utf8(c)).
//   - validate: ensures(Err(e) => e.at <= b.len); loop decreases(b.len - i).
//   - Utf8Chars.next: always advances self.pos by >= 1 when pos < len;
//     loop decreases(s.len - pos).
// ============================================================================

use error = include(std/error.sc);

pragma(non_exhaustive)
pub enum Utf8ErrKind {
    Empty,
    Truncated,
    InvalidLead,
    InvalidContinuation,
    Overlong,
    Surrogate,
    OutOfRange,
}

pub struct Utf8Err {
    pub at: usize,
    pub kind: Utf8ErrKind,
}

pub fn Utf8Err.message(a: lifetime, self: ref(a, Utf8Err)) -> str(a) {
    match self.kind {
        Utf8ErrKind.Empty               => { return "invalid UTF-8: empty input"; }
        Utf8ErrKind.Truncated           => { return "invalid UTF-8: truncated sequence"; }
        Utf8ErrKind.InvalidLead         => { return "invalid UTF-8: invalid lead byte"; }
        Utf8ErrKind.InvalidContinuation => { return "invalid UTF-8: invalid continuation byte"; }
        Utf8ErrKind.Overlong            => { return "invalid UTF-8: overlong encoding"; }
        Utf8ErrKind.Surrogate           => { return "invalid UTF-8: surrogate code point"; }
        Utf8ErrKind.OutOfRange          => { return "invalid UTF-8: code point out of range"; }
    }
}

satisfy error.Error(Utf8Err) {
    const message = Utf8Err.message;
}

// TODO(M7-RULES): Revisit in M7:
//   ensures((n) => n >= 1 && n <= 4) by proof
pub fn len_utf8(c: char) -> usize {
    const cp: u32 = c as u32;
    if cp < 0x80 { return 1; }
    if cp < 0x800 { return 2; }
    if cp < 0x10000 { return 3; }
    return 4;
}

// TODO(M7-RULES): Revisit in M7:
//   theorem utf8_roundtrip(c: char) -> ... by test(all())
pub fn encode(c: char) -> ([4]u8, usize) {
    const cp: u32 = c as u32;
    var out: [4]u8;
    if cp < 0x80 {
        out[0] = cp as u8;
        return (out, 1);
    }
    if cp < 0x800 {
        out[0] = (0xC0 | (cp >> 6)) as u8;
        out[1] = (0x80 | (cp & 0x3F)) as u8;
        return (out, 2);
    }
    if cp < 0x10000 {
        out[0] = (0xE0 | (cp >> 12)) as u8;
        out[1] = (0x80 | ((cp >> 6) & 0x3F)) as u8;
        out[2] = (0x80 | (cp & 0x3F)) as u8;
        return (out, 3);
    }
    out[0] = (0xF0 | (cp >> 18)) as u8;
    out[1] = (0x80 | ((cp >> 12) & 0x3F)) as u8;
    out[2] = (0x80 | ((cp >> 6) & 0x3F)) as u8;
    out[3] = (0x80 | (cp & 0x3F)) as u8;
    return (out, 4);
}

// TODO(M7-RULES): Revisit in M7:
//   requires(dst.len >= len_utf8(c))
//   ensures((n) => n == len_utf8(c)) by proof
pub fn encode_into(c: char, dst: ^[]u8) -> usize {
    const pair: ([4]u8, usize) = encode(c);
    const buf: [4]u8 = pair.0;
    const n: usize = pair.1;
    if dst.len < n {
        trap("utf8.encode_into: destination slice too short");
    }
    var i: usize = 0;
    while i < n {
        dst[i] = buf[i];
        i = i + 1;
    }
    return n;
}

fn is_cont(b: u8) -> bool {
    return (b & 0xC0) == 0x80;
}

fn decode_bytes(b: []u8, base: usize) -> Result((char, usize), Utf8Err) {
    if b.len == 0 {
        return Err(Utf8Err { at: base, kind: Utf8ErrKind.Empty });
    }
    const b0: u8 = b[0];
    if b0 < 0x80 {
        return Ok((b0 as char, 1));
    }
    if b0 < 0xC0 {
        return Err(Utf8Err { at: base, kind: Utf8ErrKind.InvalidLead });
    }
    if b0 < 0xC2 {
        return Err(Utf8Err { at: base, kind: Utf8ErrKind.Overlong });
    }
    if b0 < 0xE0 {
        if b.len < 2 {
            return Err(Utf8Err { at: base, kind: Utf8ErrKind.Truncated });
        }
        const b1: u8 = b[1];
        if !is_cont(b1) {
            return Err(Utf8Err { at: base, kind: Utf8ErrKind.InvalidContinuation });
        }
        const cp: u32 = (((b0 & 0x1F) as u32) << 6) | ((b1 & 0x3F) as u32);
        return Ok((cp as char, 2));
    }
    if b0 < 0xF0 {
        if b.len < 3 {
            return Err(Utf8Err { at: base, kind: Utf8ErrKind.Truncated });
        }
        const b1: u8 = b[1];
        const b2: u8 = b[2];
        if !is_cont(b1) {
            return Err(Utf8Err { at: base, kind: Utf8ErrKind.InvalidContinuation });
        }
        if !is_cont(b2) {
            return Err(Utf8Err { at: base, kind: Utf8ErrKind.InvalidContinuation });
        }
        if b0 == 0xE0 && b1 < 0xA0 {
            return Err(Utf8Err { at: base, kind: Utf8ErrKind.Overlong });
        }
        if b0 == 0xED && b1 >= 0xA0 {
            return Err(Utf8Err { at: base, kind: Utf8ErrKind.Surrogate });
        }
        const cp: u32 = (((b0 & 0x0F) as u32) << 12)
                      | (((b1 & 0x3F) as u32) << 6)
                      | ((b2 & 0x3F) as u32);
        return Ok((cp as char, 3));
    }
    if b0 <= 0xF4 {
        if b.len < 4 {
            return Err(Utf8Err { at: base, kind: Utf8ErrKind.Truncated });
        }
        const b1: u8 = b[1];
        const b2: u8 = b[2];
        const b3: u8 = b[3];
        if !is_cont(b1) {
            return Err(Utf8Err { at: base, kind: Utf8ErrKind.InvalidContinuation });
        }
        if !is_cont(b2) {
            return Err(Utf8Err { at: base, kind: Utf8ErrKind.InvalidContinuation });
        }
        if !is_cont(b3) {
            return Err(Utf8Err { at: base, kind: Utf8ErrKind.InvalidContinuation });
        }
        if b0 == 0xF0 && b1 < 0x90 {
            return Err(Utf8Err { at: base, kind: Utf8ErrKind.Overlong });
        }
        if b0 == 0xF4 && b1 >= 0x90 {
            return Err(Utf8Err { at: base, kind: Utf8ErrKind.OutOfRange });
        }
        const cp: u32 = (((b0 & 0x07) as u32) << 18)
                      | (((b1 & 0x3F) as u32) << 12)
                      | (((b2 & 0x3F) as u32) << 6)
                      | ((b3 & 0x3F) as u32);
        return Ok((cp as char, 4));
    }
    return Err(Utf8Err { at: base, kind: Utf8ErrKind.OutOfRange });
}

fn decode_str_at(s: str, off: usize) -> Result((char, usize), Utf8Err) {
    const rem: usize = s.len - off;
    if rem == 0 {
        return Err(Utf8Err { at: off, kind: Utf8ErrKind.Empty });
    }
    const b0: u8 = s[off];
    if b0 < 0x80 {
        return Ok((b0 as char, 1));
    }
    if b0 < 0xC0 {
        return Err(Utf8Err { at: off, kind: Utf8ErrKind.InvalidLead });
    }
    if b0 < 0xC2 {
        return Err(Utf8Err { at: off, kind: Utf8ErrKind.Overlong });
    }
    if b0 < 0xE0 {
        if rem < 2 {
            return Err(Utf8Err { at: off, kind: Utf8ErrKind.Truncated });
        }
        const b1: u8 = s[off + 1];
        if !is_cont(b1) {
            return Err(Utf8Err { at: off, kind: Utf8ErrKind.InvalidContinuation });
        }
        const cp: u32 = (((b0 & 0x1F) as u32) << 6) | ((b1 & 0x3F) as u32);
        return Ok((cp as char, 2));
    }
    if b0 < 0xF0 {
        if rem < 3 {
            return Err(Utf8Err { at: off, kind: Utf8ErrKind.Truncated });
        }
        const b1: u8 = s[off + 1];
        const b2: u8 = s[off + 2];
        if !is_cont(b1) {
            return Err(Utf8Err { at: off, kind: Utf8ErrKind.InvalidContinuation });
        }
        if !is_cont(b2) {
            return Err(Utf8Err { at: off, kind: Utf8ErrKind.InvalidContinuation });
        }
        if b0 == 0xE0 && b1 < 0xA0 {
            return Err(Utf8Err { at: off, kind: Utf8ErrKind.Overlong });
        }
        if b0 == 0xED && b1 >= 0xA0 {
            return Err(Utf8Err { at: off, kind: Utf8ErrKind.Surrogate });
        }
        const cp: u32 = (((b0 & 0x0F) as u32) << 12)
                      | (((b1 & 0x3F) as u32) << 6)
                      | ((b2 & 0x3F) as u32);
        return Ok((cp as char, 3));
    }
    if b0 <= 0xF4 {
        if rem < 4 {
            return Err(Utf8Err { at: off, kind: Utf8ErrKind.Truncated });
        }
        const b1: u8 = s[off + 1];
        const b2: u8 = s[off + 2];
        const b3: u8 = s[off + 3];
        if !is_cont(b1) {
            return Err(Utf8Err { at: off, kind: Utf8ErrKind.InvalidContinuation });
        }
        if !is_cont(b2) {
            return Err(Utf8Err { at: off, kind: Utf8ErrKind.InvalidContinuation });
        }
        if !is_cont(b3) {
            return Err(Utf8Err { at: off, kind: Utf8ErrKind.InvalidContinuation });
        }
        if b0 == 0xF0 && b1 < 0x90 {
            return Err(Utf8Err { at: off, kind: Utf8ErrKind.Overlong });
        }
        if b0 == 0xF4 && b1 >= 0x90 {
            return Err(Utf8Err { at: off, kind: Utf8ErrKind.OutOfRange });
        }
        const cp: u32 = (((b0 & 0x07) as u32) << 18)
                      | (((b1 & 0x3F) as u32) << 12)
                      | (((b2 & 0x3F) as u32) << 6)
                      | ((b3 & 0x3F) as u32);
        return Ok((cp as char, 4));
    }
    return Err(Utf8Err { at: off, kind: Utf8ErrKind.OutOfRange });
}

pub fn decode(s: str) -> Result((char, usize), Utf8Err) {
    return decode_str_at(s, 0);
}

// TODO(M7-RULES): Revisit in M7:
//   loop decreases(b.len - i)
//   ensures(Err(e) => e.at <= b.len)
pub fn validate(a: lifetime, b: slice(a, u8)) -> Result(str(a), Utf8Err) {
    const s: str = str.from_bytes(b);
    var i: usize = 0;
    while i < s.len {
        match decode_str_at(s, i) {
            Ok(pair) => { i = i + pair.1; }
            Err(e) => { return Err(e); }
        }
    }
    return Ok(s);
}

pub fn is_valid(s: str) -> bool {
    var i: usize = 0;
    while i < s.len {
        match decode_str_at(s, i) {
            Ok(pair) => { i = i + pair.1; }
            Err(_) => { return false; }
        }
    }
    return true;
}

pub fn is_char_boundary(s: str, i: usize) -> bool {
    if i == 0 || i == s.len {
        return true;
    }
    if i > s.len {
        return false;
    }
    return !is_cont(s[i]);
}

pub struct Utf8Chars(a: lifetime) {
    s: str(a),
    pos: usize,
}

pub fn chars(a: lifetime, s: str(a)) -> Utf8Chars(a) {
    return Utf8Chars { s: s, pos: 0 };
}

pub fn Utf8Chars(a: lifetime).as_str(self: &Utf8Chars(a)) -> str(a) {
    return self.s[self.pos..self.s.len];
}

// Length of the maximal ill-formed subsequence starting at off (Unicode
// §3.9 substitution of maximal subparts): the longest prefix that could begin
// a well-formed sequence, at least one byte.
fn ill_formed_len(s: str, off: usize) -> usize {
    const n: usize = s.len - off;
    const b0: u8 = s[off];
    if b0 < 0xC2 || b0 > 0xF4 { return 1; }
    if b0 <= 0xDF {
        return 1;
    }
    if b0 <= 0xEF {
        if n < 2 { return 1; }
        const b1: u8 = s[off + 1];
        if b0 == 0xE0 {
            if b1 < 0xA0 || b1 > 0xBF { return 1; }
        } else if b0 == 0xED {
            if b1 < 0x80 || b1 > 0x9F { return 1; }
        } else if !is_cont(b1) {
            return 1;
        }
        if n < 3 { return 2; }
        if !is_cont(s[off + 2]) { return 2; }
        return 3;
    }
    if n < 2 { return 1; }
    const b1: u8 = s[off + 1];
    if b0 == 0xF0 {
        if b1 < 0x90 || b1 > 0xBF { return 1; }
    } else if b0 == 0xF4 {
        if b1 < 0x80 || b1 > 0x8F { return 1; }
    } else if !is_cont(b1) {
        return 1;
    }
    if n < 3 { return 2; }
    if !is_cont(s[off + 2]) { return 2; }
    if n < 4 { return 3; }
    if !is_cont(s[off + 3]) { return 3; }
    return 4;
}

// TODO(M7-RULES): Revisit in M7:
//   invariant self.pos <= self.s.len
//   ensures(Some(_) => self.pos > old(self.pos))
pub fn Utf8Chars(a: lifetime).next(self: ^Utf8Chars(a)) -> Option(char) {
    if self.pos >= self.s.len {
        return None;
    }
    const off: usize = self.pos;
    match decode_str_at(self.s, off) {
        Ok(pair) => {
            self.pos = off + pair.1;
            return Some(pair.0);
        }
        Err(_) => {
            // One U+FFFD per maximal ill-formed subsequence.
            self.pos = off + ill_formed_len(self.s, off);
            return Some(0xFFFD as char);
        }
    }
}

satisfy(a: lifetime) Iterator(Utf8Chars(a), char) {
    const next = Utf8Chars.next;
}

pub fn char_count(s: str) -> usize {
    var it = chars(s);
    var n: usize = 0;
    while true {
        match it.next() {
            Some(_) => { n = n + 1; }
            None => { return n; }
        }
    }
}
