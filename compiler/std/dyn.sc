// ============================================================================
// STATUS: RUNTIME-TESTED — verified with `safec check` and `compiler/tests/stdlib/`.
// (compiler/tests/stdlib/ok_std_dyn.sh).  Dyn is a Copy 16-byte tagged handle
// over the libsafec sc_dyn ABI; GC-backed containers need --gc-binding.
//
// Spec:         spec/lib/dyn.md, spec/dyn.md
// Bindings:     GC binding (`sc_dyn_*`, `sc_gc_*`; default boehm)
//
// REVISIT-M7-RULES:
//   - Per spec/rules.md §C.5: Dyn is GC-carrying & interior-mutable
//     (RefCell-backed DynList / DynMap) and is excluded from `by proof`.
//   - Note spec/proposals/dynamic-dialect-unification.md (Q196 str(static)
//     spill to DynStr above 2^32-1).
// ============================================================================

use error = include(std/error.sc);

extern "C" {
    fn sc_dyn_null() -> Dyn;
    fn sc_dyn_bool(b: c_int) -> Dyn;
    fn sc_dyn_from_int(v: i64) -> Dyn;
    fn sc_dyn_from_float(v: f64) -> Dyn;
    fn sc_dyn_float_text(p: ptr const u8, len: usize) -> Dyn;
    fn sc_dyn_str_static(p: ptr const u8, len: usize) -> Dyn;
    fn sc_dyn_str_copy(p: ptr const u8, len: usize) -> Dyn;
    fn sc_dyn_list_new() -> Dyn;
    fn sc_dyn_map_new() -> Dyn;
    fn sc_dyn_fn_new_raw(f: ([]Dyn) -> Dyn) -> Dyn;
    fn sc_dyn_host_new_vt(p: ptr void, vt: ptr const void) -> Dyn;
    fn sc_dyn_host_parts(d: Dyn, out_vt: ptr ptr const void) -> ptr void;

    fn sc_dyn_call(d: Dyn, args: ptr const Dyn, nargs: usize) -> Dyn;
    fn sc_dyn_truthy(d: Dyn) -> c_int;
    fn sc_dyn_as_bool(d: Dyn) -> c_int;
    fn sc_dyn_as_int(d: Dyn) -> i64;
    fn sc_dyn_as_float(d: Dyn) -> f64;
    fn sc_dyn_to_f64(d: Dyn) -> f64;
    fn sc_dyn_as_str(d: Dyn, out_len: ptr usize) -> ptr const u8;
    fn sc_dyn_as_list(d: Dyn) -> ptr void;
    fn sc_dyn_as_map(d: Dyn) -> ptr void;
    fn sc_dyn_as_host(d: Dyn, out_type: ptr ptr const u8) -> ptr void;

    fn sc_dyn_try_bool(d: Dyn, out: ptr c_int) -> c_int;
    fn sc_dyn_try_int(d: Dyn, out: ptr i64) -> c_int;
    fn sc_dyn_try_float(d: Dyn, out: ptr f64) -> c_int;
    fn sc_dyn_try_f64(d: Dyn, out: ptr f64) -> c_int;
    fn sc_dyn_try_str(d: Dyn, out_p: ptr ptr const u8, out_len: ptr usize) -> c_int;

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
    fn sc_dyn_map_entry_at(p: ptr void, idx: usize, out_k: ptr ptr u8,
                           out_klen: ptr usize, out_v: ptr Dyn) -> void;

    fn sc_dyn_deep_eq(a: Dyn, b: Dyn) -> c_int;
    fn sc_dyn_lt(a: Dyn, b: Dyn) -> c_int;
    fn sc_dyn_le(a: Dyn, b: Dyn) -> c_int;
    fn sc_dyn_add(a: Dyn, b: Dyn) -> Dyn;
    fn sc_dyn_sub(a: Dyn, b: Dyn) -> Dyn;
    fn sc_dyn_mul(a: Dyn, b: Dyn) -> Dyn;
    fn sc_dyn_div(a: Dyn, b: Dyn) -> Dyn;
    fn sc_dyn_rem(a: Dyn, b: Dyn) -> Dyn;
    fn sc_dyn_neg(a: Dyn) -> Dyn;
    fn sc_slice_from_raw_u8(p: ptr const u8, len: usize) -> []u8;
}

