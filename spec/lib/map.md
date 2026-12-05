# std/map: hashtable `HashMap(K, V, H)`, its alias `Map(K, V)`, and hash set `Set(K)`

- **Date:** 2026-12-05
- **Status:** Specified-anchor (`Map`); `Set` is a candidate addition, marked **(new)**.
- **Tier:** 2 (allocated).
- **Anchor:** `spec/modules-and-tooling.md` §2 (`std/map` row); `spec/memory.md` §2a (storage, drops, growth); `spec/language.md` §4.5, §6.5, §6.7, §7.1 (indexing; absent key traps), §8.5, §11.6, Annex A Q15, Q16, Q175 (resolves Q17); `spec/examples/map.sc` (illustrative layout and satisfactions).
- **Depends on:** `std/vec` (storage), `std/mem` (`AllocErr`), `std/hash` (`Hash`, `Hasher`, `SipHash13`; seeding, `hash.md`).
- **Replaces:** hand-written C hashtables (`uthash`-style code, `hsearch` of POSIX).

## 1. Purpose and scope

`HashMap(K, V, H)` is a typed hashtable with the hasher `H` (`std/hash`, `Hasher(H)`): each key appears at most once and maps to one value. `Map(K, V)` is its alias with the default hasher, `type Map(K: type, V: type) = HashMap(K, V, SipHash13);` (Q175), so `Map.new()` works through the alias (`language.md` §6.5, §6.7) and a program names `HashMap` only to choose another hasher. Everything below is written for `Map(K, V)`; each type, method and satisfaction is declared once on `HashMap(K, V, H)` for every `H` with `Hasher(H)` and applies to `Map` as the instance `H = SipHash13`. Likewise `Set(K)` is `type Set(K: type) = HashSet(K, SipHash13);`. Indexing `m[k]`, `m[k] = v` and `m[k] += v` follow `language.md` §7.1 (an absent key traps in safe code); a non-trapping lookup is a library function (`find`). The dynamic key-value object is `Dyn` (`spec/dyn.md`), not this type (Q16).

The module fixes the interface and the observable contracts. Iteration is in **insertion order** (Q175, §7) and the hash function is the streaming `Hasher` of `std/hash` with a seeded key. Not provided: ordered maps (a tree map is out of scope), concurrent maps (use `Mutex(Map(K, V))`, `std/sync`), the "entry" API (`get_or_insert` covers the common case).

## 2. Import

```
use map = include(std/map.sc);          // map.Map, map.Set, map.HashMap, map.HashSet
use hash = include(std/hash.sc);        // Hash is declared there, not here (L-map-1)
```

After a plain `include(std/map.sc)`: `Map`, `Set`, `HashMap`, `HashSet`, the iterator types of §3, and the satisfactions of §5. `Hash` is **not** re-exported; a program that satisfies `Hash` for its key type imports `std/hash`.

## 3. Types

```
pub struct HashMap(K: type, V: type, H: type) where Hash(K), Hasher(H) { /* private: entries, an index table and the key (k0, k1), see §9 */ }   // `where` on a type declaration, Q156, Q175
pub struct HashSet(K: type, H: type) where Hash(K), Hasher(H)          { /* private */ }                                                        // (new)
pub type Map(K: type, V: type) = HashMap(K, V, SipHash13);                                                // Q175: transparent alias, `Map.new()` resolves through it
pub type Set(K: type) = HashSet(K, SipHash13);                                                            // (new)
pub struct MapIter(a: lifetime, K: type, V: type)     { /* private */ }                    // (new) yields (ref(a, K), ref(a, V))
pub struct MapIterMut(a: lifetime, K: type, V: type)  { /* private */ }                    // (new) yields (ref(a, K), mut(a, V))
pub struct MapIntoIter(K: type, V: type)              { /* private */ }                    // (new) yields (K, V), owns the rest
pub struct MapKeys(a: lifetime, K: type, V: type)     { /* private */ }                    // (new) yields ref(a, K)
pub struct MapValues(a: lifetime, K: type, V: type)   { /* private */ }                    // (new) yields ref(a, V)
pub struct MapValuesMut(a: lifetime, K: type, V: type){ /* private */ }                    // (new) yields mut(a, V)
pub struct SetIter(a: lifetime, K: type)              { /* private */ }                    // (new) yields ref(a, K)
pub struct SetIntoIter(K: type)                       { /* private */ }                    // (new) yields K
```

