// map.sc: an illustrative hashtable Map(K, V), written the way std/map could be.
//
// It type-checks (Q196) but has no main. It shows a generic struct (spec/generics.md §1), a key requirement
// imported from std/hash (Q156) and generic satisfactions (spec/language.md §9.9, Q97), the four indexing requirements
// (§7.1), and field drops (spec/memory.md §2a). std/map iterates in insertion order and
// hashes with a keyed SipHash13 through the streaming Hash/Hasher of std/hash (Q175);
// this version keeps entries in insertion order and uses a fixed key for brevity.
//
// Layout: `entries` holds the pairs densely; `index` is an open-addressed table whose
// slots hold 0 for empty or an entry position + 1. Linear probing; the table doubles
// when it is three quarters full, so a probe always reaches an empty slot.
// This sketch needs Copy keys and values for brevity; std/map compares keys through
// borrows and has no such restriction.

include(std/vec.sc);
include(std/hash.sc);   // Hash(T) where Eq(T), the key requirement; std/hash also satisfies it for the primitives

struct Entry(K: type, V: type) { key: K, value: V }

// `where Hash(K)` on the type (spec/generics.md §1, Q156); its methods assume it (implied bound).
pub struct Map(K: type, V: type) where Hash(K) {
    entries: Vec(Entry(K, V)),
    index: Vec(usize),
}
// No `satisfy Drop`: dropping a Map drops its two Vec fields, and each Vec drops its
// elements when they need a drop (spec/memory.md §2a).

fn zeros(n: usize) -> Vec(usize) {
    var v = Vec(usize).new();
    for _i in 0..n { v.push(0); }
    return v;
}

pub fn Map(K: type, V: type).new() -> Map(K, V) where Hash(K), Copy(K), Copy(V) {
    return Map(K, V) { entries: Vec(Entry(K, V)).new(), index: zeros(8) };
}

// The table slot holding `k`, or the empty slot where `k` belongs.
fn Map(K: type, V: type).slot_of(self: ref(Map(K, V)), k: K) -> usize where Hash(K), Copy(K), Copy(V) {
    const cap = self.index.len();
    var h = SipHash13.keyed(0, 0);          // std/map builds H.keyed(k0, k1) from the table's seeded key
    Hash.hash(SipHash13, &k, ^h);
    var j = (h.finish() % (cap as u64)) as usize;
    for _n in 0..cap {
        const p = self.index[j];
        if p == 0 { return j; }
        if PartialEq.equals(&self.entries[p - 1].key, &k) { return j; }
        j = (j + 1) % cap;
    }
    unreachable();  // the table is never full (grow keeps a free slot), so the loop always returns
}

pub fn Map(K: type, V: type).has(self: ref(Map(K, V)), key: K) -> bool where Hash(K), Copy(K), Copy(V) {
    return self.index[self.slot_of(key)] != 0;
}

// For an absent key the position is 0 - 1, which wraps, and the Vec bounds check traps:
// the run-time form of `requires(has(self, key))` (spec/language.md §7.1, §14.4).
pub fn Map(K: type, V: type).get(self: ref(Map(K, V)), key: K) -> V
    where Hash(K), Copy(K), Copy(V) requires(self.has(key))
{
    return self.entries[self.index[self.slot_of(key)] - 1].value;
}

pub fn Map(K: type, V: type).get_ref(a: lifetime, self: ref(a, Map(K, V)), key: K) -> ref(a, V)
    where Hash(K), Copy(K), Copy(V) requires(self.has(key))
{
    return &self.entries[self.index[self.slot_of(key)] - 1].value;
}

pub fn Map(K: type, V: type).get_mut(a: lifetime, self: mut(a, Map(K, V)), key: K) -> mut(a, V)
    where Hash(K), Copy(K), Copy(V) requires(self.has(key))
{
    const p = self.index[self.slot_of(key)];
    return ^self.entries[p - 1].value;
}

// Inserts or replaces; a replaced value is dropped by the assignment (Q43).
pub fn Map(K: type, V: type).set(self: mut(Map(K, V)), key: K, value: V) where Hash(K), Copy(K), Copy(V) {
    const j = self.slot_of(key);
    const p = self.index[j];
    if p != 0 {
        self.entries[p - 1].value = value;
        return;
    }
    self.entries.push(Entry(K, V) { key: key, value: value });
    self.index[j] = self.entries.len();
    if self.entries.len() * 4 >= self.index.len() * 3 { self.grow(); }
}

fn Map(K: type, V: type).grow(self: mut(Map(K, V))) where Hash(K), Copy(K), Copy(V) {
    self.index = zeros(self.index.len() * 2);   // the old table is dropped here
    for p in 0..self.entries.len() {
        const j = self.slot_of(self.entries[p].key);
        self.index[j] = p + 1;
    }
}

// The indexing satisfactions. Each `requires` matches the requirement's after
// substitution, so the contract refinement is discharged at once (rules.md B.5).
satisfy(K: type, V: type) Index(Map(K, V), K, V) where Hash(K), Copy(K), Copy(V) {
    const has = Map(K, V).has;
    const get = Map(K, V).get;
}
satisfy(K: type, V: type) IndexRef(Map(K, V), K, V) where Hash(K), Copy(K), Copy(V) {
    const has = Map(K, V).has;
    const get_ref = Map(K, V).get_ref;
}
satisfy(K: type, V: type) IndexMut(Map(K, V), K, V) where Hash(K), Copy(K), Copy(V) {
    const has = Map(K, V).has;
    const get_mut = Map(K, V).get_mut;
}
satisfy(K: type, V: type) IndexSet(Map(K, V), K, V) where Hash(K), Copy(K), Copy(V) {
    const set = Map(K, V).set;
}

// Hash for the primitives lives in std/hash (the requirement's unit, rules.md H.3 place 1).
// A key type declared in this unit may satisfy Hash here (place 2). Hash needs Eq, and Eq
// needs PartialEq (rules.md B.3), so they come first; a satisfaction states every law of
// its requirement (B.5). The laws are tested, as derive would do (spec/lib/derive.md §5.0).
pub struct Key { id: u32 }
fn key_equals(a: ref(Key), b: ref(Key)) -> bool { return a.id == b.id; }
satisfy PartialEq(Key) { const equals = key_equals; }
satisfy Eq(Key) {
    law reflexive by test(sample(256));
    law symmetric by test(sample(256));
    law transitive by test(sample(256));
}
fn hash_key(H: type, x: ref(Key), h: mut(H)) where Hasher(H) { Hash.hash(H, &x.id, h); }
satisfy Hash(Key) { const hash = hash_key; law consistent by test(sample(256)); }

fn demo() -> u32 {
    var ages = Map(u32, u32).new();
    ages[7] = 1;       // IndexSet.set: inserts
    ages[7] += 41;     // IndexMut.get_mut; traps if 7 were absent
    return ages[7];    // Index.get: a copy, 42
}