pub enum DynTag { Null, Bool, Int, Float, Str, List, Map, Fn, Host }

// The C layout of sc_dyn: tag (u32), aux (u32), payload (union word).
pub struct Dyn {
    tag_v: u32,
    aux: u32,
    payload: u64,
}

pub struct DynList { p: ptr void }
pub struct DynMap  { p: ptr void }
pub struct DynFn   { p: ptr void }
pub struct HostObj { p: ptr void }
pub struct DynStr  { p: ptr const u8, n: usize }

pub struct HostVtable {
    pub invoke: (ptr void, str, []Dyn) -> Dyn,
    pub finalize: (ptr void) -> void,
}

pub struct DynIter {
    src: Dyn,
    keys: Dyn,
    idx: usize,
}

pragma(non_exhaustive)
pub enum DynErrKind { WrongTag, MissingField, OutOfRange, UnknownVariant }

pub struct DynErr {
    pub kind: DynErrKind,
    pub field: str(static),
}

pub fn DynErr.message(self: &DynErr) -> str(static) {
    match self.kind {
        DynErrKind.WrongTag       => { return "wrong Dyn tag"; }
        DynErrKind.MissingField   => { return "missing field"; }
        DynErrKind.OutOfRange     => { return "integer out of range"; }
        DynErrKind.UnknownVariant => { return "unknown variant"; }
    }
}

satisfy error.Error(DynErr) {
    const message = DynErr.message;
}

fn bytes_as_str(p: ptr const u8, n: usize) -> str(static) {
    unsafe {
        const sl: []u8 = sc_slice_from_raw_u8(p, n);
        return str.from_bytes(sl);
    }
}

// ---- Conversion requirements (spec/lib/dyn.md §4) ----

pub requirement IntoDyn(T: type) {
    fn into_dyn(x: T) -> Dyn;
}

pub requirement FromDyn(T: type) {
    fn from_dyn(d: Dyn) -> Result(T, DynErr);
}

// ---- Construction ----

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
    unsafe { return sc_dyn_str_copy(raw_ptr(s) as ptr const u8, s.len); }
}

pub fn Dyn.float_text(text: str) -> Dyn {
    unsafe { return sc_dyn_float_text(raw_ptr(text) as ptr const u8, text.len); }
}

pub fn Dyn.from(T: type, x: T) -> Dyn where IntoDyn(T) {
    return T.into_dyn(x);
}

pub fn Dyn.list() -> Dyn {
    unsafe { return sc_dyn_list_new(); }
}

pub fn Dyn.map() -> Dyn {
    unsafe { return sc_dyn_map_new(); }
}

pub fn Dyn.from_fn(f: ([]Dyn) -> Dyn) -> Dyn {
    unsafe { return sc_dyn_fn_new_raw(f); }
}

extern "C" {
    fn sc_dyn_fn_new_closure(c: gc(([]Dyn) -> Dyn)) -> Dyn;
}

pub fn Dyn.from_closure(f: gc(([]Dyn) -> Dyn)) -> Dyn {
    unsafe { return sc_dyn_fn_new_closure(f); }
}

pub unsafe fn Dyn.host(p: ptr void, vt: ptr const HostVtable) -> Dyn {
    unsafe { return sc_dyn_host_new_vt(p, vt as ptr const void); }
}

// ---- Inspection and extraction ----

pub fn Dyn.tag(self: Dyn) -> DynTag {
    if self.tag_v == 0 { return DynTag.Null; }
    if self.tag_v == 1 { return DynTag.Bool; }
    if self.tag_v == 2 { return DynTag.Int; }
    if self.tag_v == 3 { return DynTag.Float; }
    if self.tag_v == 4 { return DynTag.Str; }
    if self.tag_v == 5 { return DynTag.List; }
    if self.tag_v == 6 { return DynTag.Map; }
    if self.tag_v == 7 { return DynTag.Fn; }
    return DynTag.Host;
}

