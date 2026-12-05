# std/map: hashtable `Map(K, V)` and hash set `Set(K)`

- **Date:** 2026-12-05
- **Status:** Specified-anchor (`Map`); `Set` is a candidate addition, marked **(new)**.
- **Tier:** 2 (allocated).
- **Anchor:** `spec/modules-and-tooling.md` §2 (`std/map` row); `spec/memory.md` §2a (storage, drops, growth); `spec/language.md` §4.5, §7.1 (indexing; absent key traps), §8.5, §11.6, Annex A Q15, Q16, Q17 (open), Annex B; `spec/examples/map.sc` (illustrative layout and satisfactions).
- **Depends on:** `std/vec` (storage), `std/mem` (`AllocErr`), `std/hash` (`Hash`).
- **Replaces:** hand-written C hashtables (`uthash`-style code, `hsearch` of POSIX).

## 1. Purpose and scope

`Map(K, V)` is a typed hashtable: each key appears at most once and maps to one value. Indexing `m[k]`, `m[k] = v` and `m[k] += v` follow `language.md` §7.1 (an absent key traps in safe code); a non-trapping lookup is a library function (`find`). The dynamic key-value object is `Dyn` (`spec/dyn.md`), not this type (Q16).

The module fixes the interface and the observable contracts. It leaves open: the hash function and seeding (std/hash), and the iteration order (Annex A Q17, §6 here). Not provided: ordered maps (a tree map is out of scope), concurrent maps (use `Mutex(Map(K, V))`, `std/sync`), the "entry" API (`get_or_insert` covers the common case).

## 2. Import

```
use map = include("std/map.sc");          // map.Map, map.Set
use hash = include("std/hash.sc");        // Hash is declared there, not here (L-map-1)
```

After a plain `include("std/map.sc")`: `Map`, `Set`, the iterator types of §3, and the satisfactions of §5. `Hash` is **not** re-exported; a program that satisfies `Hash` for its key type imports `std/hash`.

## 3. Types

```
pub struct Map(K: type, V: type) { /* private: entries and an index table, see §9 */ }
pub struct Set(K: type)           { /* private */ }                                        // (new)
pub struct MapIter(a: lifetime, K: type, V: type)     { /* private */ }                    // (new) yields (ref(a, K), ref(a, V))
pub struct MapIterMut(a: lifetime, K: type, V: type)  { /* private */ }                    // (new) yields (ref(a, K), mut(a, V))
pub struct MapIntoIter(K: type, V: type)              { /* private */ }                    // (new) yields (K, V), owns the rest
pub struct MapKeys(a: lifetime, K: type, V: type)     { /* private */ }                    // (new) yields ref(a, K)
pub struct MapValues(a: lifetime, K: type, V: type)   { /* private */ }                    // (new) yields ref(a, V)
pub struct MapValuesMut(a: lifetime, K: type, V: type){ /* private */ }                    // (new) yields mut(a, V)
pub struct SetIter(a: lifetime, K: type)              { /* private */ }                    // (new) yields ref(a, K)
pub struct SetIntoIter(K: type)                       { /* private */ }                    // (new) yields K
```

| Property | `Map(K, V)` / `Set(K)` | Source |
|---|---|---|
| Owner | always (it owns its tables) | `memory.md` §2a, `examples/map.sc` |
| `Copy`, `Zeroable` | never | `language.md` §9.8 |
| `Drop` | owner with drops: each live key and value is dropped exactly once, each entry's value before its key, in unspecified entry order, then the tables are freed; removed entries are moved to the caller and not dropped again | `memory.md` §2a |
| `Send` / `Sync` | `unsafe satisfy` (`concurrency.md` §3): `Send` when `K` and `V` are `Send`; `Sync` when both are `Sync` | `concurrency.md` §3 |
| GC-carrying | exactly when `K` or `V` is; storage then comes from traced storage, chosen per instantiation | `memory.md` §2a, `language.md` §11.4 |
| Variance | invariant in `K` and `V` | `borrow-checker.md` §10.6 |