The iterator types do not mention `H`: they walk the entry storage and never hash. The `Hasher` value itself is never stored: a table stores the 128-bit key `(k0, k1)` and builds `H.keyed(k0, k1)` for every operation that hashes (a lookup, an insert, a remove, a rehash), so the table is two words larger than its entries and index. `HashMap.with_key(k0, k1)` takes the key explicitly, for untrusted input on a target without entropy; `HashMap.with_hasher(proto: H) where Copy(H)` starts each operation from a copy of `proto` instead of `H.keyed`, for a hasher that needs more than a key. `new` and `with_capacity` take the seeded key of `hash.md` (Seeding).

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

`std/map` declares none. It requires of the key type `Hash(K)` and of the hasher `Hasher(H)` from `std/hash`, and `HashMap(K, V, H)` and `HashSet(K, H)` (so `Map(K, V)` and `Set(K)`) carry them as `where Hash(K), Hasher(H)` on the type declaration (`generics.md` §1, Q156, Q175): `Map(NoHash, V)` is E505 where the type is written, and `Hash(K)` implies `Eq(K)` (the prerequisite rule, Q94), so `where Hash(K)` suffices. `Hash` is declared in `std/hash` as `requirement Hash(T: type) where Eq(T) { fn hash(H: type, x: ref(T), h: mut(H)) where Hasher(H); law consistent(a: ref(T), b: ref(T)) -> ...; }` (`hash.md` §Requirements, streaming form of Q175); `modules-and-tooling.md` §2 and `examples/map.sc` agree (L-map-1, Q156). A `Hash` satisfaction for the integer types, `bool` and `char` is provided by `std/hash`, so a program need not write one (a second one is E506); a table builds `H.keyed(k0, k1)`, calls `Hash.hash(H, &key, ^h)` and then `h.finish()` (L-hash-3, Q175).

What `std/map` demands of `K`:

1. `Hash(K)`, and with it `Eq(K)` (the `where` clause of `Hash`).
2. The law, owned by `std/hash`: `equal keys have equal hashes`. A violating `K` makes lookups miss; it cannot cause unsafety, because bucket access is bounds-checked and the table is private.
3. Equality of keys is `Eq(K)` equality, compared through borrows: `PartialEq.equals(a: ref(T), b: ref(T))` (`generics.md` §4, Q140) compares a *stored* key with a *lookup* key without consuming either (L-map-2). The contracts below are stated over key equality `k1 ≡ k2`.
4. For `*_str` lookups (§6.3), `StrKey(K)` from `std/hash` (`hash.md`): the key's `as_str()` view hashes and compares like the key (Q163).

The hash function used to place keys is the hasher `H` (`SipHash13` for `Map`), keyed per table; its seeding is `hash.md` (Seeding) and its quality against adversarial keys is that of `H` (`Fnv1a64` is not DoS-resistant); `std/map` never feeds a hasher anything but the key's `Hash.hash` bytes.

## 5. Satisfactions