pub fn Dyn.is_null(self: Dyn) -> bool { return self.tag_v == 0; }
pub fn Dyn.is_bool(self: Dyn) -> bool { return self.tag_v == 1; }
pub fn Dyn.is_i64(self: Dyn)  -> bool { return self.tag_v == 2; }
pub fn Dyn.is_f64(self: Dyn)  -> bool { return self.tag_v == 3; }
pub fn Dyn.is_str(self: Dyn)  -> bool { return self.tag_v == 4; }
pub fn Dyn.is_list(self: Dyn) -> bool { return self.tag_v == 5; }
pub fn Dyn.is_map(self: Dyn)  -> bool { return self.tag_v == 6; }
pub fn Dyn.is_fn(self: Dyn)   -> bool { return self.tag_v == 7; }
pub fn Dyn.is_host(self: Dyn) -> bool { return self.tag_v == 8; }

pub fn Dyn.as_bool(self: Dyn) -> bool {
    unsafe { return sc_dyn_as_bool(self) != 0; }
}

pub fn Dyn.as_i64(self: Dyn) -> i64 {
    unsafe { return sc_dyn_as_int(self); }
}

pub fn Dyn.as_f64(self: Dyn) -> f64 {
    unsafe { return sc_dyn_as_float(self); }
}

pub fn Dyn.as_str(a: lifetime, self: ref(a, Dyn)) -> str(a) {
    if self.tag_v != 4 { trap("dyn.as_str: expected Str"); }
    var n: usize = 0;
    var p: ptr const u8 = null;
    const d: Dyn = *self;
    unsafe { p = sc_dyn_as_str(d, ^n as ptr usize); }
    return bytes_as_str(p, n);
}

pub fn Dyn.try_as_bool(self: Dyn) -> Option(bool) {
    var out: c_int = 0;
    unsafe {
        if sc_dyn_try_bool(self, ^out as ptr c_int) != 0 {
            return Some(out != 0);
        }
    }
    return None;
}

pub fn Dyn.try_as_i64(self: Dyn) -> Option(i64) {
    var out: i64 = 0;
    unsafe {
        if sc_dyn_try_int(self, ^out as ptr i64) != 0 {
            return Some(out);
        }
    }
    return None;
}

pub fn Dyn.try_as_f64(self: Dyn) -> Option(f64) {
    var out: f64 = 0.0;
    unsafe {
        if sc_dyn_try_float(self, ^out as ptr f64) != 0 {
            return Some(out);
        }
    }
    return None;
}

pub fn Dyn.try_as_str(a: lifetime, self: ref(a, Dyn)) -> Option(str(a)) {
    if self.tag_v != 4 { return None; }
    var p: ptr const u8 = null;
    var n: usize = 0;
    const d: Dyn = *self;
    unsafe {
        if sc_dyn_try_str(d, ^p as ptr ptr const u8, ^n as ptr usize) == 0 {
            return None;
        }
    }
    return Some(bytes_as_str(p, n));
}

pub fn Dyn.to_f64(self: Dyn) -> f64 {
    unsafe { return sc_dyn_to_f64(self); }
}

pub fn Dyn.try_to_f64(self: Dyn) -> Option(f64) {
    var out: f64 = 0.0;
    unsafe {
        if sc_dyn_try_f64(self, ^out as ptr f64) != 0 {
            return Some(out);
        }
    }
    return None;
}

fn dyn_list_ptr(d: Dyn) -> ptr void {
    unsafe { return sc_dyn_as_list(d); }
}

fn dyn_list_len_fn(p: ptr void) -> usize {
    unsafe { return sc_dyn_list_len(p); }
}

fn dyn_list_get_fn(p: ptr void, idx: usize) -> Dyn {
    unsafe { return sc_dyn_list_get(p, idx); }
}

fn dyn_map_len_fn(p: ptr void) -> usize {
    unsafe { return sc_dyn_map_len(p); }
}

fn dyn_map_ptr(d: Dyn) -> ptr void {
    unsafe { return sc_dyn_as_map(d); }
}

fn dyn_str_bytes(d: Dyn) -> (ptr const u8, usize) {
    if d.tag_v != 4 {
        trap("dyn: expected Str");
    }
    var n: usize = 0;
    var p: ptr const u8 = null;
    unsafe { p = sc_dyn_as_str(d, ^n as ptr usize); }
    return (p, n);
}

// ---- Container operations (spec/lib/dyn.md §6.3) ----