`Set(K)` is not `Map(K, void)`: a `void` parameter is E319, so `set(self, key, value: void)` would not exist after substitution. `Set` shares the table implementation, not the type. The iterator types follow the rules of `std/vec`: `Copy` when they are shared views, owners when they hold elements.

## 4. Requirements

`std/map` declares none. It requires of the key type `Hash(K)` from `std/hash`. The anchor (`modules-and-tooling.md` §2, `examples/map.sc`) has `Hash` declared in `std/map` as

```
pub requirement Hash(T: type) where Eq(T) { fn hash(x: ref(T)) -> u64; }
```

`spec/stdlib.md` §2 and the `std/hash` module move it to `std/hash`, where it is declared as `requirement Hash(T: type) where Eq(T) { fn hash(x: ref(T)) -> u64; law consistent(a: T, b: T) -> ...; }` (`hash.md` §Requirements: the same operation and `where` clause plus the one law). This file uses that declaration and records the move as L-map-1. A `Hash` satisfaction for the integer types, `bool` and `char` is provided by `std/hash`, so a program need not write one (a second one is E506); `std/map` needs no keyed hasher object: `Hash.hash(&key) -> u64` is the only call (L-hash-3).

What `std/map` demands of `K`:

1. `Hash(K)`, and with it `Eq(K)` (the `where` clause of `Hash`).
2. The law, owned by `std/hash`: `equal keys have equal hashes`. A violating `K` makes lookups miss; it cannot cause unsafety, because bucket access is bounds-checked and the table is private.
3. Equality of keys is `Eq(K)` equality. Because `PartialEq.equals(a: T, b: T)` takes its operands by value (`generics.md` §4), comparing a *stored* key with a *lookup* key through borrows is only expressible for `Copy` keys (L-map-2). The contracts below are stated over key equality `k1 ≡ k2` and hold for any `K` once that is resolved; until then the signatures marked `where Copy(K)` are the ones that need nothing new.

The hash function used to place keys, its seeding and its quality against adversarial keys are those of the `Hash(K)` satisfaction; `std/map` never calls a hash with another input than the key.

## 5. Satisfactions

```
satisfy(K: type, V: type) Index(Map(K, V), K, V)    where Hash(K), Copy(K), Copy(V)  { const has = Map(K, V).has; const get = Map(K, V).get; }
satisfy(K: type, V: type) IndexRef(Map(K, V), K, V) where Hash(K), Copy(K)           { const has = Map(K, V).has; const get_ref = Map(K, V).get_ref; }
satisfy(K: type, V: type) IndexMut(Map(K, V), K, V) where Hash(K), Copy(K)           { const has = Map(K, V).has; const get_mut = Map(K, V).get_mut; }
satisfy(K: type, V: type) IndexSet(Map(K, V), K, V) where Hash(K)                    { const set = Map(K, V).set; }

satisfy(K: type, V: type) IntoIter(Map(K, V), MapIntoIter(K, V))                            // (new)
satisfy(a: lifetime, K: type, V: type) IntoIter(ref(a, Map(K, V)), MapIter(a, K, V))        // anchor; orphan rule, L-map-3
satisfy(a: lifetime, K: type, V: type) IntoIter(mut(a, Map(K, V)), MapIterMut(a, K, V))     // (new)
satisfy(a: lifetime, K: type, V: type) Iterator(MapIter(a, K, V), (ref(a, K), ref(a, V)))
satisfy(a: lifetime, K: type, V: type) Iterator(MapIterMut(a, K, V), (ref(a, K), mut(a, V)))
satisfy(K: type, V: type) Iterator(MapIntoIter(K, V), (K, V))
satisfy(a: lifetime, K: type) IntoIter(ref(a, Set(K)), SetIter(a, K))                       // (new)
satisfy(K: type) IntoIter(Set(K), SetIntoIter(K))                                            // (new)
// Iterator satisfactions of SetIter(a, K) -> ref(a, K) and SetIntoIter(K) -> K follow the same pattern.
```