```
// Written with the alias for readability; each row is declared once on HashMap(K, V, H) for every H (Q175).
satisfy(K: type, V: type) Index(Map(K, V), K, V)    where Copy(K), Copy(V)  { const has = Map(K, V).index_has; const get = Map(K, V).index_get; }
satisfy(K: type, V: type) IndexRef(Map(K, V), K, V) where Copy(K)           { const has = Map(K, V).index_has; const get_ref = Map(K, V).index_get_ref; }
satisfy(K: type, V: type) IndexMut(Map(K, V), K, V) where Copy(K)           { const has = Map(K, V).index_has; const get_mut = Map(K, V).index_get_mut; }
satisfy(K: type, V: type) IndexSet(Map(K, V), K, V)                         { const set = Map(K, V).set; }
// `where Hash(K)` is implied here: the first argument is Map(K, V) (generics.md §1, implied bounds, Q156).

satisfy(K: type, V: type) PartialEq(Map(K, V)) where PartialEq(V)                           // (new, Q175) order-insensitive
satisfy(K: type, V: type) Eq(Map(K, V))        where Eq(V)                                  // (new, Q175)
satisfy(K: type) PartialEq(Set(K))                                                          // (new, Q175) order-insensitive
satisfy(K: type) Eq(Set(K))                                                                 // (new, Q175)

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

Each `const` binds the operation named in §6 (`next` for the `Iterator` rows; the `index_*` adapters of §6.2 for the `Index*` rows). Notes:

- The `Index`, `IndexRef` and `IndexMut` rows pass the key by value, so a call `m[k]` copies the key and needs `Copy(K)` (`language.md` §7.1: `has` then `get` both take `key: K`; E505 on a non-`Copy` key, with a note suggesting `m.get(&k)` or `m.get_str(...)`). Only `IndexSet` is available for every key type, because `m[k] = v` moves the key into the table. `examples/map.sc` demands `Copy` for all three for brevity; this file narrows the demand to what each row needs (**new**). Keys that are not `Copy` are looked up with the `ref(K)` methods of §6.2 and §6.3 (`get(&k)`, `contains(&k)`, `find(&k)`) or, for text keys, the `*_str` methods.
- There is no `Index(Map(K, V), str(a), V)` satisfaction (under `rules.md` H.2 it would overlap the value-key row whenever `K` is `str(a)`, E506) and no `ref(K)`-keyed `Index` row (it would overlap too, and `m[3]` could not be written). Borrowed-key lookup is by method only (Q163).
- `for x in &m` yields a pair `(ref(a, K), ref(a, V))`. The grammar's `for` takes one identifier, so a pair is destructured in the body: `for kv in &m { const (k, v) = kv; ... }` (`grammar.md` §2.7; `language.md` §4.3d).
- **Equality ignores order (Q175).** `a == b` (`PartialEq.equals`, Q140) is true when both maps have the same length and every key of `a` is present in `b` with an equal value (keys by `Eq(K)`), whatever the insertion order; `Eq` needs `Eq(V)`, and `Set` equality is the same on keys. O(len) lookups. The two maps are of one type, so they use one hasher type (and, possibly, different keys: each is looked up with its own).
- **`Map` and `Set` satisfy no `Hash` in v1 (Q175).** The byte encoding of an unordered collection under insertion order would have to be order-insensitive, which `Hasher` streaming cannot express; a `Hash` for them is deferred.

## 6. Functions and methods

All operations below are methods of `Map(K, V)`; the type's `where Hash(K)` is implied in them (`generics.md` §1) and omitted from the listing. Complexity is expected (amortised) unless stated, assuming the `Hash(K)` satisfaction distributes keys; it degrades to O(len) per operation for a hash that maps all keys to one value.

### 6.1 Construction and size

```
pub fn Map(K: type, V: type).new() -> Map(K, V);                                          // no allocation, or a small table: unspecified
pub fn Map(K: type, V: type).with_capacity(n: usize) -> Map(K, V);                        // (new) room for n entries without rehash; traps on failure
pub fn HashMap(K: type, V: type, H: type).with_key(k0: u64, k1: u64) -> HashMap(K, V, H);        // (new, Q175) explicit key, no entropy read
pub fn HashMap(K: type, V: type, H: type).with_hasher(proto: H) -> HashMap(K, V, H) where Copy(H);   // (new, Q175) each operation starts from a copy of proto
pub fn Map(K: type, V: type).try_with_capacity(n: usize) -> Result(Map(K, V), AllocErr); // (new) AllocErr from std/mem
pub fn Map(K: type, V: type).len(self: ref(Map(K, V))) -> usize;                         // (new) number of entries, O(1)
pub fn Map(K: type, V: type).is_empty(self: ref(Map(K, V))) -> bool;                      // (new)
pub fn Map(K: type, V: type).clone_by(self: ref(Map(K, V)), fk: (ref(K)) -> K, fv: (ref(V)) -> V) -> Map(K, V); // (new, Q180)
pub fn Map(K: type, V: type).capacity(self: ref(Map(K, V))) -> usize;                     // (new) entries held before the next rehash
pub fn Map(K: type, V: type).reserve(self: mut(Map(K, V)), extra: usize);                 // (new) a rehash if needed; traps on failure
pub fn Map(K: type, V: type).clear(self: mut(Map(K, V)));                                 // (new) drops all entries, keeps the tables; O(len)
pub fn HashMap(K: type, V: type, H: type).shrink_to_fit(self: mut(HashMap(K, V, H)));      // (new, L-map-7) may reallocate; compacts tombstones; traps on failure
```

`new` follows `examples/map.sc`'s `Map(K, V).new()`. `with_capacity`, `reserve` allocate (trap on allocation failure, `language.md` §11.2); `try_with_capacity` returns the error. The load factor is implementation-defined (the sketch uses three quarters).

`clone_by(fk, fv)` (Q180) is the escape hatch for a map with non-`Copy` keys or values, while `clone` stays an inherent method of the types that have one and there is no prelude `Clone` requirement (C27): it returns a new map holding, for every entry, `fk(&key)` and `fv(&value)`, so `m.clone_by(String.clone, String.clone)` works for any `K` and `V`. It is the loop `for (k, v) in m.iter() { out.insert(fk(k), fv(v)); }` into a map made with `with_capacity(m.len())`, in `iter` order; the hash function is the one of the receiver's `K`, so the cost is O(len) calls of `fk`, `fv` and `insert`. It allocates and traps on allocation failure.

### 6.2 Lookups by borrowed key, and the `Index*` operations (anchor)

Every lookup takes its key as `ref(K)` (Q163); only insertion takes `key: K` by value.

```
pub fn Map(K: type, V: type).get(self: ref(Map(K, V)), key: ref(K)) -> V
    where Copy(V) requires(self.contains(key));