pub fn Dyn.len(self: Dyn) -> usize {
    if self.tag_v == 5 {
        return dyn_list_len_fn(dyn_list_ptr(self));
    }
    if self.tag_v == 6 {
        return dyn_map_len_fn(dyn_map_ptr(self));
    }
    if self.tag_v == 4 {
        const pair: (ptr const u8, usize) = dyn_str_bytes(self);
        return pair.1;
    }
    trap("dyn.len: tag is not List, Map or Str");
    return 0;
}

pub fn Dyn.push(self: Dyn, v: Dyn) -> void {
    const p: ptr void = dyn_list_ptr(self);
    unsafe { sc_dyn_list_push(p, v); }
}

pub fn Dyn.pop(self: Dyn) -> Option(Dyn) {
    const p: ptr void = dyn_list_ptr(self);
    if dyn_list_len_fn(p) == 0 {
        return None;
    }
    unsafe { return Some(sc_dyn_list_pop(p)); }
}

pub fn Dyn.insert_at(self: Dyn, i: usize, v: Dyn) -> void {
    const p: ptr void = dyn_list_ptr(self);
    unsafe { sc_dyn_list_insert_at(p, i, v); }
}

pub fn Dyn.remove(self: Dyn, key: Dyn) -> Option(Dyn) {
    if self.tag_v == 5 {
        const p: ptr void = dyn_list_ptr(self);
        match key.try_as_i64() {
            Some(k) => {
                if k < 0 {
                    return None;
                }
                const idx: usize = k as usize;
                if idx >= dyn_list_len_fn(p) {
                    return None;
                }
                unsafe { return Some(sc_dyn_list_remove(p, idx)); }
            }
            None => { return None; }
        }
    }
    if self.tag_v == 6 {
        if key.tag_v != 4 {
            return None;
        }
        const p: ptr void = dyn_map_ptr(self);
        const pair: (ptr const u8, usize) = dyn_str_bytes(key);
        var out: Dyn = Dyn.nil();
        unsafe {
            if sc_dyn_map_remove(p, pair.0, pair.1, ^out as ptr Dyn) != 0 {
                return Some(out);
            }
        }
        return None;
    }
    trap("dyn.remove: tag is not List or Map");
    return None;
}

pub fn Dyn.keys(self: Dyn) -> Dyn {
    const p: ptr void = dyn_map_ptr(self);
    unsafe { return sc_dyn_map_keys(p); }
}

pub fn Dyn.at(self: Dyn, key: Dyn) -> Option(Dyn) {
    if self.tag_v == 5 {
        const p: ptr void = dyn_list_ptr(self);
        match key.try_as_i64() {
            Some(k) => {
                if k < 0 {
                    return None;
                }
                var out: Dyn = Dyn.nil();
                unsafe {
                    if sc_dyn_list_at(p, k as usize, ^out as ptr Dyn) != 0 {
                        return Some(out);
                    }
                }
                return None;
            }
            None => { return None; }
        }
    }
    if self.tag_v == 6 {
        if key.tag_v != 4 {
            return None;
        }
        const p: ptr void = dyn_map_ptr(self);
        const pair: (ptr const u8, usize) = dyn_str_bytes(key);
        var out: Dyn = Dyn.nil();
        unsafe {
            if sc_dyn_map_at(p, pair.0, pair.1, ^out as ptr Dyn) != 0 {
                return Some(out);
            }
        }
        return None;
    }
    return None;
}

pub fn Dyn.deep_copy(self: Dyn) -> Dyn {
    return dyn_deep_copy_at(self, 0);
}