Each `const` binds the operation of the same name in §6 (`next` for the `Iterator` rows). Notes:

- The `Index`, `IndexRef` and `IndexMut` rows pass the key by value, so a call `m[k]` copies the key and needs `Copy(K)` (`language.md` §7.1: `has` then `get` both take `key: K`). Only `IndexSet` is available for every key type, because `m[k] = v` moves the key into the table. `examples/map.sc` demands `Copy` for all three for brevity; this file narrows the demand to what each row needs (**new**). Keys that are not `Copy` are looked up with `contains` and `find` (§6.3), which take `ref(K)`.
- `for x in &m` yields a pair `(ref(a, K), ref(a, V))`. The grammar's `for` takes one identifier, so a pair is destructured in the body: `for kv in &m { const (k, v) = kv; ... }` (`grammar.md` §2.7; `language.md` §4.3d).
- `Map` satisfies no `PartialEq`/`Hash` itself (operations by value, as for `Vec`).

## 6. Functions and methods

All operations below are methods of `Map(K, V)` with `where Hash(K)` in addition to the stated constraints; the `where Hash(K)` is omitted from the listing. Complexity is expected (amortised) unless stated, assuming the `Hash(K)` satisfaction distributes keys; it degrades to O(len) per operation for a hash that maps all keys to one value.

### 6.1 Construction and size

```
pub fn Map(K: type, V: type).new() -> Map(K, V);                                          // no allocation, or a small table: unspecified
pub fn Map(K: type, V: type).with_capacity(n: usize) -> Map(K, V);                        // (new) room for n entries without rehash; traps on failure
pub fn Map(K: type, V: type).try_with_capacity(n: usize) -> Result(Map(K, V), AllocErr); // (new) AllocErr from std/mem
pub fn Map(K: type, V: type).len(self: ref(Map(K, V))) -> usize;                         // (new) number of entries, O(1)
pub fn Map(K: type, V: type).is_empty(self: ref(Map(K, V))) -> bool;                      // (new)
pub fn Map(K: type, V: type).capacity(self: ref(Map(K, V))) -> usize;                     // (new) entries held before the next rehash
pub fn Map(K: type, V: type).reserve(self: mut(Map(K, V)), extra: usize);                 // (new) a rehash if needed; traps on failure
pub fn Map(K: type, V: type).clear(self: mut(Map(K, V)));                                 // (new) drops all entries, keeps the tables; O(len)
```

`new` follows `examples/map.sc`'s `Map(K, V).new()`. `with_capacity`, `reserve` allocate (trap on allocation failure, `language.md` §11.2); `try_with_capacity` returns the error. The load factor is implementation-defined (the sketch uses three quarters).

### 6.2 The `Index*` operations (anchor)

```
pub fn Map(K: type, V: type).has(self: ref(Map(K, V)), key: K) -> bool where Copy(K);
pub fn Map(K: type, V: type).get(self: ref(Map(K, V)), key: K) -> V
    where Copy(K), Copy(V) requires(self.has(key));
pub fn Map(K: type, V: type).get_ref(a: lifetime, self: ref(a, Map(K, V)), key: K) -> ref(a, V)
    where Copy(K) requires(self.has(key));
pub fn Map(K: type, V: type).get_mut(a: lifetime, self: mut(a, Map(K, V)), key: K) -> mut(a, V)
    where Copy(K) requires(self.has(key));
pub fn Map(K: type, V: type).set(self: mut(Map(K, V)), key: K, value: V);
```

- `get`, `get_ref`, `get_mut` trap with `absent key` when `has(key)` is false (the run-time form of the `requires`, `language.md` §7.1, §14.4). The lookup is performed once when the check can be fused (§7.1 "Lookup cost").
- `set` inserts a new entry or replaces the value of an existing key. When the key exists, the old value is dropped by the assignment (Q43), **the stored key is kept**, and the `key` argument is dropped. A new entry may grow the table (a rehash): an element borrow held across it is E015. Allocation failure traps.
- `m[k] += e` on an absent key therefore traps (`language.md` §7.1); inserting a default is `get_or_insert` below.

