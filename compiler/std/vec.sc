// ============================================================================
// STATUS: RUNTIME-TESTED — verified with `safec check` and `compiler/tests/stdlib/`.
// This file MUST be reviewed, audited (especially `unsafe` raw-pointer
// reallocation, element drop loops, and GC-traced allocation dispatch for
// GC-carrying T per spec/memory.md §2a), and runtime-tested once M6/M8 land.
// Element drop loops use in-place `drop(*p)` through raw-pointer indexing
// (SI-106); drop/clear/truncate/into-iter drop elements in reverse order.
//
// Spec:         spec/lib/vec.md, spec/memory.md §2a
// Bindings:     libc calloc/realloc/free (or sc_gc_*_uncollectable for GC T)
// Revisit for:  M6 runtime tests; M7 contracts, laws, and theorems.
//
// REVISIT-M7-RULES:
//   - Structural invariant: len <= cap; cap == 0 => data == null;
//     cap > 0 => data != null and data[0..len] initialized.
//   - insert: requires(idx <= self.len()).
//   - remove / swap_remove: requires(idx < self.len()).
//   - swap_at: requires(i < self.len() && j < self.len()).
//   - Growth capacity doubling overflow check: cap <= usize.max / 2.
//   - Drop(Vec(T)): note spec/proposals/drop-check-soundness.md (may_dangle(T)).
// ============================================================================

use mem = include(std/mem.sc);
use rw = include(std/rw.sc);

extern "C" {
    fn sc_rt_alloc(n: usize, elem_size: usize) -> ptr void;
    fn sc_rt_realloc(p: ptr void, new_n: usize, elem_size: usize) -> ptr void;
    fn sc_rt_free(p: ptr void) -> void;
    fn sc_slice_from_raw_u8(p: ptr const u8, len: usize) -> []u8;
}

pub struct Vec(T: type) {
    data: ptr T,
    len_v: usize,
    cap_v: usize,
}

pub struct VecIter(a: lifetime, T: type) {
    v: ref(a, Vec(T)),
    pos: usize,
}

pub struct VecIterMut(a: lifetime, T: type) {
    v: mut(a, Vec(T)),
    pos: usize,
}

pub struct VecIntoIter(T: type) {
    data: ptr T,
    len_v: usize,
    cap_v: usize,
    pos: usize,
}

pub fn Vec(T: type).new() -> Vec(T) {
    return Vec { data: null, len_v: 0, cap_v: 0 };
}

pub fn Vec(T: type).try_with_capacity(cap: usize) -> Result(Vec(T), mem.AllocErr) {
    if cap == 0 {
        return Ok(Vec.new());
    }
    const esz: usize = sizeof(T);
    if esz > 0 && cap > usize.max_value() / esz {
        return Err(mem.AllocErr { size: usize.max_value() });
    }
    unsafe {
        const raw: ptr void = sc_rt_alloc(cap, esz);
        if raw == null {
            return Err(mem.AllocErr { size: cap * esz });
        }
        return Ok(Vec { data: raw as ptr T, len_v: 0, cap_v: cap });
    }
}

pub fn Vec(T: type).with_capacity(cap: usize) -> Vec(T) {
    match Vec.try_with_capacity(cap) {
        Ok(v) => { return v; }
        Err(_) => { trap("Vec.with_capacity: out of memory"); }
    }
}

pub fn Vec(T: type).len(self: ref(Vec(T))) -> usize { return self.len_v; }
pub fn Vec(T: type).is_empty(self: ref(Vec(T))) -> bool { return self.len_v == 0; }
pub fn Vec(T: type).capacity(self: ref(Vec(T))) -> usize { return self.cap_v; }

pub fn Vec(T: type).try_reserve(self: mut(Vec(T)), extra: usize) -> Result(void, mem.AllocErr) {
    if extra > usize.max_value() - self.len_v {
        return Err(mem.AllocErr { size: usize.max_value() });
    }
    const need: usize = self.len_v + extra;
    if need <= self.cap_v {
        return Ok();
    }
    var new_cap: usize = self.cap_v;
    if new_cap == 0 { new_cap = 4; }
    while new_cap < need {
        if new_cap > usize.max_value() / 2 {
            new_cap = need;
        } else {
            new_cap = new_cap * 2;
        }
    }
    const esz: usize = sizeof(T);
    if esz > 0 && new_cap > usize.max_value() / esz {
        return Err(mem.AllocErr { size: usize.max_value() });
    }
    unsafe {
        const raw: ptr void = sc_rt_realloc(self.data as ptr void, new_cap, esz);
        if raw == null {
            return Err(mem.AllocErr { size: new_cap * esz });
        }
        self.data = raw as ptr T;
        self.cap_v = new_cap;
    }
    return Ok();
}