fn dyn_deep_copy_at(d: Dyn, depth: usize) -> Dyn {
    if depth > 1024 {
        trap("dyn.deep_copy: cyclic structure");
    }
    if d.tag_v == 5 {
        const old: ptr void = dyn_list_ptr(d);
        const out: Dyn = Dyn.list();
        const np: ptr void = dyn_list_ptr(out);
        const n: usize = dyn_list_len_fn(old);
        var i: usize = 0;
        while i < n {
            const v: Dyn = dyn_list_get_fn(old, i);
            unsafe { sc_dyn_list_push(np, dyn_deep_copy_at(v, depth + 1)); }
            i = i + 1;
        }
        return out;
    }
    if d.tag_v == 6 {
        const old: ptr void = dyn_map_ptr(d);
        const out: Dyn = Dyn.map();
        const np: ptr void = dyn_map_ptr(out);
        const n: usize = dyn_map_len_fn(old);
        var i: usize = 0;
        while i < n {
            var kp: ptr u8 = null;
            var kn: usize = 0;
            var v: Dyn = Dyn.nil();
            unsafe {
                sc_dyn_map_entry_at(old, i, ^kp as ptr ptr u8, ^kn as ptr usize, ^v as ptr Dyn);
                sc_dyn_map_set_str(np, kp as ptr const u8, kn, dyn_deep_copy_at(v, depth + 1));
            }
            i = i + 1;
        }
        return out;
    }
    return d;
}

// ---- Indexing (spec/lib/dyn.md §6.4) ----

pub fn Dyn.has(self: ref(Dyn), key: Dyn) -> bool {
    const d: Dyn = *self;
    if d.tag_v == 5 {
        match key.try_as_i64() {
            Some(k) => {
                if k < 0 { return false; }
                return (k as usize) < dyn_list_len_fn(dyn_list_ptr(d));
            }
            None => { return false; }
        }
    }
    if d.tag_v == 6 {
        if key.tag_v != 4 { return false; }
        const p: ptr void = dyn_map_ptr(d);
        const pair: (ptr const u8, usize) = dyn_str_bytes(key);
        unsafe { return sc_dyn_map_has(p, pair.0, pair.1) != 0; }
    }
    return false;
}

pub fn Dyn.get(self: ref(Dyn), key: Dyn) -> Dyn {
    const d: Dyn = *self;
    if d.tag_v == 5 {
        match key.try_as_i64() {
            Some(k) => {
                if k < 0 {
                    trap("dyn.get: list index out of range");
                }
                return dyn_list_get_fn(dyn_list_ptr(d), k as usize);
            }
            None => {
                trap("dyn.get: list key must be Int");
            }
        }
    }
    if d.tag_v == 6 {
        const p: ptr void = dyn_map_ptr(d);
        const pair: (ptr const u8, usize) = dyn_str_bytes(key);
        unsafe { return sc_dyn_map_get(p, pair.0, pair.1); }
    }
    trap("dyn.get: tag is not List or Map");
    return Dyn.nil();
}

pub fn Dyn.set(self: mut(Dyn), key: Dyn, value: Dyn) -> void {
    const d: Dyn = *self;
    if d.tag_v == 5 {
        const p: ptr void = dyn_list_ptr(d);
        match key.try_as_i64() {
            Some(k) => {
                if k < 0 {
                    trap("dyn.set: list index out of range");
                }
                unsafe { sc_dyn_list_set(p, k as usize, value); }
                return;
            }
            None => {
                trap("dyn.set: list key must be Int");
            }
        }
    }
    if d.tag_v == 6 {
        const p: ptr void = dyn_map_ptr(d);
        unsafe { sc_dyn_map_set(p, key, value); }
        return;
    }
    trap("dyn.set: tag is not List or Map");
}

// ---- Equality and copying ----

pub fn Dyn.deep_eq(self: Dyn, other: Dyn) -> bool {
    return dyn_eq(self, other);
}

// ---- Iteration (spec/lib/dyn.md §6.6) ----

pub fn Dyn.iter(self: Dyn) -> DynIter {
    if self.tag_v == 5 {
        return DynIter { src: self, keys: Dyn.nil(), idx: 0 };
    }
    if self.tag_v == 6 {
        const ks: Dyn = self.keys();
        return DynIter { src: self, keys: ks, idx: 0 };
    }
    if self.tag_v == 4 {
        return DynIter { src: self, keys: Dyn.nil(), idx: 0 };
    }
    trap("dyn.iter: tag is not List, Map or Str");
    return DynIter { src: Dyn.nil(), keys: Dyn.nil(), idx: 0 };
}