### 6.3 Borrowed-key operations (**new**)

```
pub fn Map(K: type, V: type).contains(self: ref(Map(K, V)), key: ref(K)) -> bool;
pub fn Map(K: type, V: type).find(a: lifetime, self: ref(a, Map(K, V)), key: ref(K)) -> Option(ref(a, V));
pub fn Map(K: type, V: type).find_mut(a: lifetime, self: mut(a, Map(K, V)), key: ref(K)) -> Option(mut(a, V));
pub fn Map(K: type, V: type).find_key(a: lifetime, self: ref(a, Map(K, V)), key: ref(K)) -> Option(ref(a, K));
```

They report absence with `None` instead of trapping (`language.md` §7.1: the checked lookup is a library function). The result borrows the map for `a`; while it is live, `set`, `insert`, `remove` and every other `^m` operation are E001 (E015 for a rehash).

### 6.4 Insertion and removal (**new**)

```
pub fn Map(K: type, V: type).insert(self: mut(Map(K, V)), key: K, value: V) -> Option(V);
pub fn Map(K: type, V: type).try_insert(self: mut(Map(K, V)), key: K, value: V) -> Result(Option(V), (K, V));
pub fn Map(K: type, V: type).get_or_insert(a: lifetime, self: mut(a, Map(K, V)), key: K, value: V) -> mut(a, V);
pub fn Map(K: type, V: type).remove(self: mut(Map(K, V)), key: ref(K)) -> Option(V);
pub fn Map(K: type, V: type).remove_entry(self: mut(Map(K, V)), key: ref(K)) -> Option((K, V));
```

- `insert` is `set` that returns the replaced value: `Some(old)` (moved out, not dropped) or `None`. The stored key is kept on replacement and the new `key` is dropped.
- `try_insert` returns `Err((key, value))` when the allocation of a needed rehash fails (the convention of `try_alloc_own`: no owner is lost), otherwise `Ok(previous)`.
- `get_or_insert` returns the value for `key`, inserting `value` first when the key is absent; when present, `key` and `value` are dropped. It is the library way to write the default-then-update pattern of §7.1.
- `remove` and `remove_entry` move the entry out. The order of the remaining entries is the one that §7's recommendation fixes (insertion order preserved); removal never rehashes into a smaller table (no shrinking; `shrink_to_fit` is not provided).

### 6.5 Iteration (**new**, except the `ref` form)

```
pub fn Map(K: type, V: type).iter(a: lifetime, self: ref(a, Map(K, V))) -> MapIter(a, K, V);
pub fn Map(K: type, V: type).iter_mut(a: lifetime, self: mut(a, Map(K, V))) -> MapIterMut(a, K, V);
pub fn Map(K: type, V: type).into_iter(self: Map(K, V)) -> MapIntoIter(K, V);
pub fn Map(K: type, V: type).keys(a: lifetime, self: ref(a, Map(K, V))) -> MapKeys(a, K, V);
pub fn Map(K: type, V: type).values(a: lifetime, self: ref(a, Map(K, V))) -> MapValues(a, K, V);
pub fn Map(K: type, V: type).values_mut(a: lifetime, self: mut(a, Map(K, V))) -> MapValuesMut(a, K, V);
```

Each `next` is O(1) amortised and visits every live entry exactly once. The `for` loop holds the borrow of the map for the whole loop, so inserting or removing in the body is E001 (E015). `MapIntoIter` yields entries by move; entries left when it is dropped are dropped with it (value before key, per entry). Iteration order: §7.

### 6.6 `Set(K)` (**new**)