pub fn Map(K: type, V: type).get_ref(a: lifetime, self: ref(a, Map(K, V)), key: ref(K)) -> ref(a, V)
    requires(self.contains(key));
pub fn Map(K: type, V: type).get_mut(a: lifetime, self: mut(a, Map(K, V)), key: ref(K)) -> mut(a, V)
    requires(self.contains(key));
pub fn Map(K: type, V: type).set(self: mut(Map(K, V)), key: K, value: V);

// by-value adapters the Index* rows of §5 bind (Copy keys; they call the methods above with &key)
pub fn Map(K: type, V: type).index_has(self: ref(Map(K, V)), key: K) -> bool where Copy(K);
pub fn Map(K: type, V: type).index_get(self: ref(Map(K, V)), key: K) -> V
    where Copy(K), Copy(V) requires(self.index_has(key));
pub fn Map(K: type, V: type).index_get_ref(a: lifetime, self: ref(a, Map(K, V)), key: K) -> ref(a, V)
    where Copy(K) requires(self.index_has(key));
pub fn Map(K: type, V: type).index_get_mut(a: lifetime, self: mut(a, Map(K, V)), key: K) -> mut(a, V)
    where Copy(K) requires(self.index_has(key));
```

- `get`, `get_ref`, `get_mut` (and the `index_*` adapters behind `m[k]`) trap with `absent key` when the key is absent (the run-time form of the `requires`, `language.md` §7.1, §14.4). The lookup is performed once when the check can be fused (§7.1 "Lookup cost"). `m.get(&k)` is the lookup for a non-`Copy` key; `m[k]` needs `Copy(K)`.
- `set` inserts a new entry or replaces the value of an existing key. When the key exists, the old value is dropped by the assignment (Q43), **the stored key is kept**, and the `key` argument is dropped. A new entry may grow the table (a rehash): an element borrow held across it is E015. Allocation failure traps.
- `m[k] += e` on an absent key therefore traps (`language.md` §7.1); inserting a default is `get_or_insert` below.

### 6.3 Borrowed-key operations (**new**)

```
pub fn Map(K: type, V: type).contains(self: ref(Map(K, V)), key: ref(K)) -> bool;
pub fn Map(K: type, V: type).find(a: lifetime, self: ref(a, Map(K, V)), key: ref(K)) -> Option(ref(a, V));
pub fn Map(K: type, V: type).find_mut(a: lifetime, self: mut(a, Map(K, V)), key: ref(K)) -> Option(mut(a, V));
pub fn Map(K: type, V: type).find_key(a: lifetime, self: ref(a, Map(K, V)), key: ref(K)) -> Option(ref(a, K));