pub fn DynIter.next(self: mut(DynIter)) -> Option(Dyn) {
    if self.src.tag_v == 5 {
        const p: ptr void = dyn_list_ptr(self.src);
        const n: usize = dyn_list_len_fn(p);
        if self.idx >= n {
            return None;
        }
        const v: Dyn = dyn_list_get_fn(p, self.idx);
        self.idx = self.idx + 1;
        return Some(v);
    }
    if self.src.tag_v == 6 {
        const kp: ptr void = dyn_list_ptr(self.keys);
        const n: usize = dyn_list_len_fn(kp);
        if self.idx >= n {
            return None;
        }
        const k: Dyn = dyn_list_get_fn(kp, self.idx);
        self.idx = self.idx + 1;
        return Some(k);
    }
    if self.src.tag_v == 4 {
        const pair: (ptr const u8, usize) = dyn_str_bytes(self.src);
        if self.idx >= pair.1 {
            return None;
        }
        const s: str = bytes_as_str(pair.0, pair.1);
        const b: u8 = s[self.idx];
        self.idx = self.idx + 1;
        return Some(Dyn.from_i64(b as i64));
    }
    trap("dyn.iter.next: tag is not List, Map or Str");
    return None;
}

// ---- Calls and host objects (spec/lib/dyn.md §6.7) ----

pub fn Dyn.call(self: Dyn, args: []Dyn) -> Dyn {
    if self.tag_v != 7 {
        trap("dyn.call: expected Fn");
    }
    const ap: ptr const Dyn = raw_ptr(args) as ptr const Dyn;
    unsafe { return sc_dyn_call(self, ap, args.len); }
}

pub fn Dyn.invoke(self: Dyn, name: str, args: []Dyn) -> Dyn {
    if self.tag_v == 8 {
        var vtp: ptr const void = null;
        var p: ptr void = null;
        unsafe { p = sc_dyn_host_parts(self, ^vtp as ptr ptr const void); }
        if vtp == null {
            trap("dyn.invoke: host object has no vtable");
        }
        unsafe {
            const vt: ptr const HostVtable = vtp as ptr const HostVtable;
            return (*vt).invoke(p, name, args);
        }
    }
    if name == "len" {
        return Dyn.from_i64(self.len() as i64);
    }
    if name == "keys" {
        return self.keys();
    }
    if name == "push" {
        if args.len != 1 { trap("dyn.invoke: push expects 1 argument"); }
        self.push(args[0]);
        return Dyn.nil();
    }
    if name == "pop" {
        match self.pop() {
            Some(v) => { return v; }
            None => { return Dyn.nil(); }
        }
    }
    if name == "insert_at" {
        if args.len != 2 { trap("dyn.invoke: insert_at expects 2 arguments"); }
        match args[0].try_as_i64() {
            Some(k) => {
                if k < 0 { trap("dyn.invoke: negative list index"); }
                self.insert_at(k as usize, args[1]);
            }
            None => { trap("dyn.invoke: insert_at index must be Int"); }
        }
        return Dyn.nil();
    }
    if name == "remove" {
        if args.len != 1 { trap("dyn.invoke: remove expects 1 argument"); }
        match self.remove(args[0]) {
            Some(v) => { return v; }
            None => { return Dyn.nil(); }
        }
    }
    if name == "at" {
        if args.len != 1 { trap("dyn.invoke: at expects 1 argument"); }
        match self.at(args[0]) {
            Some(v) => { return v; }
            None => { return Dyn.nil(); }
        }
    }
    if name == "deep_copy" {
        return self.deep_copy();
    }
    trap("dyn.invoke: no method");
    return Dyn.nil();
}

// ---- Dynamic-file helpers (spec/lib/dyn.md §6.8) ----

pub fn dyn_add(a: Dyn, b: Dyn) -> Dyn { unsafe { return sc_dyn_add(a, b); } }
pub fn dyn_sub(a: Dyn, b: Dyn) -> Dyn { unsafe { return sc_dyn_sub(a, b); } }
pub fn dyn_mul(a: Dyn, b: Dyn) -> Dyn { unsafe { return sc_dyn_mul(a, b); } }
pub fn dyn_div(a: Dyn, b: Dyn) -> Dyn { unsafe { return sc_dyn_div(a, b); } }
pub fn dyn_rem(a: Dyn, b: Dyn) -> Dyn { unsafe { return sc_dyn_rem(a, b); } }
pub fn dyn_neg(a: Dyn) -> Dyn { unsafe { return sc_dyn_neg(a); } }

