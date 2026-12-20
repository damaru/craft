// ============================================================================
// STATUS: EARLY DRAFT — verified with `safec check` only (NOT runtime-tested).
// This file MUST be reviewed, audited (especially CStr/CString NUL-termination
// and unsafe pointer-to-slice views), and runtime-tested once M6 lands.
//
// Spec:         spec/lib/str.md, spec/memory.md §4–§4a
// Bindings:     none (uses std/vec allocator)
// Revisit for:  M6 runtime tests; M7 contracts, laws, and theorems.
//
// REVISIT-M7-RULES:
//   - CString invariant: buf.len() >= 1 && buf[buf.len() - 1] == 0 &&
//     forall i < buf.len() - 1: buf[i] != 0.
//   - String Eq / Ord / Hash laws (delegated to byte-sequence order).
//   - trim_ascii / find / rfind: loop decreases(hi - lo) / decreases(s.len - i).
//   - Note spec/proposals/cstr-as-str-utf8-consistency.md for CStr.as_str.
// ============================================================================

use error = include(std/error.sc);
use mem = include(std/mem.sc);
use rw = include(std/rw.sc);
use fmt = include(std/fmt.sc);
use hash = include(std/hash.sc);
use utf8 = include(std/utf8.sc);
use vec = include(std/vec.sc);

extern "C" {
    fn strlen(s: ptr const c_char) -> usize;
    fn sc_slice_from_raw_u8(p: ptr const u8, len: usize) -> []u8;
}

pub struct NulErr {
    pub at: usize,
}

pub fn NulErr.message(a: lifetime, self: ref(a, NulErr)) -> str(a) {
    return "interior NUL byte in C string";
}

satisfy error.Error(NulErr) {
    const message = NulErr.message;
}

// ---- String ----

pub struct String {
    buf: vec.Vec(u8),
}

pub fn String.new() -> String {
    return String { buf: vec.Vec.new() };
}

pub fn String.with_capacity(cap: usize) -> String {
    return String { buf: vec.Vec.with_capacity(cap) };
}

pub fn String.len(self: &String) -> usize { return self.buf.len(); }
pub fn String.is_empty(self: &String) -> bool { return self.buf.is_empty(); }
pub fn String.capacity(self: &String) -> usize { return self.buf.capacity(); }

pub fn String.reserve(self: ^String, extra: usize) -> void {
    self.buf.reserve(extra);
}

pub fn String.try_reserve(self: ^String, extra: usize) -> Result(void, mem.AllocErr) {
    return self.buf.try_reserve(extra);
}

pub fn String.push_byte(self: ^String, b: u8) -> void {
    self.buf.push(b);
}

pub fn String.push_str(self: ^String, s: str) -> void {
    self.buf.reserve(s.len);
    var i: usize = 0;
    while i < s.len {
        self.buf.push(s[i]);
        i = i + 1;
    }
}

pub fn String.try_push_str(self: ^String, s: str) -> Result(void, mem.AllocErr) {
    match self.buf.try_reserve(s.len) {
        Err(e) => { return Err(e); }
        Ok(_) => {
            var i: usize = 0;
            while i < s.len {
                self.buf.push(s[i]);
                i = i + 1;
            }
            return Ok();
        }
    }
}

pub fn String.push_char(self: ^String, c: char) -> void {
    const pair: ([4]u8, usize) = utf8.encode(c);
    const b: [4]u8 = pair.0;
    const n: usize = pair.1;
    self.buf.extend_from_slice(b[0..n]);
}

pub fn String.clear(self: ^String) -> void { self.buf.clear(); }
pub fn String.truncate(self: ^String, n: usize) -> void { self.buf.truncate(n); }

pub fn String.from_str(s: str) -> String {
    var out: String = String.with_capacity(s.len);
    out.push_str(s);
    return out;
}

pub fn String.try_from_str(s: str) -> Result(String, mem.AllocErr) {
    var out: String = String.new();
    match out.try_push_str(s) {
        Err(e) => { return Err(e); }
        Ok(_) => { return Ok(out); }
    }
}

pub fn String.from_vec(v: vec.Vec(u8)) -> String {
    return String { buf: v };
}

pub fn String.into_bytes(self: String) -> vec.Vec(u8) {
    const String { buf } = self;
    return buf;
}

pub fn String.from_utf8(b: []u8) -> Result(String, utf8.Utf8Err) {
    match utf8.validate(b) {
        Err(e) => { return Err(e); }
        Ok(s) => { return Ok(String.from_str(s)); }
    }
}

pub fn String.clone(self: &String) -> String {
    return String { buf: self.buf.clone() };
}

pub fn String.as_bytes(a: lifetime, self: ref(a, String)) -> slice(a, u8) {
    if self.buf.len() == 0 {
        const empty: str = "";
        unsafe { return sc_slice_from_raw_u8(raw_ptr(empty), 0); }
    }
    unsafe {
        const p: ptr const u8 = (self.buf.get_ref(0) as ptr const u8);
        return sc_slice_from_raw_u8(p, self.buf.len());
    }
}