pub fn Vec(T: type).reserve(self: mut(Vec(T)), extra: usize) -> void {
    match self.try_reserve(extra) {
        Ok(_) => { }
        Err(_) => { trap("Vec.reserve: out of memory"); }
    }
}

pub fn Vec(T: type).push(self: mut(Vec(T)), v: T) -> void {
    if self.len_v == self.cap_v {
        self.reserve(1);
    }
    unsafe {
        self.data[self.len_v] = v;
    }
    self.len_v = self.len_v + 1;
}

pub fn Vec(T: type).try_push(self: mut(Vec(T)), v: T) -> Result(void, T) {
    if self.len_v == self.cap_v {
        match self.try_reserve(1) {
            Ok(_) => { }
            Err(_) => { return Err(v); }
        }
    }
    unsafe {
        self.data[self.len_v] = v;
    }
    self.len_v = self.len_v + 1;
    return Ok();
}

pub fn Vec(T: type).pop(self: mut(Vec(T))) -> Option(T) {
    if self.len_v == 0 {
        return None;
    }
    self.len_v = self.len_v - 1;
    unsafe {
        const p: ptr T = (&self.data[self.len_v] as ptr const T) as ptr T;
        return Some(volatile_read(p));
    }
}
pub fn Vec(T: type).shrink_to_fit(self: mut(Vec(T))) -> void {
    if self.cap_v <= self.len_v { return; }
    if self.len_v == 0 {
        if self.data != null {
            unsafe { sc_rt_free(self.data as ptr void); }
            self.data = null;
        }
        self.cap_v = 0;
        return;
    }
    const esz: usize = sizeof(T);
    if esz == 0 { self.cap_v = self.len_v; return; }
    unsafe {
        const raw: ptr void = sc_rt_realloc(self.data as ptr void, self.len_v, esz);
        if raw == null { trap("Vec.shrink_to_fit: out of memory"); }
        self.data = raw as ptr T;
        self.cap_v = self.len_v;
    }
}
pub fn Vec(T: type).insert(self: mut(Vec(T)), idx: usize, v: T) -> void {
    if idx > self.len_v { trap("Vec.insert: index out of range"); }
    self.reserve(1);
    unsafe {
        var i: usize = self.len_v;
        while i > idx {
            const sp: ptr T = (&self.data[i - 1] as ptr const T) as ptr T;
            const tmp: T = volatile_read(sp);
            const dp: ptr T = (&self.data[i] as ptr const T) as ptr T;
            volatile_write(dp, tmp);
            i = i - 1;
        }
        const dp: ptr T = (&self.data[idx] as ptr const T) as ptr T;
        volatile_write(dp, v);
    }
    self.len_v = self.len_v + 1;
}
pub fn Vec(T: type).remove(self: mut(Vec(T)), idx: usize) -> T {
    if idx >= self.len_v { trap("Vec.remove: index out of range"); }
    unsafe {
        const sp: ptr T = (&self.data[idx] as ptr const T) as ptr T;
        const out: T = volatile_read(sp);
        var i: usize = idx;
        while i + 1 < self.len_v {
            const s2: ptr T = (&self.data[i + 1] as ptr const T) as ptr T;
            const tmp: T = volatile_read(s2);
            const dp: ptr T = (&self.data[i] as ptr const T) as ptr T;
            volatile_write(dp, tmp);
            i = i + 1;
        }
        self.len_v = self.len_v - 1;
        return out;
    }
}
pub fn Vec(T: type).swap_remove(self: mut(Vec(T)), idx: usize) -> T {
    if idx >= self.len_v { trap("Vec.swap_remove: index out of range"); }
    self.len_v = self.len_v - 1;
    unsafe {
        const sp: ptr T = (&self.data[idx] as ptr const T) as ptr T;
        const out: T = volatile_read(sp);
        if idx != self.len_v {
            const lp: ptr T = (&self.data[self.len_v] as ptr const T) as ptr T;
            const last: T = volatile_read(lp);
            const dp: ptr T = (&self.data[idx] as ptr const T) as ptr T;
            volatile_write(dp, last);
        }
        return out;
    }
}
pub fn Vec(T: type).append(self: mut(Vec(T)), other: mut(Vec(T))) -> void {
    const n: usize = other.len_v;
    self.reserve(n);
    unsafe {
        var i: usize = 0;
        while i < n {
            const sp: ptr T = (&other.data[i] as ptr const T) as ptr T;
            const tmp: T = volatile_read(sp);
            const dp: ptr T = (&self.data[self.len_v + i] as ptr const T) as ptr T;
            volatile_write(dp, tmp);
            i = i + 1;
        }
    }
    self.len_v = self.len_v + n;
    other.len_v = 0;
}
pub fn Vec(T: type).resize(self: mut(Vec(T)), n: usize, fill: T) -> void where Copy(T) {
    if n < self.len_v {
        self.truncate(n);
        return;
    }
    while self.len_v < n {
        self.push(fill);
    }
}
pub fn Vec(T: type).swap(self: mut(Vec(T)), i: usize, j: usize) -> void {
    if i >= self.len_v || j >= self.len_v { trap("Vec.swap: index out of range"); }
    if i == j { return; }
    unsafe {
        const pi: ptr T = (&self.data[i] as ptr const T) as ptr T;
        const pj: ptr T = (&self.data[j] as ptr const T) as ptr T;
        const a: T = volatile_read(pi);
        const b: T = volatile_read(pj);
        volatile_write(pi, b);
        volatile_write(pj, a);
    }
}

