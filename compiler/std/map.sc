// ============================================================================
// STATUS: RUNTIME-TESTED — verified with `safec check` and `compiler/tests/stdlib/`.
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
//   - Drop(HashMap(K, V, H)): note spec/proposals/drop-check-soundness.md (may_dangle(K, V)).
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
    key: Option(K),
    val: Option(V),
}

pub struct HashMap(K: type, V: type, H: type) where hash.Hash(K), Eq(K), hash.Hasher(H) {
    slots: vec.Vec(Entry(K, V)),
    count: usize,
    k0: u64,
    k1: u64,
}

pub fn HashMap(K: type, V: type, H: type).new() -> HashMap(K, V, H) {
    return HashMap {
        slots: vec.Vec.new(),
        count: 0,
        k0: 0x0706050403020100,
        k1: 0x0f0e0d0c0b0a0908,
    };
}

pub type Map(K: type, V: type) = HashMap(K, V, hash.SipHash13);

pub fn HashMap(K: type, V: type, H: type).len(self: &HashMap(K, V, H)) -> usize { return self.count; }
pub fn HashMap(K: type, V: type, H: type).is_empty(self: &HashMap(K, V, H)) -> bool { return self.count == 0; }

fn hash_key(K: type, H: type, key: &K, k0: u64, k1: u64) -> u64 where hash.Hash(K), hash.Hasher(H) {
    var h: H = H.keyed(k0, k1);
    hash.Hash.hash(H, key, ^h);
    return h.finish();
}

// TODO(M7-RULES): Revisit in M7: loop decreases(cap - probed)
pub fn HashMap(K: type, V: type, H: type).find(a: lifetime, self: ref(a, HashMap(K, V, H)), key: &K) -> Option(ref(a, V)) {
    const cap: usize = self.slots.len();
    if cap == 0 { return None; }
    const h: u64 = hash_key(K, H, key, self.k0, self.k1);
    var idx: usize = (h as usize) % cap;
    var probed: usize = 0;
    while probed < cap {
        const ent: ref(a, Entry(K, V)) = self.slots.get_ref(idx);
        match ent.state {
            SlotState.Empty => { return None; }
            SlotState.Occupied => {
                match &ent.key {
                    Some(ek) => {
                        if PartialEq.equals(ek, key) {
                            match &ent.val {
                                Some(ev) => { return Some(ev); }
                                None => { return None; }
                            }
                        }
                    }
                    None => { }
                }
            }
            SlotState.Deleted => { }
        }
        idx = (idx + 1) % cap;
        probed = probed + 1;
    }
    return None;
}

pub fn HashMap(K: type, V: type, H: type).find_mut(a: lifetime, self: mut(a, HashMap(K, V, H)), key: &K) -> Option(mut(a, V)) {
    const cap: usize = self.slots.len();
    if cap == 0 { return None; }
    const h: u64 = hash_key(K, H, key, self.k0, self.k1);
    var idx: usize = (h as usize) % cap;
    var probed: usize = 0;
    while probed < cap {
        const ent: mut(a, Entry(K, V)) = self.slots.get_mut(idx);
        match ent.state {
            SlotState.Empty => { return None; }
            SlotState.Occupied => {
                match &ent.key {
                    Some(ek) => {
                        if PartialEq.equals(ek, key) {
                            match ^ent.val {
                                Some(ev) => { return Some(ev); }
                                None => { return None; }
                            }
                        }
                    }
                    None => { }
                }
            }
            SlotState.Deleted => { }
        }
        idx = (idx + 1) % cap;
        probed = probed + 1;
    }
    return None;
}

pub fn HashMap(K: type, V: type, H: type).get(self: ref(HashMap(K, V, H)), key: &K) -> V where Copy(V) {
    match self.find(key) {
        Some(v) => { unsafe { return volatile_read((v as ptr const V) as ptr V); } }
        None => { trap("Map.get: absent key"); }
    }
}

pub fn HashMap(K: type, V: type, H: type).get_ref(a: lifetime, self: ref(a, HashMap(K, V, H)), key: &K) -> ref(a, V) {
    match self.find(key) {
        Some(v) => { return v; }
        None => { trap("Map.get_ref: absent key"); }
    }
}

pub fn HashMap(K: type, V: type, H: type).get_mut(a: lifetime, self: mut(a, HashMap(K, V, H)), key: &K) -> mut(a, V) {
    match self.find_mut(key) {
        Some(v) => { return v; }
        None => { trap("Map.get_mut: absent key"); }
    }
}

