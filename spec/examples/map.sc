// map.sc: illustrative library type `map(K, V)` as SafeC source.
//
// NOT COMPILED. It shows how a library would supply the spelling `map(K, V)` in v0.x,
// where runtime generics are deferred (spec 9.8, item 21). The library function is a
// compile-time function that returns a type (REQ-20) and emits its declarations as a quote.
//
// Decisions used: capture-free function values are passed where a function pointer is
// expected (FR-13.7); storage comes from a named allocator (spec 11.1); zero-initialised
// declarations (spec 6.1); indexing rewrites to the type's index methods (spec 7.1, pending
// the names `index` and `index_mut`, see spec/language.md 6.7 and spec/rules.md H).
// Not decided here: the allocator API (Library), the names of the allocator calls (placeholders).

// Hash and equality are supplied when the map is created, as capture-free functions.
// This avoids a trait system, which v0.x does not have.

// The type constructor. Each use, e.g. map(str, i32), emits a struct and its functions.
fn @map(K: type, V: type) -> type {
    return quote {
        struct Slot {
            used: bool,
            key: $K,
            value: $V,
        }

        struct Map {
            slots: own(Slot),       // storage from the allocator (Library)
            cap: u64,
            len: u64,
            hash: fn($K) -> u64,
            eq: fn($K, $K) -> bool,
        }
    };
}

// Probe for a key. Returns the slot index, or cap when the key is absent and the table is full.
// The table is open addressed with linear probing; it doubles when three quarters full.
fn slot_of(m: ref(Map), k: K) -> u64 {
    var i: u64 = m.hash(k) % m.cap;
    var n: u64 = 0;
    while n < m.cap {
        const s: ref(Slot) = &m.slots[i];
        if !s.used || m.eq(s.key, k) {
            return i;
        }
        i = (i + 1) % m.cap;
        n = n + 1;
    }
    return m.cap;
}

// Read by index. An absent key traps (spec 7.1); `contains` checks first.
fn index(a: lifetime, m: ref(a, Map), k: K) -> ref(a, V) {
    const i: u64 = slot_of(m, k);
    if i == m.cap || !m.slots[i].used {
        trap("map: key not present");
    }
    return &m.slots[i].value;
}

// Write by index. A missing key is inserted with a zero value (spec 6.1), then returned
// as an exclusive borrow, so `m[k] = v` writes through it.
fn index_mut(a: lifetime, m: mut(a, Map), k: K) -> mut(a, V) {
    var i: u64 = slot_of(m, k);
    if i == m.cap {
        grow(m);
        i = slot_of(m, k);
    }
    if !m.slots[i].used {
        m.slots[i].used = true;
        m.slots[i].key = k;
        m.len = m.len + 1;
    }
    return ^m.slots[i].value;
}

fn contains(m: ref(Map), k: K) -> bool {
    const i: u64 = slot_of(m, k);
    return i < m.cap && m.slots[i].used;
}

fn grow(m: mut(Map)) -> void {
    const old: own(Slot) = m.slots;
    const old_cap: u64 = m.cap;
    m.cap = old_cap * 2;
    m.slots = alloc_slots(m.cap);        // Library allocator; zeroed, so every slot is unused
    m.len = 0;
    var i: u64 = 0;
    while i < old_cap {
        if old[i].used {
            // re-insert: every key was present, so the insert cannot trap
            const dst: mut(V) = index_mut(m, old[i].key);
            dst = old[i].value;
        }
        i = i + 1;
    }
    free_slots(old);
}

// Creation and destruction. `hash` and `eq` are capture-free function values (FR-13.7).
fn map_new(hash: fn(K) -> u64, eq: fn(K, K) -> bool) -> own(Map) {
    const m: own(Map) = alloc_own(Map);
    m.cap = 8;
    m.slots = alloc_slots(8);
    m.hash = hash;
    m.eq = eq;
    return m;
}

fn map_free(m: own(Map)) -> void {
    free_slots(m.slots);
    free(m);
}