pub fn String.as_str(a: lifetime, self: ref(a, String)) -> str(a) {
    return str.from_bytes(self.as_bytes());
}

pub fn String.write_bytes(self: mut(String), b: []u8) -> Result(usize, rw.IoErr) {
    self.buf.extend_from_slice(b);
    return Ok(b.len);
}

pub fn String.flush_bytes(self: mut(String)) -> Result(void, rw.IoErr) {
    return Ok();
}

satisfy AsStr(String) {
    const as_str = String.as_str;
}

satisfy rw.Writer(String) {
    const write = String.write_bytes;
    const flush = String.flush_bytes;
}

pub fn string_fmt(a: lifetime, self: &String, f: ^fmt.Formatter(a)) -> Result(void, fmt.FmtErr) {
    return f.pad(self.as_str());
}

satisfy fmt.Format(String) {
    const format = string_fmt;
}

pub fn string_hash(H: type, self: &String, h: ^H) -> void where hash.Hasher(H) {
    h.write(self.as_bytes());
}

satisfy hash.Hash(String) {
    const hash = string_hash;
}

satisfy hash.StrKey(String) {
}

pub fn string_equals(a: &String, b: &String) -> bool {
    const ab: []u8 = a.as_bytes();
    const bb: []u8 = b.as_bytes();
    if ab.len != bb.len { return false; }
    var i: usize = 0;
    while i < ab.len {
        if ab[i] != bb[i] { return false; }
        i = i + 1;
    }
    return true;
}

// TODO(M7-RULES): replace `by assume` with `by proof` once byte-slice equality
// laws are provable in M7.
satisfy PartialEq(String) {
    const equals = string_equals;
}

satisfy Eq(String) {
    theorem reflexive  by assume("byte-wise String equality is reflexive");
    theorem symmetric  by assume("byte-wise String equality is symmetric");
    theorem transitive by assume("byte-wise String equality is transitive");
}

pub fn String.format(T: type, v: &T) -> String where fmt.Format(T) {
    var s: String = String.new();
    var fm = fmt.Formatter.new(^s);
    const _ = fm.put(v);
    return s;
}

// ---- CString & CStr ----

pub struct CString {
    buf: vec.Vec(u8),
}

pub struct CStr(a: lifetime) {
    bytes: slice(a, u8),
}

pub fn CString.from_bytes(b: []u8) -> Result(CString, NulErr) {
    var i: usize = 0;
    while i < b.len {
        if b[i] == 0 {
            return Err(NulErr { at: i });
        }
        i = i + 1;
    }
    var v: vec.Vec(u8) = vec.Vec.with_capacity(b.len + 1);
    v.extend_from_slice(b);
    v.push(0);
    return Ok(CString { buf: v });
}

pub fn CString.from_str(s: str) -> Result(CString, NulErr) {
    var i: usize = 0;
    while i < s.len {
        if s[i] == 0 {
            return Err(NulErr { at: i });
        }
        i = i + 1;
    }
    var v: vec.Vec(u8) = vec.Vec.with_capacity(s.len + 1);
    i = 0;
    while i < s.len {
        v.push(s[i]);
        i = i + 1;
    }
    v.push(0);
    return Ok(CString { buf: v });
}

pub fn CString.len(self: &CString) -> usize {
    if self.buf.len() == 0 { return 0; }
    return self.buf.len() - 1;
}

pub fn CString.as_ptr(a: lifetime, self: ref(a, CString)) -> ptr const c_char {
    unsafe {
        return (self.buf.get_ref(0) as ptr const u8) as ptr const c_char;
    }
}

pub fn CString.as_bytes_with_nul(a: lifetime, self: ref(a, CString)) -> slice(a, u8) {
    unsafe {
        const p: ptr const u8 = (self.buf.get_ref(0) as ptr const u8);
        return sc_slice_from_raw_u8(p, self.buf.len());
    }
}

pub fn CString.as_bytes(a: lifetime, self: ref(a, CString)) -> slice(a, u8) {
    const all: slice(a, u8) = self.as_bytes_with_nul();
    if all.len == 0 { return all; }
    return all[0..all.len - 1];
}

pub fn CString.as_str(a: lifetime, self: ref(a, CString)) -> str(a) {
    return str.from_bytes(self.as_bytes());
}

pub fn CString.as_utf8(a: lifetime, self: ref(a, CString)) -> Result(str(a), utf8.Utf8Err) {
    return utf8.validate(self.as_bytes());
}

pub fn CString.into_string(self: CString) -> String {
    const CString { buf } = self;
    var v: vec.Vec(u8) = buf;
    if v.len() > 0 { v.truncate(v.len() - 1); }
    return String.from_vec(v);
}

pub fn String.to_cstring(self: &String) -> Result(CString, NulErr) {
    return CString.from_bytes(self.as_bytes());
}

