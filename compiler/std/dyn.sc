// ============================================================================
// STATUS: EARLY DRAFT — verified with `safec check` only (NOT runtime-tested).
// This module was drafted during the M6 stdlib prototype pass and MUST be
// reviewed, audited against spec/lib/dyn.md & spec/dyn.md, and runtime-tested
// once M7/M8/M10 land.
//
// REVISIT-M7-RULES:
//   - Per spec/rules.md §C.5: Dyn is GC-carrying & interior-mutable
//     (RefCell-backed DynList / DynMap) and is excluded from `by proof`.
//   - Note spec/proposals/dynamic-dialect-unification.md (Q196 str(static)
//     spill to DynStr above 2^32-1).
//   - Dyn intentionally omits IndexMut per spec/dyn.md §2.
// ============================================================================

use error = include(std/error.sc);
use fmt = include(std/fmt.sc);
use rw = include(std/rw.sc);
use text = include(std/str.sc);
use vec = include(std/vec.sc);

extern "C" {
    fn sc_gc_init() -> void;
    fn sc_gc_alloc(n: usize) -> ptr void;

    fn sc_dyn_null() -> Dyn;
    fn sc_dyn_bool(b: c_int) -> Dyn;
    fn sc_dyn_from_int(v: i64) -> Dyn;
    fn sc_dyn_from_float(v: f64) -> Dyn;
    fn sc_dyn_str_static(p: ptr const u8, len: usize) -> Dyn;
    fn sc_dyn_str_copy(p: ptr const u8, len: usize) -> Dyn;
    fn sc_dyn_list_new() -> Dyn;
    fn sc_dyn_map_new() -> Dyn;

    fn sc_dyn_truthy(d: Dyn) -> c_int;
    fn sc_dyn_as_bool(d: Dyn) -> c_int;
    fn sc_dyn_as_int(d: Dyn) -> i64;
    fn sc_dyn_as_float(d: Dyn) -> f64;
    fn sc_dyn_to_f64(d: Dyn) -> f64;
    fn sc_dyn_as_str(d: Dyn, out_len: ptr usize) -> ptr const u8;
    fn sc_dyn_as_list(d: Dyn) -> ptr void;
    fn sc_dyn_as_map(d: Dyn) -> ptr void;

    fn sc_dyn_list_len(p: ptr void) -> usize;
    fn sc_dyn_list_get(p: ptr void, idx: usize) -> Dyn;
    fn sc_dyn_list_at(p: ptr void, idx: usize, out: ptr Dyn) -> c_int;
    fn sc_dyn_list_set(p: ptr void, idx: usize, val: Dyn) -> void;
    fn sc_dyn_list_push(p: ptr void, val: Dyn) -> void;
    fn sc_dyn_list_pop(p: ptr void) -> Dyn;
    fn sc_dyn_list_insert_at(p: ptr void, idx: usize, val: Dyn) -> void;
    fn sc_dyn_list_remove(p: ptr void, idx: usize) -> Dyn;

    fn sc_dyn_map_len(p: ptr void) -> usize;
    fn sc_dyn_map_has(p: ptr void, k: ptr const u8, klen: usize) -> c_int;
    fn sc_dyn_map_get(p: ptr void, k: ptr const u8, klen: usize) -> Dyn;
    fn sc_dyn_map_at(p: ptr void, k: ptr const u8, klen: usize, out: ptr Dyn) -> c_int;
    fn sc_dyn_map_set(p: ptr void, key: Dyn, val: Dyn) -> void;
    fn sc_dyn_map_set_str(p: ptr void, k: ptr const u8, klen: usize, val: Dyn) -> void;
    fn sc_dyn_map_remove(p: ptr void, k: ptr const u8, klen: usize, out: ptr Dyn) -> c_int;
    fn sc_dyn_map_keys(p: ptr void) -> Dyn;
    fn sc_dyn_map_entry_at(p: ptr void, idx: usize,
                           out_k: ptr ptr u8, out_klen: ptr usize,
                           out_v: ptr Dyn) -> void;

    fn sc_dyn_deep_eq(a: Dyn, b: Dyn) -> c_int;

    fn sc_slice_from_raw_u8(p: ptr const u8, len: usize) -> slice(static, u8);
}

// ---- Errors ----

pub enum DynErr {
    TypeMismatch,
    IndexOutOfBounds,
    MissingKey,
    Overflow,
}

pub fn DynErr.message(self: &DynErr) -> str(static) {
    match *self {
        DynErr.TypeMismatch     => { return "dynamic type mismatch"; }
        DynErr.IndexOutOfBounds => { return "dynamic list index out of bounds"; }
        DynErr.MissingKey       => { return "dynamic map key not found"; }
        DynErr.Overflow         => { return "dynamic integer overflow"; }
    }
}