pub fn Vec(T: type).clear(self: mut(Vec(T))) -> void {
    var i: usize = self.len_v;
    while i > 0 {
        i = i - 1;
        unsafe { drop(self.data[i]); }
    }
    self.len_v = 0;
}

pub fn Vec(T: type).truncate(self: mut(Vec(T)), n: usize) -> void {
    if n < self.len_v {
        var i: usize = self.len_v;
        while i > n {
            i = i - 1;
            unsafe { drop(self.data[i]); }
        }
        self.len_v = n;
    }
}

pub fn Vec(T: type).has(self: ref(Vec(T)), key: usize) -> bool {
    return key < self.len_v;
}

pub fn Vec(T: type).get(self: ref(Vec(T)), key: usize) -> T where Copy(T) {
    if key >= self.len_v { trap("Vec.get: index out of bounds"); }
    unsafe { return self.data[key]; }
}

pub fn Vec(T: type).get_ref(a: lifetime, self: ref(a, Vec(T)), key: usize) -> ref(a, T) {
    if key >= self.len_v { trap("Vec.get_ref: index out of bounds"); }
    unsafe { return &self.data[key]; }
}

pub fn Vec(T: type).get_mut(a: lifetime, self: mut(a, Vec(T)), key: usize) -> mut(a, T) {
    if key >= self.len_v { trap("Vec.get_mut: index out of bounds"); }
    unsafe { return ^self.data[key]; }
}

pub fn Vec(T: type).set(self: mut(Vec(T)), key: usize, value: T) -> void {
    if key >= self.len_v { trap("Vec.set: index out of bounds"); }
    unsafe {
        drop(self.data[key]);
        self.data[key] = value;
    }
}

pub fn Vec(T: type).as_slice(a: lifetime, self: ref(a, Vec(T))) -> slice(a, T) {
    unsafe {
        const p: ptr const u8 = self.data as ptr const u8;
        var b: []u8 = sc_slice_from_raw_u8(p, self.len_v);
        const sp: ptr slice(a, T) = (&b) as ptr slice(a, T);
        return *sp;
    }
}

pub fn Vec(T: type).as_slice_mut(a: lifetime, self: mut(a, Vec(T))) -> slice_mut(a, T) {
    unsafe {
        const p: ptr const u8 = self.data as ptr const u8;
        var b: []u8 = sc_slice_from_raw_u8(p, self.len_v);
        const sp: ptr slice_mut(a, T) = (&b) as ptr slice_mut(a, T);
        return *sp;
    }
}

pub fn Vec(T: type).at(a: lifetime, self: ref(a, Vec(T)), idx: usize) -> Option(ref(a, T)) {
    if idx >= self.len_v { return None; }
    unsafe { return Some(&self.data[idx]); }
}