```
pub fn Set(K: type).new() -> Set(K);
pub fn Set(K: type).with_capacity(n: usize) -> Set(K);
pub fn Set(K: type).len(self: ref(Set(K))) -> usize;
pub fn Set(K: type).is_empty(self: ref(Set(K))) -> bool;
pub fn Set(K: type).contains(self: ref(Set(K)), key: ref(K)) -> bool;
pub fn Set(K: type).insert(self: mut(Set(K)), key: K) -> bool;                      // true if newly inserted; an equal key already present is kept, `key` dropped
pub fn Set(K: type).remove(self: mut(Set(K)), key: ref(K)) -> bool;
pub fn Set(K: type).take_key(self: mut(Set(K)), key: ref(K)) -> Option(K);           // removes and returns the stored key
pub fn Set(K: type).clear(self: mut(Set(K)));
pub fn Set(K: type).iter(a: lifetime, self: ref(a, Set(K))) -> SetIter(a, K);
pub fn Set(K: type).into_iter(self: Set(K)) -> SetIntoIter(K);
```

All with `where Hash(K)`. `Set` has no `Index*` satisfaction: it has no value to index. Same complexity, allocation, iteration-order and borrow rules as `Map`. Union, intersection and difference are not provided (they would borrow two sets; deferred).

## 7. Iteration order and the hash function (Q17, open)

`language.md` Annex B keeps Q17 open: the iteration order and the hash function of `Map(K, V)`. `examples/map.sc` illustrates insertion order. The options:

| Option | Contract | Cost | Consequence |
|---|---|---|---|
| A. Insertion order | iteration visits entries in the order their keys were first inserted; replacing a value keeps the position; `remove` preserves the order of the rest | an entry vector plus an index table (the layout of `examples/map.sc`); `remove` is amortised O(1) with tombstones and compaction at rehash, O(len) worst case | programs and tests are deterministic; `Dyn` maps and JSON round-trip in the order written |
| B. Unspecified, randomised | order may differ between runs (per-process seed) | cheapest table; resists hash flooding | non-reproducible output and tests; conflicts with the project's determinism rules (`rules.md` B.2: fixed seeds) |
| C. Unspecified, deterministic | order is a function of the keys, their hashes and the operation history, fixed seed, but not documented | cheapest table | reproducible on one build, not portable across hash changes |
| D. Sorted by key | requires `Ord(K)` | tree or sort on iteration | a different type and complexity |

Recommendation: **A**. Until Q17 is decided, a conforming program may rely only on this: iteration visits every live entry exactly once, and the order is a function of the map's history on that build (it is not randomised). The hash function is whatever the `Hash(K)` satisfaction states; `std/hash` should provide a seeded default hasher, and `std/map` does not choose it.

## 8. Errors

- `AllocErr` (from `std/mem`) for `try_with_capacity`.
- Traps: `absent key` (`get`, `get_ref`, `get_mut`, `m[k] op= e`); allocation failure of `new`/`with_capacity`/`set`/`insert`/`reserve`/`get_or_insert`; capacity overflow.
- Diagnostics: E505 (key type without a `Hash` satisfaction, `V` not `Copy` for `m[k]` reads, `K` not `Copy` for `Index`/`IndexRef`/`IndexMut`), E001/E015 (a `^m` operation while a borrow from the map is live), E002 (use of `m` after `for x in m`), E013 (a `Map` inside `gc(...)`), E320 (a `Map` in an arena).

## 9. Safety and lowering

- `unsafe` surface: none public. Internally the table and entry buffers are `Vec`s plus index arithmetic; `std/map` needs `unsafe` only where it moves an entry out of the entry vector during `remove` and rehash. Invariants: every index slot is empty or names a live entry; the number of slots exceeds the entry count; an entry is dropped exactly once (by `Drop`, `clear`, or by being moved to the caller).
- Layout (reference, non-normative; the sketch of `examples/map.sc`): `struct { Vec(Entry(K, V)) entries; Vec(usize) index; }` with open addressing and linear probing, growth by doubling at a load factor of three quarters. A conforming implementation may use any layout meeting §6 and §7.
- Growth and rehash are exclusive operations (`self: mut(...)`), so a borrow of an element across them is E015 (`language.md` §11.6). Rehash moves entries bitwise and drops nothing (`memory.md` §2a).
- The hash is computed by `Hash(K).hash(&key)` only; no C library function is involved. For GC-carrying `K`/`V` the tables come from traced storage (`std/vec` §8).
- Freestanding: needs an allocator (tier 2).