// string-key twins (Q163): `key: str`, no allocation; they need StrKey(K) (std/hash)
pub fn Map(K: type, V: type).get_str(self: ref(Map(K, V)), key: str) -> V
    where StrKey(K), Copy(V) requires(self.contains_str(key));
pub fn Map(K: type, V: type).get_ref_str(a: lifetime, self: ref(a, Map(K, V)), key: str) -> ref(a, V)
    where StrKey(K) requires(self.contains_str(key));
pub fn Map(K: type, V: type).get_mut_str(a: lifetime, self: mut(a, Map(K, V)), key: str) -> mut(a, V)
    where StrKey(K) requires(self.contains_str(key));
pub fn Map(K: type, V: type).contains_str(self: ref(Map(K, V)), key: str) -> bool where StrKey(K);
pub fn Map(K: type, V: type).remove_str(self: mut(Map(K, V)), key: str) -> Option(V) where StrKey(K);
```

They report absence with `None` instead of trapping (`language.md` §7.1: the checked lookup is a library function). The result borrows the map for `a`; while it is live, `set`, `insert`, `remove` and every other `^m` operation are E001 (E015 for a rehash).

`StrKey(K)` (`hash.md`) requires `AsStr(K)` and `Hash(K)` and the laws that the key's `as_str()` view hashes and compares like the key, so `Map(String, V).get_str("name")` hashes the `str` with `Hash(str)` and compares each candidate's `as_str()` with it; nothing is allocated. `String` satisfies `StrKey` in `std/str`; a user string or path type opts in with `AsStr` plus `StrKey`. A violation of the laws costs only wrong lookups. Slice-keyed twins (`SliceKey`, `_slice` methods) are deferred (`OPEN-QUESTIONS.md` group C).

### 6.4 Insertion and removal (**new**)

```
pub fn Map(K: type, V: type).insert(self: mut(Map(K, V)), key: K, value: V) -> Option(V);
pub fn Map(K: type, V: type).try_insert(self: mut(Map(K, V)), key: K, value: V) -> Result(Option(V), (K, V));
pub fn Map(K: type, V: type).get_or_insert(a: lifetime, self: mut(a, Map(K, V)), key: K, value: V) -> mut(a, V);
pub fn Map(K: type, V: type).remove(self: mut(Map(K, V)), key: ref(K)) -> Option(V);
pub fn Map(K: type, V: type).remove_entry(self: mut(Map(K, V)), key: ref(K)) -> Option((K, V));
pub fn Map(K: type, V: type).swap_remove(self: mut(Map(K, V)), key: ref(K)) -> Option(V);          // (Q175) O(1), does not keep the order
```

- `insert` is `set` that returns the replaced value: `Some(old)` (moved out, not dropped) or `None`. The stored key is kept on replacement and the new `key` is dropped.
- `try_insert` returns `Err((key, value))` when the allocation of a needed rehash fails (the convention of `try_box`: no owner is lost), otherwise `Ok(previous)`.
- `get_or_insert` returns the value for `key`, inserting `value` first when the key is absent (the lookup half uses `&key`, Q163); when present, `key` and `value` are dropped. It is the library way to write the default-then-update pattern of §7.1.
- `remove` and `remove_entry` move the entry out. The order of the remaining entries is **preserved** (§7: the slot becomes a tombstone); removal never rehashes into a smaller table (no automatic shrinking; `shrink_to_fit(self: mut(HashMap(K, V, H)))` does it on request: it may reallocate, compacts the tombstones, and follows the same E015 rule as the other mutating methods, so a borrow of an entry across it is rejected).
- `swap_remove` (Q175) moves the entry out and puts the **last** live entry into its place, so it is O(1) with no tombstone, but the position of that last entry changes: it does not keep the order. It is the explicit, separately named operation for callers that do not care about order; `Set.swap_remove(key) -> bool` is the twin.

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
pub fn Set(K: type).swap_remove(self: mut(Set(K)), key: ref(K)) -> bool;                // (Q175) O(1), does not keep the order
pub fn Set(K: type).take_key(self: mut(Set(K)), key: ref(K)) -> Option(K);           // removes and returns the stored key
pub fn Set(K: type).clear(self: mut(Set(K)));
pub fn Set(K: type).contains_str(self: ref(Set(K)), key: str) -> bool where StrKey(K);   // Q163
pub fn Set(K: type).remove_str(self: mut(Set(K)), key: str) -> bool where StrKey(K);
pub fn Set(K: type).iter(a: lifetime, self: ref(a, Set(K))) -> SetIter(a, K);
pub fn Set(K: type).into_iter(self: Set(K)) -> SetIntoIter(K);
```