pub fn Vec(T: type).at_mut(a: lifetime, self: mut(a, Vec(T)), idx: usize) -> Option(mut(a, T)) {
    if idx >= self.len_v { return None; }
    unsafe { return Some(^self.data[idx]); }
}

pub fn Vec(T: type).first(a: lifetime, self: ref(a, Vec(T))) -> Option(ref(a, T)) {
    return self.at(0);
}

pub fn Vec(T: type).last(a: lifetime, self: ref(a, Vec(T))) -> Option(ref(a, T)) {
    if self.len_v == 0 { return None; }
    return self.at(self.len_v - 1);
}
pub fn Vec(T: type).last_mut(a: lifetime, self: mut(a, Vec(T))) -> Option(mut(a, T)) {
    if self.len_v == 0 { return None; }
    return self.at_mut(self.len_v - 1);
}

pub fn Vec(T: type).extend_from_slice(self: mut(Vec(T)), s: []T) -> void where Copy(T) {
    self.reserve(s.len);
    var i: usize = 0;
    while i < s.len {
        self.push(s[i]);
        i = i + 1;
    }
}

pub fn Vec(T: type).from_slice(s: []T) -> Vec(T) where Copy(T) {
    var v: Vec(T) = Vec.with_capacity(s.len);
    v.extend_from_slice(s);
    return v;
}

pub fn Vec(T: type).clone(self: ref(Vec(T))) -> Vec(T) where Copy(T) {
    var out: Vec(T) = Vec.with_capacity(self.len_v);
    var i: usize = 0;
    while i < self.len_v {
        out.push(self.get(i));
        i = i + 1;
    }
    return out;
}
pub fn Vec(T: type).clone_by(self: ref(Vec(T)), f: (ref(T)) -> T) -> Vec(T) {
    var out: Vec(T) = Vec.with_capacity(self.len_v);
    var i: usize = 0;
    while i < self.len_v {
        const e: T = f(self.get_ref(i));
        out.push(e);
        i = i + 1;
    }
    return out;
}

pub fn Vec(T: type).iter(a: lifetime, self: ref(a, Vec(T))) -> VecIter(a, T) {
    return VecIter { v: self, pos: 0 };
}

pub fn VecIter(a: lifetime, T: type).next(self: ^VecIter(a, T)) -> Option(ref(a, T)) {
    if self.pos >= self.v.len_v { return None; }
    const idx: usize = self.pos;
    self.pos = self.pos + 1;
    unsafe { return Some(&self.v.data[idx]); }
}
pub fn Vec(T: type).iter_mut(a: lifetime, self: mut(a, Vec(T))) -> VecIterMut(a, T) {
    return VecIterMut { v: self, pos: 0 };
}
pub fn VecIterMut(a: lifetime, T: type).next(self: ^VecIterMut(a, T)) -> Option(mut(a, T)) {
    if self.pos >= self.v.len_v { return None; }
    const idx: usize = self.pos;
    self.pos = self.pos + 1;
    unsafe { return Some(^self.v.data[idx]); }
}
pub fn Vec(T: type).into_iter(var self: Vec(T)) -> VecIntoIter(T) {
    const data: ptr T = self.data;
    const len_v: usize = self.len_v;
    const cap_v: usize = self.cap_v;
    self.data = null;
    self.len_v = 0;
    self.cap_v = 0;
    return VecIntoIter { data: data, len_v: len_v, cap_v: cap_v, pos: 0 };
}
pub unsafe fn Vec(T: type).from_raw_parts(p: ptr(T), len: usize, cap: usize) -> Vec(T) {
    return Vec { data: p, len_v: len, cap_v: cap };
}
pub unsafe fn Vec(T: type).set_len(self: mut(Vec(T)), n: usize) -> void {
    if n > self.cap_v { trap("Vec.set_len: n exceeds capacity"); }
    self.len_v = n;
}
pub fn Vec(T: type).into_raw_parts(var self: Vec(T)) -> (ptr(T), usize, usize) {
    const data: ptr T = self.data;
    const len_v: usize = self.len_v;
    const cap_v: usize = self.cap_v;
    self.data = null;
    self.len_v = 0;
    self.cap_v = 0;
    return (data, len_v, cap_v);
}

