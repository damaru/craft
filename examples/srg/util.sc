// util.sc — small safe helpers shared by srg (ported from ripgrep).
use text = include(std/str.sc);
use vec = include(std/vec.sc);

pub fn eq_ci(a: u8, b: u8) -> bool {
    if a == b { return true; }
    return to_lower(a) == to_lower(b);
}

pub fn to_lower(c: u8) -> u8 {
    if c >= 65 && c <= 90 { return c + 32; }
    return c;
}

pub fn to_upper(c: u8) -> u8 {
    if c >= 97 && c <= 122 { return c - 32; }
    return c;
}

pub fn is_word(c: u8) -> bool {
    return (c >= 48 && c <= 57) || (c >= 65 && c <= 90) || (c >= 97 && c <= 122) || c == 95;
}

pub fn is_space(c: u8) -> bool {
    return c == 32 || (c >= 9 && c <= 13);
}

pub fn bytes_eq(a: str, b: str) -> bool {
    if a.len != b.len { return false; }
    var i: usize = 0;
    while i < a.len {
        if a[i] != b[i] { return false; }
        i = i + 1;
    }
    return true;
}

pub fn bytes_eq_ci(a: str, b: str) -> bool {
    if a.len != b.len { return false; }
    var i: usize = 0;
    while i < a.len {
        if !eq_ci(a[i], b[i]) { return false; }
        i = i + 1;
    }
    return true;
}

pub fn starts_with_at(hay: str, needle: str, at: usize, ic: bool) -> bool {
    if at + needle.len > hay.len { return false; }
    var i: usize = 0;
    while i < needle.len {
        if ic {
            if !eq_ci(hay[at + i], needle[i]) { return false; }
        } else {
            if hay[at + i] != needle[i] { return false; }
        }
        i = i + 1;
    }
    return true;
}

pub fn find_byte_from(s: str, b: u8, from: usize) -> i64 {
    var i: usize = from;
    while i < s.len {
        if s[i] == b { return i as i64; }
        i = i + 1;
    }
    return -1;
}

// Literal substring search in s[from..]; returns absolute byte index or -1.
pub fn find_sub_from(s: str, needle: str, from: usize, ic: bool) -> i64 {
    if needle.len == 0 { return from as i64; }
    if needle.len > s.len { return -1; }
    if from > s.len { return -1; }
    var i: usize = from;
    while i + needle.len <= s.len {
        if starts_with_at(s, needle, i, ic) { return i as i64; }
        i = i + 1;
    }
    return -1;
}

pub fn lower_ascii(s: str) -> text.String {
    var out: text.String = text.String.with_capacity(s.len);
    var i: usize = 0;
    while i < s.len {
        out.push_byte(to_lower(s[i]));
        i = i + 1;
    }
    return out;
}

pub fn has_upper(s: str) -> bool {
    var i: usize = 0;
    while i < s.len {
        const c = s[i];
        if c >= 65 && c <= 90 { return true; }
        i = i + 1;
    }
    return false;
}

pub fn usize_string(v: usize) -> text.String {
    var out: text.String = text.String.new();
    if v == 0 {
        out.push_byte(48);
        return out;
    }
    var tmp: [32]u8;
    var n: usize = 0;
    var x: usize = v;
    while x > 0 {
        tmp[n] = 48 + (x % 10) as u8;
        n = n + 1;
        x = x / 10;
    }
    while n > 0 {
        n = n - 1;
        out.push_byte(tmp[n]);
    }
    return out;
}

// Parse a non-negative decimal integer; -1 on empty/invalid/overflow.
pub fn parse_usize(s: str) -> i64 {
    if s.len == 0 { return -1; }
    var v: i64 = 0;
    var i: usize = 0;
    while i < s.len {
        const c = s[i];
        if c < 48 || c > 57 { return -1; }
        if v > 922337203685477580 { return -1; }
        v = v * 10 + (c - 48) as i64;
        i = i + 1;
    }
    return v;
}

pub fn join_path(a: str, b: str) -> text.String {
    if a.len == 0 { return text.String.from_str(b); }
    var out: text.String = text.String.with_capacity(a.len + b.len + 1);
    out.push_str(a);
    if a[a.len - 1] != 47 {
        out.push_byte(47);
    }
    out.push_str(b);
    return out;
}

pub fn basename(p: str) -> str {
    var i: usize = p.len;
    while i > 0 {
        if p[i - 1] == 47 { return p[i..p.len]; }
        i = i - 1;
    }
    return p;
}

pub fn dirname(p: str) -> str {
    var i: usize = p.len;
    while i > 0 {
        if p[i - 1] == 47 {
            if i == 1 { return p[0..1]; }
            return p[0..i - 1];
        }
        i = i - 1;
    }
    return "";
}

pub fn extension(p: str) -> str {
    const base: str = basename(p);
    var i: usize = base.len;
    while i > 0 {
        i = i - 1;
        if base[i] == 46 {
            if i == 0 { return ""; }
            return base[i + 1..base.len];
        }
    }
    return "";
}

// Copy bytes s[from..to] into a fresh String.
pub fn dup_slice(s: str, from: usize, to: usize) -> text.String {
    var out: text.String = text.String.with_capacity(to - from);
    var i: usize = from;
    while i < to {
        out.push_byte(s[i]);
        i = i + 1;
    }
    return out;
}

// Copy a slice of a byte vector into a String.
pub fn vec_slice_to_string(v: ref(vec.Vec(u8)), from: usize, to: usize) -> text.String {
    var out: text.String = text.String.with_capacity(to - from);
    var i: usize = from;
    while i < to {
        out.push_byte(v.get(i));
        i = i + 1;
    }
    return out;
}

// True if a pattern contains glob metacharacters.
pub fn has_glob_meta(s: str) -> bool {
    var i: usize = 0;
    while i < s.len {
        const c = s[i];
        if c == 42 || c == 63 || c == 91 || c == 123 || c == 92 { return true; }
        i = i + 1;
    }
    return false;
}
