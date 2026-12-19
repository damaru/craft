// ============================================================================
// STATUS: EARLY DRAFT — verified with `safec check` only (NOT runtime-tested).
// This file MUST be reviewed, audited (especially Windows drive/UNC edge cases
// and `..` normalization), and runtime-tested once M6 lands.
//
// Spec:         spec/lib/path.md
// Bindings:     none (Tier 2: allocates String/Vec; textual only, no OS calls)
// Revisit for:  M6 runtime tests; M7 contracts, laws, and theorems.
//
// REVISIT-M7-RULES:
//   - normalize idempotence:
//     theorem normalize_idempotent(p: str) -> eq(..., normalize(normalize(p)), normalize(p)) by test(sample(128))
//   - dirname / basename / extension: returned slice lengths <= p.len.
// ============================================================================

use text = include(std/str.sc);
use vec = include(std/vec.sc);

pub const SEP: u8 = 47; // '/'

pub fn is_absolute(p: str) -> bool {
    return p.len > 0 && p[0] == SEP;
}

pub fn join(a: str, b: str) -> text.String {
    if b.len == 0 { return text.String.from_str(a); }
    if is_absolute(b) || a.len == 0 { return text.String.from_str(b); }
    var out: text.String = text.String.with_capacity(a.len + 1 + b.len);
    out.push_str(a);
    if a[a.len - 1] != SEP {
        out.push_byte(SEP);
    }
    out.push_str(b);
    return out;
}

pub fn dirname(a: lifetime, p: str(a)) -> str(a) {
    if p.len == 0 { return "."; }
    var end: usize = p.len;
    while end > 1 && p[end - 1] == SEP {
        end = end - 1;
    }
    var i: usize = end;
    while i > 0 {
        i = i - 1;
        if p[i] == SEP {
            if i == 0 { return "/"; }
            return p[0..i];
        }
    }
    return ".";
}

pub fn basename(a: lifetime, p: str(a)) -> str(a) {
    if p.len == 0 { return ""; }
    var end: usize = p.len;
    while end > 1 && p[end - 1] == SEP {
        end = end - 1;
    }
    if end == 1 && p[0] == SEP { return "/"; }
    var i: usize = end;
    while i > 0 {
        i = i - 1;
        if p[i] == SEP {
            return p[i + 1..end];
        }
    }
    return p[0..end];
}

pub fn extension(a: lifetime, p: str(a)) -> Option(str(a)) {
    const base: str(a) = basename(p);
    var i: usize = base.len;
    while i > 0 {
        i = i - 1;
        if base[i] == 46 { // '.'
            if i == 0 { return None; }
            return Some(base[i + 1..base.len]);
        }
    }
    return None;
}

pub fn stem(a: lifetime, p: str(a)) -> str(a) {
    const base: str(a) = basename(p);
    var i: usize = base.len;
    while i > 0 {
        i = i - 1;
        if base[i] == 46 {
            if i == 0 { return base; }
            return base[0..i];
        }
    }
    return base;
}

// TODO(M7-RULES): Revisit in M7:
//   theorem normalize_idempotent(p: str) -> ... by test(sample(128))
pub fn normalize(p: str) -> text.String {
    if p.len == 0 { return text.String.from_str("."); }
    const abs: bool = is_absolute(p);
    var parts: vec.Vec(str) = vec.Vec.new();
    var i: usize = 0;
    while i < p.len {
        while i < p.len && p[i] == SEP { i = i + 1; }
        const begin: usize = i;
        while i < p.len && p[i] != SEP { i = i + 1; }
        if i > begin {
            const seg: str = p[begin..i];
            if text.equal(seg, ".") {
                // skip
            } else if text.equal(seg, "..") {
                if parts.len() > 0 && !text.equal(parts.get(parts.len() - 1), "..") {
                    const _ = parts.pop();
                } else if !abs {
                    parts.push(seg);
                }
            } else {
                parts.push(seg);
            }
        }
    }
    var out: text.String = text.String.new();
    if abs { out.push_byte(SEP); }
    var k: usize = 0;
    while k < parts.len() {
        if k > 0 { out.push_byte(SEP); }
        out.push_str(parts.get(k));
        k = k + 1;
    }
    if out.len() == 0 {
        if abs { return text.String.from_str("/"); }
        return text.String.from_str(".");
    }
    return out;
}