pub fn dyn_eq(a: Dyn, b: Dyn) -> bool {
    unsafe { return sc_dyn_deep_eq(a, b) != 0; }
}

pub fn dyn_lt(a: Dyn, b: Dyn) -> bool {
    unsafe { return sc_dyn_lt(a, b) != 0; }
}

pub fn dyn_le(a: Dyn, b: Dyn) -> bool {
    unsafe { return sc_dyn_le(a, b) != 0; }
}

pub fn dyn_truthy(d: Dyn) -> bool {
    unsafe { return sc_dyn_truthy(d) != 0; }
}

pub fn dyn_invoke(d: Dyn, name: str, args: []Dyn) -> Dyn {
    return d.invoke(name, args);
}

pub fn dyn_get_prop(d: Dyn, name: str) -> Dyn {
    if name == "len" {
        return Dyn.from_i64(d.len() as i64);
    }
    trap("dyn.get_prop: no property");
    return Dyn.nil();
}

// ---- IntoDyn / FromDyn satisfactions ----

pub fn bool_into_dyn(x: bool) -> Dyn { return Dyn.from_bool(x); }
pub fn i64_into_dyn(x: i64) -> Dyn { return Dyn.from_i64(x); }
pub fn f64_into_dyn(x: f64) -> Dyn { return Dyn.from_f64(x); }
pub fn str_into_dyn(x: str(static)) -> Dyn {
    unsafe { return sc_dyn_str_static(raw_ptr(x) as ptr const u8, x.len); }
}
pub fn dynlist_into_dyn(x: DynList) -> Dyn { return x.to_dyn(); }
pub fn dynmap_into_dyn(x: DynMap) -> Dyn { return x.to_dyn(); }

satisfy IntoDyn(bool) { const into_dyn = bool_into_dyn; }
satisfy IntoDyn(i64) { const into_dyn = i64_into_dyn; }
satisfy IntoDyn(f64) { const into_dyn = f64_into_dyn; }
satisfy IntoDyn(str(static)) { const into_dyn = str_into_dyn; }
satisfy IntoDyn(DynList) { const into_dyn = dynlist_into_dyn; }
satisfy IntoDyn(DynMap) { const into_dyn = dynmap_into_dyn; }

pub fn bool_from_dyn(d: Dyn) -> Result(bool, DynErr) {
    match d.try_as_bool() {
        Some(v) => { return Ok(v); }
        None => { return Err(DynErr { kind: DynErrKind.WrongTag, field: "bool" }); }
    }
}

pub fn i64_from_dyn(d: Dyn) -> Result(i64, DynErr) {
    match d.try_as_i64() {
        Some(v) => { return Ok(v); }
        None => { return Err(DynErr { kind: DynErrKind.WrongTag, field: "i64" }); }
    }
}

pub fn u64_from_dyn(d: Dyn) -> Result(u64, DynErr) {
    match d.try_as_i64() {
        Some(v) => {
            if v < 0 {
                return Err(DynErr { kind: DynErrKind.OutOfRange, field: "u64" });
            }
            return Ok(v as u64);
        }
        None => { return Err(DynErr { kind: DynErrKind.WrongTag, field: "u64" }); }
    }
}

pub fn f64_from_dyn(d: Dyn) -> Result(f64, DynErr) {
    match d.try_to_f64() {
        Some(v) => { return Ok(v); }
        None => { return Err(DynErr { kind: DynErrKind.WrongTag, field: "f64" }); }
    }
}

satisfy FromDyn(bool) { const from_dyn = bool_from_dyn; }
satisfy FromDyn(i64) { const from_dyn = i64_from_dyn; }
satisfy FromDyn(u64) { const from_dyn = u64_from_dyn; }
satisfy FromDyn(f64) { const from_dyn = f64_from_dyn; }

// ---- Operator and iterator satisfactions ----

pub fn dyn_dyn_equals(a: ref(Dyn), b: ref(Dyn)) -> bool {
    return dyn_eq(*a, *b);
}

