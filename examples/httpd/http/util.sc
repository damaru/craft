// util.sc: small safe helpers shared by the HTTP core.
// 100% safe SafeC: no unsafe, no foreign declarations, no raw pointers.
use text = include(std/str.sc);

pub fn append_u64(out: ^text.String, v: u64) -> void {
    var digits: [20]u8;
    var n: usize = 0;
    var x: u64 = v;
    if x == 0 {
        out.push_byte(48);
        return;
    }
    while x > 0 {
        digits[n] = ((x % 10) + 48) as u8;
        n = n + 1;
        x = x / 10;
    }
    while n > 0 {
        n = n - 1;
        out.push_byte(digits[n]);
    }
}

pub fn append_i64(out: ^text.String, v: i64) -> void {
    if v < 0 {
        out.push_byte(45);
        const mag: u64 = (0 as u64) - (v as u64);
        append_u64(out, mag);
        return;
    }
    append_u64(out, v as u64);
}

pub fn append_hex_u64(out: ^text.String, v: u64) -> void {
    const hex: str = "0123456789abcdef";
    var started: bool = false;
    var shift: i32 = 60;
    while shift >= 0 {
        const nib: u64 = (v >> (shift as u32)) & 15;
        if nib != 0 || started || shift == 0 {
            started = true;
            out.push_byte(hex[nib as usize]);
        }
        shift = shift - 4;
    }
}

pub fn parse_u64(s: str) -> Option(u64) {
    if s.len == 0 { return None; }
    var v: u64 = 0;
    var i: usize = 0;
    while i < s.len {
        const c: u8 = s[i];
        if c < 48 || c > 57 { return None; }
        const d: u64 = (c - 48) as u64;
        if v > 1844674407370955161 { return None; }
        if v == 1844674407370955161 && d > 5 { return None; }
        v = v * 10 + d;
        i = i + 1;
    }
    return Some(v);
}

pub fn ascii_lower_byte(c: u8) -> u8 {
    if c >= 65 && c <= 90 { return c + 32; }
    return c;
}

pub fn str_eq_nocase(a: str, b: str) -> bool {
    if a.len != b.len { return false; }
    var i: usize = 0;
    while i < a.len {
        if ascii_lower_byte(a[i]) != ascii_lower_byte(b[i]) { return false; }
        i = i + 1;
    }
    return true;
}

pub fn str_starts_with(s: str, prefix: str) -> bool {
    if s.len < prefix.len { return false; }
    var i: usize = 0;
    while i < prefix.len {
        if s[i] != prefix[i] { return false; }
        i = i + 1;
    }
    return true;
}

pub fn str_ends_with(s: str, suffix: str) -> bool {
    if s.len < suffix.len { return false; }
    var i: usize = 0;
    while i < suffix.len {
        if s[s.len - suffix.len + i] != suffix[i] { return false; }
        i = i + 1;
    }
    return true;
}

pub fn str_contains(s: str, needle: str) -> bool {
    if needle.len == 0 { return true; }
    if s.len < needle.len { return false; }
    var i: usize = 0;
    while i + needle.len <= s.len {
        var j: usize = 0;
        var ok: bool = true;
        while j < needle.len {
            if s[i + j] != needle[j] { ok = false; break; }
            j = j + 1;
        }
        if ok { return true; }
        i = i + 1;
    }
    return false;
}

pub fn copy_bytes(dst: ^text.String, src: []u8) -> void {
    var i: usize = 0;
    while i < src.len {
        dst.push_byte(src[i]);
        i = i + 1;
    }
}

pub fn str_to_lower(s: str) -> text.String {
    var out: text.String = text.String.with_capacity(s.len);
    var i: usize = 0;
    while i < s.len {
        out.push_byte(ascii_lower_byte(s[i]));
        i = i + 1;
    }
    return out;
}

pub fn str_equal(a: str, b: str) -> bool {
    if a.len != b.len { return false; }
    var i: usize = 0;
    while i < a.len {
        if a[i] != b[i] { return false; }
        i = i + 1;
    }
    return true;
}