All with the type's `where Hash(K)` (implied). `Set` has no `Index*` satisfaction: it has no value to index. Same complexity, allocation, iteration-order and borrow rules as `Map`. Union, intersection and difference are not provided (they would borrow two sets; deferred).

## 7. Iteration order and the hash function (Q175, resolving Q17)

**Insertion order.** Iteration (`iter`, `iter_mut`, `into_iter`, `keys`, `values`, `values_mut`, `for x in &m`, and the `Set` twins) visits the live entries in the order their keys were first inserted. Replacing the value of an existing key (`set`, `insert`, `get_or_insert`) keeps the entry's position. The order is a function of the operation history only: the seed of the hasher (`hash.md`, Seeding) affects timing, never observable output, so two runs of one program iterate identically. The same holds for `DynMap` (`dyn.md`) and for the member order of `json.stringify` (`json.md`), and compile-time code sees the same order (`language.md` §3.2, Q168).

**Removal.**
- `remove` and `remove_entry` keep the order of the other entries: the removed entry's slot in the entry vector becomes a **tombstone** (iteration skips it; `len` counts live entries only). Tombstones are **compacted**, order preserved, when the table grows and whenever their number exceeds half the entries, so `remove` is amortised O(1) and a long-lived map never iterates over mostly dead slots.
- `swap_remove(&k)` (and `Set.swap_remove`) is the separately named O(1) form that **does not keep the order**: it moves the last live entry into the removed slot (§6.4).

**Equality and hashing.** Equality ignores order (§5): two maps with the same entries are equal. `Map` and `Set` have no `Hash` in v1.

**The hash function.** `Map` uses `SipHash13` (keyed, DoS-resistant) through the streaming `Hash`/`Hasher` of `std/hash`, with the per-process seed and per-map key described there; `HashMap(K, V, Fnv1a64)` is the fast unkeyed choice for trusted keys.

## 8. Errors

- `AllocErr` (from `std/mem`) for `try_with_capacity`.
- Traps: `absent key` (`get`, `get_ref`, `get_mut`, `m[k] op= e`); allocation failure of `new`/`with_capacity`/`set`/`insert`/`reserve`/`get_or_insert`; capacity overflow.
- Diagnostics: E505 (key type without a `Hash` satisfaction, at the type expression `Map(K, V)` (Q156); `V` not `Copy` for `m[k]` reads, `K` not `Copy` for `Index`/`IndexRef`/`IndexMut` with a note suggesting `get(&k)`/`get_str(...)`; `K` without `StrKey` for the `*_str` methods), E001/E015 (a `^m` operation while a borrow from the map is live), E002 (use of `m` after `for x in m`), E013 (a `Map` inside `gc(...)`), E320 (a `Map` in an arena).

## 9. Safety and lowering