pub fn HashMap(K: type, V: type, H: type).set(self: mut(HashMap(K, V, H)), key: K, value: V) -> void {
    const prev = self.insert(key, value);
    drop(prev);
}

pub fn HashMap(K: type, V: type, H: type).index_has(self: ref(HashMap(K, V, H)), key: K) -> bool where Copy(K) {
    return self.contains_key(&key);
}

pub fn HashMap(K: type, V: type, H: type).index_get(self: ref(HashMap(K, V, H)), key: K) -> V where Copy(K), Copy(V) {
    return self.get(&key);
}

pub fn HashMap(K: type, V: type, H: type).index_get_ref(a: lifetime, self: ref(a, HashMap(K, V, H)), key: K) -> ref(a, V) where Copy(K) {
    return self.get_ref(&key);
}

pub fn HashMap(K: type, V: type, H: type).index_get_mut(a: lifetime, self: mut(a, HashMap(K, V, H)), key: K) -> mut(a, V) where Copy(K) {
    return self.get_mut(&key);
}

pub fn HashMap(K: type, V: type, H: type).contains_key(self: &HashMap(K, V, H), key: &K) -> bool {
    match self.find(key) {
        Some(_) => { return true; }
        None => { return false; }
    }
}

pub fn HashMap(K: type, V: type, H: type).contains(self: &HashMap(K, V, H), key: &K) -> bool {
    return self.contains_key(key);
}

satisfy(K: type, V: type, H: type) Index(HashMap(K, V, H), K, V) where Copy(K), Copy(V) {
    const has = HashMap(K, V, H).index_has;
    const get = HashMap(K, V, H).index_get;
}

satisfy(K: type, V: type, H: type) IndexRef(HashMap(K, V, H), K, V) where Copy(K) {
    const has = HashMap(K, V, H).index_has;
    const get_ref = HashMap(K, V, H).index_get_ref;
}

satisfy(K: type, V: type, H: type) IndexMut(HashMap(K, V, H), K, V) where Copy(K) {
    const has = HashMap(K, V, H).index_has;
    const get_mut = HashMap(K, V, H).index_get_mut;
}

satisfy(K: type, V: type, H: type) IndexSet(HashMap(K, V, H), K, V) {
    const set = HashMap(K, V, H).set;
}

pub fn HashMap(K: type, V: type, H: type).clear(self: ^HashMap(K, V, H)) -> void {
    self.slots.clear();
    self.count = 0;
}

fn map_rehash(K: type, V: type, H: type, self: ^HashMap(K, V, H), new_cap: usize) -> void where hash.Hash(K), Eq(K), hash.Hasher(H) {
    var next_slots: vec.Vec(Entry(K, V)) = vec.Vec.with_capacity(new_cap);
    var i: usize = 0;
    while i < new_cap {
        next_slots.push(Entry { state: SlotState.Empty, key: None, val: None });
        i = i + 1;
    }
    const old_cap: usize = self.slots.len();
    var old_slots: vec.Vec(Entry(K, V)) = replace(^self.slots, next_slots);
    self.count = 0;
    var j: usize = 0;
    while j < old_cap {
        const ent: ^Entry(K, V) = old_slots.get_mut(j);
        if ent.state == SlotState.Occupied {
            const k_opt: Option(K) = take(^ent.key);
            const v_opt: Option(V) = take(^ent.val);
            match k_opt {
                Some(k) => {
                    match v_opt {
                        Some(v) => {
                            const h: u64 = hash_key(K, H, &k, self.k0, self.k1);
                            var idx: usize = (h as usize) % new_cap;
                            while true {
                                const dst: ^Entry(K, V) = self.slots.get_mut(idx);
                                if dst.state == SlotState.Empty {
                                    dst.state = SlotState.Occupied;
                                    dst.key = Some(k);
                                    dst.val = Some(v);
                                    self.count = self.count + 1;
                                    break;
                                }
                                idx = (idx + 1) % new_cap;
                            }
                        }
                        None => { }
                    }
                }
                None => { }
            }
        }
        j = j + 1;
    }
}