satisfy error.Error(DynErr) {
    const message = DynErr.message;
}

// ---- Dynamic value tags ----

pub const TAG_NULL: u32 = 0;
pub const TAG_BOOL: u32 = 1;
pub const TAG_INT:  u32 = 2;
pub const TAG_FLT:  u32 = 3;
pub const TAG_STR:  u32 = 4;
pub const TAG_LIST: u32 = 5;
pub const TAG_MAP:  u32 = 6;
pub const TAG_FN:   u32 = 7;
pub const TAG_HOST: u32 = 8;

// TODO(M7-RULES): Dyn is GC-carrying (excluded from `by proof` per spec/rules.md §C.5).
pub struct Dyn {
    pub tag: u32,
    pub aux: u32,
    pub payload: u64,
}

pub struct DynList {
    ptr_v: ptr void,
}

pub struct DynMap {
    ptr_v: ptr void,
}

pub struct HostObj {
    pub type_id: u64,
    pub data: ptr void,
}

// ---- Constructors ----

pub fn Dyn.nil() -> Dyn {
    unsafe { return sc_dyn_null(); }
}

pub fn Dyn.from_bool(b: bool) -> Dyn {
    var i: c_int = 0;
    if b { i = 1; }
    unsafe { return sc_dyn_bool(i); }
}

pub fn Dyn.from_i64(n: i64) -> Dyn {
    unsafe { return sc_dyn_from_int(n); }
}

pub fn Dyn.from_f64(x: f64) -> Dyn {
    unsafe { return sc_dyn_from_float(x); }
}

pub fn Dyn.str_copy(s: str) -> Dyn {
    unsafe {
        return sc_dyn_str_copy(raw_ptr(s) as ptr const u8, s.len);
    }
}

pub fn Dyn.list() -> Dyn {
    unsafe { return sc_dyn_list_new(); }
}

pub fn Dyn.map() -> Dyn {
    unsafe { return sc_dyn_map_new(); }
}

// ---- Predicates & accessors ----

pub fn Dyn.is_null(self: Dyn) -> bool { return self.tag == TAG_NULL; }
pub fn Dyn.is_bool(self: Dyn) -> bool { return self.tag == TAG_BOOL; }
pub fn Dyn.is_i64(self: Dyn)  -> bool { return self.tag == TAG_INT; }
pub fn Dyn.is_f64(self: Dyn)  -> bool { return self.tag == TAG_FLT; }
pub fn Dyn.is_str(self: Dyn)  -> bool { return self.tag == TAG_STR; }
pub fn Dyn.is_list(self: Dyn) -> bool { return self.tag == TAG_LIST; }
pub fn Dyn.is_map(self: Dyn)  -> bool { return self.tag == TAG_MAP; }

pub fn Dyn.as_bool(self: Dyn) -> Result(bool, DynErr) {
    if self.tag != TAG_BOOL { return Err(DynErr.TypeMismatch); }
    return Ok(self.aux != 0);
}

pub fn Dyn.as_i64(self: Dyn) -> Result(i64, DynErr) {
    if self.tag != TAG_INT { return Err(DynErr.TypeMismatch); }
    return Ok(self.payload as i64);
}

pub fn Dyn.as_f64(self: Dyn) -> Result(f64, DynErr) {
    if self.tag == TAG_FLT { return Ok(self.payload as f64); }
    if self.tag == TAG_INT { return Ok((self.payload as i64) as f64); }
    return Err(DynErr.TypeMismatch);
}

pub fn Dyn.as_str(self: Dyn) -> Result(str(static), DynErr) {
    if self.tag != TAG_STR { return Err(DynErr.TypeMismatch); }
    var n: usize = 0;
    var p: ptr u8;
    unsafe {
        p = sc_dyn_as_str(self, ^n as ptr usize) as ptr u8;
        const sl: slice(static, u8) = sc_slice_from_raw_u8(p as ptr const u8, n);
        return Ok(str.from_bytes(sl));
    }
}

pub fn Dyn.as_list(self: Dyn) -> Result(DynList, DynErr) {
    if self.tag != TAG_LIST { return Err(DynErr.TypeMismatch); }
    unsafe { return Ok(DynList { ptr_v: sc_dyn_as_list(self) }); }
}

pub fn Dyn.as_map(self: Dyn) -> Result(DynMap, DynErr) {
    if self.tag != TAG_MAP { return Err(DynErr.TypeMismatch); }
    unsafe { return Ok(DynMap { ptr_v: sc_dyn_as_map(self) }); }
}

// ---- DynList methods ----

pub fn DynList.new() -> DynList {
    unsafe {
        const d: Dyn = sc_dyn_list_new();
        return DynList { ptr_v: sc_dyn_as_list(d) };
    }
}