## 10. Examples

```
use map = include("std/map.sc");
use hash = include("std/hash.sc");

struct Id { n: u32 }                                  // Hash(u32) is provided by std/hash; a user key type needs its own
satisfy Eq(Id) { /* ... */ }
fn hash_id(x: ref(Id)) -> u64 { return hash.mix64(x.n as u64); }
satisfy hash.Hash(Id) { const hash = hash_id; law consistent by test(sample(1000)); }

fn counts(words: []u32) -> u32 {
    var m = Map(u32, u32).new();
    for w in words {
        if m.contains(&w) { m[w] += 1; } else { m[w] = 1; }   // += traps when absent, so test first
    }
    var best: u32 = 0;
    for kv in &m {
        const (k, v) = kv;                // k: ref(_, u32), v: ref(_, u32)
        if *v > best { best = *v; }
    }
    return best;
}

fn lookup(m: ref(Map(String, i64)), name: str) -> i64 {
    const key = String.from_str(name);
    match m.find(&key) {                  // Option(ref(a, i64)); the key is borrowed, not consumed
        Some(v) => { return *v; }
        None => { return 0; }
    }
}
```

## 11. Open questions

1. **L-map-1: where `Hash` is declared.** `modules-and-tooling.md` §2 and `examples/map.sc` declare `Hash` in `std/map`; `stdlib.md` §2 says it is "moving from `std/map`" to `std/hash`, and the `std/hash` author declares it. This file uses `Hash` from `std/hash`. Options: (a) `std/hash` owns it and `modules-and-tooling.md` §2 is updated (recommended: tier 1 hashing must not depend on tier 2 collections); (b) keep it in `std/map`. Either way the `Eq` clause and the `hash(x: ref(T)) -> u64` signature are fixed by the anchor.
2. **L-map-2: key equality through borrows.** `Hash.hash` takes `ref(K)` but `PartialEq.equals(a: K, b: K)` takes values, so `std/map` cannot compare a stored non-`Copy` key (a `String`) with a lookup key without consuming one. `examples/map.sc` states that `std/map` "compares keys through borrows"; no operation allows it. Options: (a) `std/hash` adds a borrowed equality to the requirement, `fn key_eq(a: ref(K), b: ref(K)) -> bool`, with the same laws as `Eq` (recommended); (b) a prelude `EqRef` requirement; (c) restrict `K` to `Copy`.
3. **L-map-3: orphan rule for `IntoIter(ref(a, Map(K, V)), ...)`.** As L-vec-3: `rules.md` H.3 gives the satisfaction no legal unit. Same options.
4. **L-map-4: `Index*` key passing.** The requirements take `key: K` by value, which forces `Copy(K)` for reads. Option: `Index(Map(K, V), ref(a, K), V)` with a borrowed key type would need lifetimes in the key argument and a different `has` signature; not available. Recommended: keep §5 and use `find`/`contains` for non-`Copy` keys.
5. **L-map-5: Q17.** §7. Decision needed from the user; recommendation A.
6. **L-map-6: hashing quality and seeding.** Who guarantees resistance to hash flooding: the `Hash(K)` satisfaction of each key type, or a per-map hasher chosen by `std/map`? Recommended: `std/hash` supplies a keyed default and `Map` carries no hasher state, keeping `Map(K, V)` a two-parameter type.
7. **L-map-7: no shrinking.** `remove` never shrinks; a `shrink_to_fit` may be added. Recommended: add it with the same E015 rule.
