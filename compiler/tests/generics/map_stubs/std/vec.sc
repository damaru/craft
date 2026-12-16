// std/vec stub for tests/generics/map_check.sh (D03).
//
// `Vec(T)` with the methods and the satisfactions of spec/lib/vec.md §4, cut
// down to what spec/examples/map.sc needs.  This is not the library: every
// body is `unreachable();` or a field read, and there is no allocator.  The
// satisfaction rows are the spec's lines 53-72, including the iterator family
// and the `Hash` delegation to std/hash (imported below).

include(std/hash.sc);

pub struct Vec(T: type) { ptr: ptr(T), len: usize, cap: usize }
pub struct VecIntoIter(T: type) { v: Vec(T), i: usize }
pub struct VecIter(a: lifetime, T: type) { held: Held(a, Vec(T)), i: usize }
pub struct VecIterMut(a: lifetime, T: type) { held: Held(a, Vec(T)), i: usize }

// ---- Vec(T) methods ----

pub fn Vec(T: type).new() -> Vec(T) { return unreachable(); }

pub fn Vec(T: type).push(self: mut(Vec(T)), x: T) { unreachable(); }

pub fn Vec(T: type).len(self: ref(Vec(T))) -> usize { return self.len; }

pub fn Vec(T: type).has(self: ref(Vec(T)), key: usize) -> bool { return key < self.len; }

pub fn Vec(T: type).get(self: ref(Vec(T)), key: usize) -> T where Copy(T) { return unreachable(); }

pub fn Vec(T: type).get_ref(a: lifetime, self: ref(a, Vec(T)), key: usize) -> ref(a, T) {
    return unreachable();
}

pub fn Vec(T: type).get_mut(a: lifetime, self: mut(a, Vec(T)), key: usize) -> mut(a, T) {
    return unreachable();
}

pub fn Vec(T: type).set(self: mut(Vec(T)), key: usize, value: T) { unreachable(); }

pub fn Vec(T: type).as_slice(a: lifetime, self: ref(a, Vec(T))) -> slice(a, T) { return unreachable(); }

pub fn Vec(T: type).as_slice_mut(a: lifetime, self: mut(a, Vec(T))) -> slice_mut(a, T) {
    return unreachable();
}

pub fn Vec(T: type).equals(a: ref(Vec(T)), b: ref(Vec(T))) -> bool where PartialEq(T) {
    return unreachable();
}

pub fn Vec(T: type).lt(a: ref(Vec(T)), b: ref(Vec(T))) -> bool where PartialEq(T), PartialOrd(T) {
    return unreachable();
}

pub fn Vec(T: type).le(a: ref(Vec(T)), b: ref(Vec(T))) -> bool where PartialEq(T), PartialOrd(T) {
    return unreachable();
}

pub fn Vec(T: type).hash(H: type, x: ref(Vec(T)), h: mut(H)) where Hash(T), Hasher(H) {
    unreachable();
}

pub fn Vec(T: type).into_iter(self: Vec(T)) -> VecIntoIter(T) { return unreachable(); }

pub fn Vec(T: type).iter(a: lifetime, self: ref(a, Vec(T))) -> VecIter(a, T) { return unreachable(); }

pub fn Vec(T: type).iter_mut(a: lifetime, self: mut(a, Vec(T))) -> VecIterMut(a, T) {
    return unreachable();
}

// ---- the iterator types ----

// A method name may be declared for one type only (M2), so the three `next`
// functions are free functions: the bound function of a satisfaction need not
// be a method, only the operation signature after substitution (B.3).
fn vec_into_iter_next(T: type, it: mut(VecIntoIter(T))) -> Option(T) { return Option.None; }

fn vec_iter_next(a: lifetime, T: type, it: mut(VecIter(a, T))) -> Option(ref(a, T)) {
    return unreachable();
}

fn vec_iter_mut_next(a: lifetime, T: type, it: mut(VecIterMut(a, T))) -> Option(mut(a, T)) {
    return unreachable();
}

// ---- the satisfactions of spec/lib/vec.md §4 ----

satisfy(T: type) Index(Vec(T), usize, T) where Copy(T) { const has = Vec(T).has; const get = Vec(T).get; }
satisfy(T: type) IndexRef(Vec(T), usize, T) { const has = Vec(T).has; const get_ref = Vec(T).get_ref; }
satisfy(T: type) IndexMut(Vec(T), usize, T) { const has = Vec(T).has; const get_mut = Vec(T).get_mut; }
satisfy(T: type) IndexSet(Vec(T), usize, T) { const set = Vec(T).set; }

satisfy(T: type) AsSlice(Vec(T), T) { const as_slice = Vec(T).as_slice; }
satisfy(T: type) AsSliceMut(Vec(T), T) { const as_slice_mut = Vec(T).as_slice_mut; }

satisfy(T: type) PartialEq(Vec(T)) where PartialEq(T) { const equals = Vec(T).equals; }
satisfy(T: type) Eq(Vec(T)) where Eq(T) {
    law reflexive by assume("stub: Vec equality is reflexive");
}
satisfy(T: type) PartialOrd(Vec(T)) where PartialEq(T), PartialOrd(T) {
    const lt = Vec(T).lt;
    const le = Vec(T).le;
}
satisfy(T: type) Ord(Vec(T)) where Ord(T) {
    law irreflexive by assume("stub: Vec order is irreflexive");
    law le_total by assume("stub: Vec order is total");
    law lt_equals by assume("stub: Vec order agrees with equality");
}
satisfy(T: type) Hash(Vec(T)) where Hash(T) { const hash = Vec(T).hash; }

satisfy(T: type) IntoIter(Vec(T), VecIntoIter(T)) { const into_iter = Vec(T).into_iter; }
satisfy(a: lifetime, T: type) IntoIter(ref(a, Vec(T)), VecIter(a, T)) { const into_iter = Vec(T).iter; }
satisfy(a: lifetime, T: type) IntoIter(mut(a, Vec(T)), VecIterMut(a, T)) { const into_iter = Vec(T).iter_mut; }
satisfy(T: type) Iterator(VecIntoIter(T), T) { const next = vec_into_iter_next; }
satisfy(a: lifetime, T: type) Iterator(VecIter(a, T), ref(a, T)) { const next = vec_iter_next; }
satisfy(a: lifetime, T: type) Iterator(VecIterMut(a, T), mut(a, T)) { const next = vec_iter_mut_next; }