pub fn DynList.to_dyn(self: DynList) -> Dyn {
    unsafe { return Dyn { tag: TAG_LIST, aux: 0, payload: self.ptr_v as usize as u64 }; }
}

pub fn DynList.len(self: DynList) -> usize {
    unsafe { return sc_dyn_list_len(self.ptr_v); }
}

pub fn DynList.push(self: DynList, v: Dyn) -> void {
    unsafe { sc_dyn_list_push(self.ptr_v, v); }
}

pub fn DynList.get(self: DynList, idx: usize) -> Result(Dyn, DynErr) {
    var out: Dyn = Dyn.nil();
    unsafe {
        if sc_dyn_list_at(self.ptr_v, idx, ^out as ptr Dyn) == 0 {
            return Err(DynErr.IndexOutOfBounds);
        }
    }
    return Ok(out);
}

// ---- DynMap methods ----

pub fn DynMap.new() -> DynMap {
    unsafe {
        const d: Dyn = sc_dyn_map_new();
        return DynMap { ptr_v: sc_dyn_as_map(d) };
    }
}

pub fn DynMap.to_dyn(self: DynMap) -> Dyn {
    unsafe { return Dyn { tag: TAG_MAP, aux: 0, payload: self.ptr_v as usize as u64 }; }
}

pub fn DynMap.len(self: DynMap) -> usize {
    unsafe { return sc_dyn_map_len(self.ptr_v); }
}

pub fn DynMap.set(self: DynMap, k: str, v: Dyn) -> void {
    unsafe { sc_dyn_map_set_str(self.ptr_v, raw_ptr(k) as ptr const u8, k.len, v); }
}

pub fn DynMap.get(self: DynMap, k: str) -> Result(Dyn, DynErr) {
    var out: Dyn = Dyn.nil();
    unsafe {
        if sc_dyn_map_at(self.ptr_v, raw_ptr(k) as ptr const u8, k.len, ^out as ptr Dyn) == 0 {
            return Err(DynErr.MissingKey);
        }
    }
    return Ok(out);
}

pub fn DynMap.entry(self: DynMap, idx: usize) -> Option((str(static), Dyn)) {
    if idx >= self.len() { return None; }
    unsafe {
        var kp: ptr u8 = 0 as ptr u8;
        var kn: usize = 0;
        var out: Dyn = Dyn.nil();
        sc_dyn_map_entry_at(self.ptr_v, idx, ^kp as ptr ptr u8, ^kn as ptr usize, ^out as ptr Dyn);
        const sl: slice(static, u8) = sc_slice_from_raw_u8(kp as ptr const u8, kn);
        return Some((str.from_bytes(sl), out));
    }
}

// ---- Conversion requirements ----

pub requirement IntoDyn(T: type) {
    fn into_dyn(self: T) -> Dyn;
}

pub requirement FromDyn(T: type) {
    fn from_dyn(v: Dyn) -> Result(T, DynErr);
}

fn bool_into_dyn(self: bool) -> Dyn { return Dyn.from_bool(self); }
fn bool_from_dyn(v: Dyn) -> Result(bool, DynErr) { return v.as_bool(); }
satisfy IntoDyn(bool) { const into_dyn = bool_into_dyn; }
satisfy FromDyn(bool) { const from_dyn = bool_from_dyn; }

fn i64_into_dyn(self: i64) -> Dyn { return Dyn.from_i64(self); }
fn i64_from_dyn(v: Dyn) -> Result(i64, DynErr) { return v.as_i64(); }
satisfy IntoDyn(i64) { const into_dyn = i64_into_dyn; }
satisfy FromDyn(i64) { const from_dyn = i64_from_dyn; }

fn string_into_dyn(self: text.String) -> Dyn { return Dyn.str_copy(self.as_str()); }
satisfy IntoDyn(text.String) { const into_dyn = string_into_dyn; }

pub fn Dyn.format(a: lifetime, self: &Dyn, f: ^fmt.Formatter(a)) -> Result(void, fmt.FmtErr) {
    if self.tag == TAG_NULL { return f.write_str("null"); }
    if self.tag == TAG_BOOL {
        if self.aux != 0 { return f.write_str("true"); }
        return f.write_str("false");
    }
    if self.tag == TAG_INT {
        const n: i64 = self.payload as i64;
        return fmt.fmt_i64(&n, f);
    }
    if self.tag == TAG_STR {
        match self.as_str() {
            Ok(s) => { return f.write_str(s); }
            Err(_) => { return f.write_str("\"\""); }
        }
    }
    if self.tag == TAG_LIST { return f.write_str("[...]"); }
    if self.tag == TAG_MAP  { return f.write_str("{...}"); }
    return f.write_str("<host>");
}

satisfy fmt.Format(Dyn) {
    const format = Dyn.format;
}