pub fn HashMap(K: type, V: type, H: type).insert(self: ^HashMap(K, V, H), key: K, val: V) -> Option(V) {
    var cap: usize = self.slots.len();
    if cap == 0 || (self.count + 1) * 4 >= cap * 3 {
        const next_cap: usize = if cap == 0 { 8 } else { cap * 2 };
        map_rehash(^(*self), next_cap);
        cap = self.slots.len();
    }
    const h: u64 = hash_key(K, H, &key, self.k0, self.k1);
    var idx: usize = (h as usize) % cap;
    var probed: usize = 0;
    var first_del: Option(usize) = None;
    while probed < cap {
        const ent: ^Entry(K, V) = self.slots.get_mut(idx);
        match ent.state {
            SlotState.Empty => {
                const target_idx: usize = match first_del {
                    Some(di) => di,
                    None => idx,
                };
                const dst: ^Entry(K, V) = self.slots.get_mut(target_idx);
                dst.state = SlotState.Occupied;
                dst.key = Some(key);
                dst.val = Some(val);
                self.count = self.count + 1;
                return None;
            }
            SlotState.Occupied => {
                var same: bool = false;
                match &ent.key {
                    Some(ek) => { same = PartialEq.equals(ek, &key); }
                    None => { }
                }
                if same {
                    return replace(^ent.val, Some(val));
                }
            }
            SlotState.Deleted => {
                match first_del {
                    None => { first_del = Some(idx); }
                    Some(_) => { }
                }
            }
        }
        idx = (idx + 1) % cap;
        probed = probed + 1;
    }
    match first_del {
        Some(di) => {
            const dst: ^Entry(K, V) = self.slots.get_mut(di);
            dst.state = SlotState.Occupied;
            dst.key = Some(key);
            dst.val = Some(val);
            self.count = self.count + 1;
            return None;
        }
        None => {
            map_rehash(^(*self), cap * 2);
            return self.insert(key, val);
        }
    }
}