pub unsafe fn CStr.from_ptr(a: lifetime, p: ptr const c_char) -> CStr(a) {
    unsafe {
        const n: usize = strlen(p);
        const b: slice(a, u8) = sc_slice_from_raw_u8(p as ptr const u8, n + 1);
        return CStr { bytes: b };
    }
}

pub fn CStr.from_bytes_with_nul(a: lifetime, b: slice(a, u8)) -> Result(CStr(a), NulErr) {
    if b.len == 0 || b[b.len - 1] != 0 {
        return Err(NulErr { at: b.len });
    }
    var i: usize = 0;
    while i + 1 < b.len {
        if b[i] == 0 {
            return Err(NulErr { at: i });
        }
        i = i + 1;
    }
    return Ok(CStr { bytes: b });
}

pub fn CStr(a: lifetime).len(self: CStr(a)) -> usize {
    if self.bytes.len == 0 { return 0; }
    return self.bytes.len - 1;
}

pub fn CStr(a: lifetime).as_ptr(self: CStr(a)) -> ptr const c_char {
    unsafe { return (raw_ptr(self.bytes) as ptr const c_char); }
}

pub fn CStr(a: lifetime).as_bytes(self: CStr(a)) -> slice(a, u8) {
    if self.bytes.len == 0 { return self.bytes; }
    return self.bytes[0..self.bytes.len - 1];
}

pub fn CStr(a: lifetime).as_bytes_with_nul(self: CStr(a)) -> slice(a, u8) {
    return self.bytes;
}

pub fn CStr(a: lifetime).as_str(self: CStr(a)) -> str(a) {
    return str.from_bytes(self.as_bytes());
}

pub fn CStr(a: lifetime).as_utf8(self: CStr(a)) -> Result(str(a), utf8.Utf8Err) {
    return utf8.validate(self.as_bytes());
}

// ---- str slice helpers ----

pub fn equal(a: str, b: str) -> bool {
    if a.len != b.len { return false; }
    var i: usize = 0;
    while i < a.len {
        if a[i] != b[i] { return false; }
        i = i + 1;
    }
    return true;
}

pub fn compare(a: str, b: str) -> i32 {
    var n: usize = a.len;
    if b.len < n { n = b.len; }
    var i: usize = 0;
    while i < n {
        if a[i] < b[i] { return -1; }
        if a[i] > b[i] { return 1; }
        i = i + 1;
    }
    if a.len < b.len { return -1; }
    if a.len > b.len { return 1; }
    return 0;
}

pub fn starts_with(s: str, prefix: str) -> bool {
    if prefix.len > s.len { return false; }
    return equal(s[0..prefix.len], prefix);
}

pub fn ends_with(s: str, suffix: str) -> bool {
    if suffix.len > s.len { return false; }
    return equal(s[s.len - suffix.len..s.len], suffix);
}

pub fn find_byte(s: str, b: u8) -> Option(usize) {
    var i: usize = 0;
    while i < s.len {
        if s[i] == b { return Some(i); }
        i = i + 1;
    }
    return None;
}

pub fn find(s: str, needle: str) -> Option(usize) {
    if needle.len == 0 { return Some(0); }
    if needle.len > s.len { return None; }
    const lim: usize = s.len - needle.len;
    var i: usize = 0;
    while i <= lim {
        if equal(s[i..i + needle.len], needle) { return Some(i); }
        i = i + 1;
    }
    return None;
}

pub fn rfind(s: str, needle: str) -> Option(usize) {
    if needle.len == 0 { return Some(s.len); }
    if needle.len > s.len { return None; }
    var i: usize = s.len - needle.len + 1;
    while i > 0 {
        i = i - 1;
        if equal(s[i..i + needle.len], needle) { return Some(i); }
    }
    return None;
}

pub fn contains(s: str, needle: str) -> bool {
    match find(s, needle) {
        Some(_) => { return true; }
        None => { return false; }
    }
}

pub fn strip_prefix(a: lifetime, s: str(a), prefix: str) -> Option(str(a)) {
    if !starts_with(s, prefix) { return None; }
    return Some(s[prefix.len..s.len]);
}

pub fn strip_suffix(a: lifetime, s: str(a), suffix: str) -> Option(str(a)) {
    if !ends_with(s, suffix) { return None; }
    return Some(s[0..s.len - suffix.len]);
}

fn is_ascii_ws(b: u8) -> bool {
    return b == 32 || b == 9 || b == 10 || b == 13;
}

pub fn trim_ascii_start(a: lifetime, s: str(a)) -> str(a) {
    var i: usize = 0;
    while i < s.len && is_ascii_ws(s[i]) { i = i + 1; }
    return s[i..s.len];
}

pub fn trim_ascii_end(a: lifetime, s: str(a)) -> str(a) {
    var n: usize = s.len;
    while n > 0 && is_ascii_ws(s[n - 1]) { n = n - 1; }
    return s[0..n];
}

pub fn trim_ascii(a: lifetime, s: str(a)) -> str(a) {
    return trim_ascii_end(trim_ascii_start(s));
}