pub fn vec_into_iter_drop(T: type, self: mut(VecIntoIter(T))) -> void {
    var i: usize = self.len_v;
    while i > self.pos {
        i = i - 1;
        unsafe { drop(self.data[i]); }
    }
    unsafe {
        if self.data != null {
            sc_rt_free(self.data as ptr void);
            self.data = null;
        }
    }
    self.len_v = 0;
    self.cap_v = 0;
    self.pos = 0;
}

satisfy(T: type) Drop(VecIntoIter(T)) {
    const drop = vec_into_iter_drop;
}

pub fn VecIntoIter(T: type).next(self: ^VecIntoIter(T)) -> Option(T) where Copy(T) {
    if self.pos >= self.len_v {
        return None;
    }
    unsafe {
        const val: T = self.data[self.pos];
        self.pos = self.pos + 1;
        return Some(val);
    }
}


satisfy(a: lifetime, T: type) Iterator(VecIter(a, T), ref(a, T)) {
    const next = VecIter.next;
}
satisfy(a: lifetime, T: type) Iterator(VecIterMut(a, T), mut(a, T)) {
    const next = VecIterMut.next;
}

satisfy(T: type) IntoIter(Vec(T), VecIntoIter(T)) {
    const into_iter = Vec.into_iter;
}

satisfy(T: type) Iterator(VecIntoIter(T), T) where Copy(T) {
    const next = VecIntoIter.next;
}

// TODO(M7-RULES): Revisit in M7 (and drop-check proposal):
//   pragma(may_dangle(T)) unsafe satisfy(T: type) Drop(Vec(T))
pub fn vec_drop(T: type, self: mut(Vec(T))) -> void {
    var i: usize = self.len_v;
    while i > 0 {
        i = i - 1;
        unsafe { drop(self.data[i]); }
    }
    unsafe {
        if self.data != null {
            sc_rt_free(self.data as ptr void);
            self.data = null;
        }
    }
    self.len_v = 0;
    self.cap_v = 0;
}

satisfy(T: type) Drop(Vec(T)) {
    const drop = vec_drop;
}

// `Vec(T)` owns its buffer through a raw pointer; the thread-safety claim is
// trusted, not structural (spec/concurrency.md §3, spec/lib/vec.md §3).
unsafe satisfy(T: type) Send(Vec(T)) where Send(T) {}
unsafe satisfy(T: type) Sync(Vec(T)) where Sync(T) {}

satisfy(T: type) Index(Vec(T), usize, T) where Copy(T) {
    const has = Vec.has;
    const get = Vec.get;
}

satisfy(T: type) IndexRef(Vec(T), usize, T) {
    const has = Vec.has;
    const get_ref = Vec.get_ref;
}

satisfy(T: type) IndexMut(Vec(T), usize, T) {
    const has = Vec.has;
    const get_mut = Vec.get_mut;
}

satisfy(T: type) IndexSet(Vec(T), usize, T) {
    const set = Vec.set;
}

satisfy(T: type) AsSlice(Vec(T), T) {
    const as_slice = Vec.as_slice;
}

satisfy(T: type) AsSliceMut(Vec(T), T) {
    const as_slice_mut = Vec.as_slice_mut;
}
satisfy(a: lifetime, T: type) IntoIter(mut(a, Vec(T)), VecIterMut(a, T)) {
    const into_iter = Vec.iter_mut;
}

// rw.Writer for Vec(u8) (Q171)
pub fn vec_u8_write(self: mut(Vec(u8)), buf: []u8) -> Result(usize, rw.IoErr) {
    self.extend_from_slice(buf);
    return Ok(buf.len);
}

pub fn vec_u8_flush(self: mut(Vec(u8))) -> Result(void, rw.IoErr) {
    return Ok();
}

pub fn Vec(T: type).write_bytes(self: mut(Vec(T)), buf: []T) -> Result(usize, rw.IoErr) where Copy(T) {
    self.extend_from_slice(buf);
    return Ok(buf.len);
}

pub fn Vec(T: type).flush_bytes(self: mut(Vec(T))) -> Result(void, rw.IoErr) {
    return Ok();
}

satisfy rw.Writer(Vec(u8)) {
    const write = Vec(u8).write_bytes;
    const flush = Vec(u8).flush_bytes;
}