- `unsafe` surface: none public. Internally the table and entry buffers are `Vec`s plus index arithmetic; `std/map` needs `unsafe` only where it moves an entry out of the entry vector during `remove` and rehash. Invariants: every index slot is empty or names a live entry; the number of slots exceeds the entry count; an entry is dropped exactly once (by `Drop`, `clear`, or by being moved to the caller).
- Layout (reference, non-normative; the sketch of `examples/map.sc`): `struct { Vec(Entry(K, V)) entries; Vec(usize) index; uint64_t k0, k1; }` (entries in insertion order, tombstones marked, compaction as in §7) with open addressing and linear probing, growth by doubling at a load factor of three quarters. A conforming implementation may use any layout meeting §6 and §7.
- Growth and rehash are exclusive operations (`self: mut(...)`), so a borrow of an element across them is E015 (`language.md` §11.6). Rehash moves entries bitwise and drops nothing (`memory.md` §2a).
- The hash is computed by `H.keyed(k0, k1)`, `Hash(K).hash(H, &key, ^h)` and `finish` only; no C library function is involved (the seed read of `hash.md` Seeding happens once per process, and only where `HAS_ENTROPY`, so `std/map` is not binding-backed in the E214 sense). For GC-carrying `K`/`V` the tables come from traced storage (`std/vec` §8).
- Freestanding: needs an allocator (tier 2).

## 10. Examples

```
include(std/map.sc);                                  // Map, Set unqualified, as used below
use hash = include(std/hash.sc);
use text = include(std/str.sc);                       // text.String

struct Id { n: u32 }                                  // Hash(u32) is provided by std/hash; a user key type needs its own
satisfy Eq(Id) { /* ... */ }
fn hash_id(H: type, x: ref(Id), h: mut(H)) where hash.Hasher(H) { hash.Hash.hash(H, &x.n, h); }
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

fn lookup(m: ref(Map(text.String, i64)), name: str) -> i64 {
    if m.contains_str(name) { return m.get_str(name); }   // StrKey(String): looked up by str, nothing allocated (Q163)
    return 0;
}
```

## 11. Open questions

1. **L-map-1: where `Hash` is declared.** **Resolved (Q156):** `Hash` is declared in `std/hash` (Tier 1); `std/map` imports it, and `modules-and-tooling.md` §2 and `examples/map.sc` are updated.
2. **L-map-2: key equality through borrows.** **Resolved (Q140):** `PartialEq.equals` takes `ref(T)` operands, so `std/map` compares a stored key with a lookup key through borrows; every lookup takes `ref(K)` (Q163).
3. **L-map-3: orphan rule for `IntoIter(ref(a, Map(K, V)), ...)`.** **Resolved (Q138):** the head type is found by peeling `ref`/`mut`, so `std/map` writes these satisfactions.
4. **L-map-4: `Index*` key passing.** **Resolved (Q163):** the `Index*` rows keep value keys and need `Copy(K)` (E505 note suggests `get(&k)`/`get_str`); no borrowed-key `Index` row exists (H.2 overlap); non-`Copy` and text keys use the `ref(K)` and `*_str` methods.
5. **L-map-5: Q17.** §7. **Resolved (Q175):** insertion order, with tombstones and compaction, `swap_remove` for the unordered O(1) form, order-insensitive equality, no `Hash` for `Map`/`Set` in v1.
6. **L-map-6: hashing quality and seeding.** Who guarantees resistance to hash flooding: the `Hash(K)` satisfaction of each key type, or a per-map hasher chosen by `std/map`? Recommended: `std/hash` supplies a keyed default and `Map` carries no hasher state, keeping `Map(K, V)` a two-parameter type. **Resolved (Q175):** a per-table hasher type: `HashMap(K, V, H)` with the alias `Map(K, V) = HashMap(K, V, SipHash13)`, which keeps `Map` two-parameter; the table stores a key `(k0, k1)` (not a hasher), seeded as in `hash.md`, so the key type's `Hash` stays key-free.
7. **L-map-7: no automatic shrinking.** **Resolved (group C):** `shrink_to_fit` is provided (§6) with the same E015 rule. `remove` never shrinks.