pub fn HashMap(K: type, V: type, H: type).remove(self: ^HashMap(K, V, H), key: &K) -> bool {
    const cap: usize = self.slots.len();
    if cap == 0 { return false; }
    const h: u64 = hash_key(K, H, key, self.k0, self.k1);
    var idx: usize = (h as usize) % cap;
    var probed: usize = 0;
    while probed < cap {
        const ent: ^Entry(K, V) = self.slots.get_mut(idx);
        match ent.state {
            SlotState.Empty => { return false; }
            SlotState.Occupied => {
                var same: bool = false;
                match &ent.key {
                    Some(ek) => { same = PartialEq.equals(ek, key); }
                    None => { }
                }
                if same {
                    ent.state = SlotState.Deleted;
                    const _ = take(^ent.key);
                    const _ = take(^ent.val);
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
    return Set { inner: HashMap(K, u8, hash.SipHash13).new() };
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

// ---- Iterators ----

pub struct MapIter(a: lifetime, K: type, V: type) where hash.Hash(K), Eq(K) {
    slots: ref(a, vec.Vec(Entry(K, V))),
    idx: usize,
    cap: usize,
}

pub struct MapKeys(a: lifetime, K: type, V: type) where hash.Hash(K), Eq(K) {
    slots: ref(a, vec.Vec(Entry(K, V))),
    idx: usize,
    cap: usize,
}

pub struct MapValues(a: lifetime, K: type, V: type) where hash.Hash(K), Eq(K) {
    slots: ref(a, vec.Vec(Entry(K, V))),
    idx: usize,
    cap: usize,
}

pub struct SetIter(a: lifetime, K: type) where hash.Hash(K), Eq(K) {
    m: ref(a, Set(K)),
    idx: usize,
    cap: usize,
}

pub fn HashMap(K: type, V: type, H: type).iter(a: lifetime, self: ref(a, HashMap(K, V, H))) -> MapIter(a, K, V) where hash.Hash(K), Eq(K), hash.Hasher(H) {
    return MapIter { slots: &self.slots, idx: 0, cap: self.slots.len() };
}

pub fn HashMap(K: type, V: type, H: type).keys(a: lifetime, self: ref(a, HashMap(K, V, H))) -> MapKeys(a, K, V) where hash.Hash(K), Eq(K), hash.Hasher(H) {
    return MapKeys { slots: &self.slots, idx: 0, cap: self.slots.len() };
}

pub fn HashMap(K: type, V: type, H: type).values(a: lifetime, self: ref(a, HashMap(K, V, H))) -> MapValues(a, K, V) where hash.Hash(K), Eq(K), hash.Hasher(H) {
    return MapValues { slots: &self.slots, idx: 0, cap: self.slots.len() };
}

pub fn Set(K: type).iter(a: lifetime, self: ref(a, Set(K))) -> SetIter(a, K) where hash.Hash(K), Eq(K) {
    return SetIter { m: self, idx: 0, cap: self.inner.slots.len() };
}

fn entry_kv(a: lifetime, K: type, V: type, ent: ref(a, Entry(K, V))) -> Option((ref(a, K), ref(a, V))) {
    match &ent.key {
        Some(ek) => {
            match &ent.val {
                Some(ev) => { return Some((ek, ev)); }
                None => { return None; }
            }
        }
        None => { return None; }
    }
}

pub fn MapIter(a: lifetime, K: type, V: type).next(self: ^MapIter(a, K, V)) -> Option((ref(a, K), ref(a, V))) {
    while self.idx < self.cap {
        const i: usize = self.idx;
        self.idx = self.idx + 1;
        const ent: ref(a, Entry(K, V)) = self.slots.get_ref(i);
        if ent.state == SlotState.Occupied {
            return entry_kv(ent);
        }
    }
    return None;
}

pub fn MapKeys(a: lifetime, K: type, V: type).next(self: ^MapKeys(a, K, V)) -> Option(ref(a, K)) {
    while self.idx < self.cap {
        const i: usize = self.idx;
        self.idx = self.idx + 1;
        const ent: ref(a, Entry(K, V)) = self.slots.get_ref(i);
        if ent.state == SlotState.Occupied {
            match &ent.key {
                Some(ek) => { return Some(ek); }
                None => { }
            }
        }
    }
    return None;
}

pub fn MapValues(a: lifetime, K: type, V: type).next(self: ^MapValues(a, K, V)) -> Option(ref(a, V)) {
    while self.idx < self.cap {
        const i: usize = self.idx;
        self.idx = self.idx + 1;
        const ent: ref(a, Entry(K, V)) = self.slots.get_ref(i);
        if ent.state == SlotState.Occupied {
            match &ent.val {
                Some(ev) => { return Some(ev); }
                None => { }
            }
        }
    }
    return None;
}

pub fn SetIter(a: lifetime, K: type).next(self: ^SetIter(a, K)) -> Option(ref(a, K)) {
    while self.idx < self.cap {
        const i: usize = self.idx;
        self.idx = self.idx + 1;
        const ent: ref(a, Entry(K, u8)) = self.m.inner.slots.get_ref(i);
        if ent.state == SlotState.Occupied {
            match &ent.key {
                Some(ek) => { return Some(ek); }
                None => { }
            }
        }
    }
    return None;
}

satisfy(a: lifetime, K: type, V: type, H: type) IntoIter(ref(a, HashMap(K, V, H)), MapIter(a, K, V)) where hash.Hash(K), Eq(K), hash.Hasher(H) {
    const into_iter = Map.iter;
}

satisfy(a: lifetime, K: type, V: type) Iterator(MapIter(a, K, V), (ref(a, K), ref(a, V))) where hash.Hash(K), Eq(K) {
    const next = MapIter.next;
}

satisfy(a: lifetime, K: type, V: type) Iterator(MapKeys(a, K, V), ref(a, K)) where hash.Hash(K), Eq(K) {
    const next = MapKeys.next;
}

satisfy(a: lifetime, K: type, V: type) Iterator(MapValues(a, K, V), ref(a, V)) where hash.Hash(K), Eq(K) {
    const next = MapValues.next;
}

satisfy(a: lifetime, K: type) IntoIter(ref(a, Set(K)), SetIter(a, K)) where hash.Hash(K), Eq(K) {
    const into_iter = Set.iter;
}

satisfy(a: lifetime, K: type) Iterator(SetIter(a, K), ref(a, K)) where hash.Hash(K), Eq(K) {
    const next = SetIter.next;
}


pub fn MapKeys(a: lifetime, K: type, V: type).into_iter(self: MapKeys(a, K, V)) -> MapKeys(a, K, V) {
    return self;
}

pub fn MapValues(a: lifetime, K: type, V: type).into_iter(self: MapValues(a, K, V)) -> MapValues(a, K, V) {
    return self;
}

pub fn SetIter(a: lifetime, K: type).into_iter(self: SetIter(a, K)) -> SetIter(a, K) {
    return self;
}

satisfy(a: lifetime, K: type, V: type) IntoIter(MapKeys(a, K, V), MapKeys(a, K, V)) {
    const into_iter = MapKeys.into_iter;
}

satisfy(a: lifetime, K: type, V: type) IntoIter(MapValues(a, K, V), MapValues(a, K, V)) {
    const into_iter = MapValues.into_iter;
}

satisfy(a: lifetime, K: type) IntoIter(SetIter(a, K), SetIter(a, K)) {
    const into_iter = SetIter.into_iter;
}
