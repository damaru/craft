// ============================================================================
// STATUS: EARLY DRAFT — verified with `safec check` only (NOT runtime-tested).
// This file MUST be reviewed, audited (especially tombstone/rehash logic,
// SipHash keying, and GC-traced storage for GC-carrying K/V), and
// runtime-tested once M6/M8 land.
//
// Spec:         spec/lib/map.md
// Bindings:     none (uses std/vec allocator)
// Revisit for:  M6 runtime tests; M7 contracts, laws, and theorems.
//
// REVISIT-M7-RULES:
//   - Load-factor invariant: len < cap when cap > 0 (guarantees linear probe
//     loop terminates: decreases(cap - probed)).
//   - Key uniqueness invariant: no two occupied slots satisfy k1 == k2.
//   - Drop(Map(K, V)): note spec/proposals/drop-check-soundness.md (may_dangle(K, V)).
// ============================================================================

use hash = include(std/hash.sc);
use vec = include(std/vec.sc);

enum SlotState {
    Empty,
    Occupied,
    Deleted,
}

struct Entry(K: type, V: type) {
    state: SlotState,
    key: K,
    val: V,
}

pub struct Map(K: type, V: type) where hash.Hash(K), Eq(K) {
    slots: vec.Vec(Entry(K, V)),
    count: usize,
    k0: u64,
    k1: u64,
}

pub fn Map(K: type, V: type).new() -> Map(K, V) {
    return Map {
        slots: vec.Vec.new(),
        count: 0,
        k0: 0x0706050403020100,
        k1: 0x0f0e0d0c0b0a0908,
    };
}

pub fn Map(K: type, V: type).len(self: &Map(K, V)) -> usize { return self.count; }
pub fn Map(K: type, V: type).is_empty(self: &Map(K, V)) -> bool { return self.count == 0; }

fn hash_key(K: type, key: &K, k0: u64, k1: u64) -> u64 where hash.Hash(K) {
    var h: hash.SipHash24 = hash.SipHash24.new(k0, k1);
    key.hash(^h);
    return h.finish();
}

// TODO(M7-RULES): Revisit in M7: loop decreases(cap - probed)
pub fn Map(K: type, V: type).get(a: lifetime, self: ref(a, Map(K, V)), key: &K) -> Option(ref(a, V)) {
    const cap: usize = self.slots.len();
    if cap == 0 { return None; }
    const h: u64 = hash_key(key, self.k0, self.k1);
    var idx: usize = (h as usize) % cap;
    var probed: usize = 0;
    while probed < cap {
        const ent: ref(a, Entry(K, V)) = self.slots.get_ref(idx);
        match ent.state {
            SlotState.Empty => { return None; }
            SlotState.Occupied => {
                if PartialEq.equals(&ent.key, key) {
                    return Some(&ent.val);
                }
            }
            SlotState.Deleted => { }
        }
        idx = (idx + 1) % cap;
        probed = probed + 1;
    }
    return None;
}

pub fn Map(K: type, V: type).get_mut(a: lifetime, self: mut(a, Map(K, V)), key: &K) -> Option(mut(a, V)) {
    const cap: usize = self.slots.len();
    if cap == 0 { return None; }
    const h: u64 = hash_key(key, self.k0, self.k1);
    var idx: usize = (h as usize) % cap;
    var probed: usize = 0;
    while probed < cap {
        const ent: mut(a, Entry(K, V)) = self.slots.get_mut(idx);
        match ent.state {
            SlotState.Empty => { return None; }
            SlotState.Occupied => {
                if PartialEq.equals(&ent.key, key) {
                    return Some(^ent.val);
                }
            }
            SlotState.Deleted => { }
        }
        idx = (idx + 1) % cap;
        probed = probed + 1;
    }
    return None;
}

pub fn Map(K: type, V: type).contains_key(self: &Map(K, V), key: &K) -> bool {
    match self.get(key) {
        Some(_) => { return true; }
        None => { return false; }
    }
}

pub fn Map(K: type, V: type).clear(self: ^Map(K, V)) -> void {
    self.slots.clear();
    self.count = 0;
}

pub fn Map(K: type, V: type).insert(self: ^Map(K, V), key: K, val: V) -> Option(V) {
    const cap: usize = self.slots.len();
    if cap > 0 {
        const h: u64 = hash_key(&key, self.k0, self.k1);
        var idx: usize = (h as usize) % cap;
        var probed: usize = 0;
        while probed < cap {
            const ent: ^Entry(K, V) = self.slots.get_mut(idx);
            match ent.state {
                SlotState.Empty => {
                    ent.state = SlotState.Occupied;
                    ent.key = key;
                    ent.val = val;
                    self.count = self.count + 1;
                    return None;
                }
                SlotState.Occupied => {
                    if PartialEq.equals(&ent.key, &key) {
                        return Some(replace(^ent.val, val));
                    }
                }
                SlotState.Deleted => {
                    ent.state = SlotState.Occupied;
                    ent.key = key;
                    ent.val = val;
                    self.count = self.count + 1;
                    return None;
                }
            }
            idx = (idx + 1) % cap;
            probed = probed + 1;
        }
    }
    self.slots.push(Entry { state: SlotState.Occupied, key: key, val: val });
    self.count = self.count + 1;
    return None;
}

pub fn Map(K: type, V: type).remove(self: ^Map(K, V), key: &K) -> bool {
    const cap: usize = self.slots.len();
    if cap == 0 { return false; }
    const h: u64 = hash_key(key, self.k0, self.k1);
    var idx: usize = (h as usize) % cap;
    var probed: usize = 0;
    while probed < cap {
        const ent: ^Entry(K, V) = self.slots.get_mut(idx);
        match ent.state {
            SlotState.Empty => { return false; }
            SlotState.Occupied => {
                if PartialEq.equals(&ent.key, key) {
                    ent.state = SlotState.Deleted;
                    self.count = self.count - 1;
                    return true;
                }
            }
            SlotState.Deleted => { }
        }
        idx = (idx + 1) % cap;
        probed = probed + 1;
    }
    return false;
}

// ---- Set(K) ----

pub struct Set(K: type) where hash.Hash(K), Eq(K) {
    inner: Map(K, u8),
}

pub fn Set(K: type).new() -> Set(K) {
    return Set { inner: Map.new() };
}

pub fn Set(K: type).len(self: &Set(K)) -> usize { return self.inner.len(); }
pub fn Set(K: type).is_empty(self: &Set(K)) -> bool { return self.inner.is_empty(); }
pub fn Set(K: type).contains(self: &Set(K), key: &K) -> bool { return self.inner.contains_key(key); }

pub fn Set(K: type).insert(self: ^Set(K), key: K) -> bool {
    match self.inner.insert(key, 1) {
        Some(_) => { return false; }
        None => { return true; }
    }
}

pub fn Set(K: type).remove(self: ^Set(K), key: &K) -> bool {
    return self.inner.remove(key);
}

pub fn Set(K: type).clear(self: ^Set(K)) -> void {
    self.inner.clear();
}