pub fn dyn_idx_has(s: ref(Dyn), k: Dyn) -> bool { return Dyn.has(s, k); }
pub fn dyn_idx_get(s: ref(Dyn), k: Dyn) -> Dyn { return Dyn.get(s, k); }
pub fn dyn_idx_set(s: mut(Dyn), k: Dyn, v: Dyn) -> void { Dyn.set(s, k, v); }
pub fn dyn_into_iter(c: Dyn) -> DynIter { return Dyn.iter(c); }
pub fn dyn_iter_next(it: mut(DynIter)) -> Option(Dyn) { return it.next(); }

satisfy PartialEq(Dyn) { const equals = dyn_dyn_equals; }
satisfy Index(Dyn, Dyn, Dyn) {
    const has = dyn_idx_has;
    const get = dyn_idx_get;
}
satisfy IndexSet(Dyn, Dyn, Dyn) { const set = dyn_idx_set; }
satisfy IntoIter(Dyn, DynIter) { const into_iter = dyn_into_iter; }
satisfy Iterator(DynIter, Dyn) { const next = dyn_iter_next; }

// ---- Draft handle API preserved ----

pub fn Dyn.as_list(self: Dyn) -> Result(DynList, DynErr) {
    if self.tag_v != 5 {
        return Err(DynErr { kind: DynErrKind.WrongTag, field: "DynList" });
    }
    return Ok(DynList { p: dyn_list_ptr(self) });
}

pub fn Dyn.as_map(self: Dyn) -> Result(DynMap, DynErr) {
    if self.tag_v != 6 {
        return Err(DynErr { kind: DynErrKind.WrongTag, field: "DynMap" });
    }
    return Ok(DynMap { p: dyn_map_ptr(self) });
}

pub fn DynList.new() -> DynList {
    const d: Dyn = Dyn.list();
    return DynList { p: dyn_list_ptr(d) };
}

pub fn DynList.to_dyn(self: DynList) -> Dyn {
    unsafe {
        return Dyn { tag_v: 5, aux: 0, payload: self.p as usize as u64 };
    }
}

pub fn DynList.len(self: DynList) -> usize {
    unsafe { return sc_dyn_list_len(self.p); }
}

pub fn DynList.push(self: DynList, v: Dyn) -> void {
    unsafe { sc_dyn_list_push(self.p, v); }
}

pub fn DynList.get(self: DynList, idx: usize) -> Result(Dyn, DynErr) {
    var out: Dyn = Dyn.nil();
    unsafe {
        if sc_dyn_list_at(self.p, idx, ^out as ptr Dyn) == 0 {
            return Err(DynErr { kind: DynErrKind.OutOfRange, field: "DynList" });
        }
    }
    return Ok(out);
}

pub fn DynMap.new() -> DynMap {
    const d: Dyn = Dyn.map();
    return DynMap { p: dyn_map_ptr(d) };
}

pub fn DynMap.to_dyn(self: DynMap) -> Dyn {
    unsafe {
        return Dyn { tag_v: 6, aux: 0, payload: self.p as usize as u64 };
    }
}

pub fn DynMap.len(self: DynMap) -> usize {
    unsafe { return sc_dyn_map_len(self.p); }
}

pub fn DynMap.set(self: DynMap, k: str, v: Dyn) -> void {
    unsafe { sc_dyn_map_set_str(self.p, raw_ptr(k) as ptr const u8, k.len, v); }
}

pub fn DynMap.get(self: DynMap, k: str) -> Result(Dyn, DynErr) {
    var out: Dyn = Dyn.nil();
    unsafe {
        if sc_dyn_map_at(self.p, raw_ptr(k) as ptr const u8, k.len, ^out as ptr Dyn) == 0 {
            return Err(DynErr { kind: DynErrKind.MissingField, field: "DynMap" });
        }
    }
    return Ok(out);
}

pub fn DynMap.entry(self: DynMap, idx: usize) -> Option((str(static), Dyn)) {
    if idx >= self.len() { return None; }
    unsafe {
        var kp: ptr u8 = null;
        var kn: usize = 0;
        var out: Dyn = Dyn.nil();
        sc_dyn_map_entry_at(self.p, idx, ^kp as ptr ptr u8, ^kn as ptr usize, ^out as ptr Dyn);
        return Some((bytes_as_str(kp as ptr const u8, kn), out));
    }
}
