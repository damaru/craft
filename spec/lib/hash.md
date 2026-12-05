# std/hash: the `Hash` requirement, hashers, FNV-1a, SipHash and SHA-256

Date: 2026-12-05
Status: Candidate (proposal; this file is the only specification)
Tier: 1 (freestanding)
Anchor: none (`Hash(K)` is used by `std/map`, `spec/modules-and-tooling.md` §2 and `spec/examples/map.sc`; `Eq` is `spec/generics.md` §4)
Depends on: none
Replaces: no C99 facility (`<stdlib.h>` has no hashing); provides the digests that C programs usually take from third-party libraries

## Purpose and scope

`std/hash` declares the requirement that hashtable keys satisfy, a streaming `Hasher` requirement for incremental hashing, and three concrete algorithms:
- **FNV-1a (64-bit)**: tiny, unkeyed, for tables and checksums of trusted data.
- **SipHash-2-4 and SipHash-1-3**: keyed 64-bit pseudo-random functions, for tables that hash untrusted keys (HashDoS resistance) and for message authentication codes of short inputs.
- **SHA-256** (FIPS 180-4): a cryptographic digest, with a constant-time comparison.

All hashes are deterministic and independent of the target: the same bytes give the same value on every platform, run and version. Nothing here allocates.

Not here: HMAC, other digests (SHA-1, SHA-512, BLAKE), password hashing, CRC and Adler checksums, a hash of floats (floats have no `Eq`). The hash function and iteration order *of `Map`* are decided in `std/map` (language Q17); this module only fixes the key requirement and gives `Map` the primitives.

`std/hash` is not a cryptographic library beyond SHA-256's own definition: SHA-256 and the constant-time comparison are provided, but key management and protocols are out of scope.

## Import

```
use hash = include(std/hash.sc);
```

Qualified: `hash.Hash`, `hash.Hasher`, `hash.fnv1a64`, `hash.Sha256`. A `Hash` satisfaction is written `satisfy hash.Hash(K) { const hash = ...; }`.

## Types

```
pub struct Fnv1a64   { h: u64 }
pub struct SipHash24 { v0: u64, v1: u64, v2: u64, v3: u64, tail: u64, ntail: usize, len: u64 }
pub struct SipHash13 { v0: u64, v1: u64, v2: u64, v3: u64, tail: u64, ntail: usize, len: u64 }
pub struct Sha256    { h: [8]u32, buf: [64]u8, nbuf: usize, total: u64 }
```

All fields are private; each value is created by its `new`. All four are `Copy` (structural: every field is `Copy`), not owners, without `Drop`, `Send` and `Sync`, not GC-carrying, and plain C structs. Copying a hasher snapshots its state, so a prefix digest and a longer digest can share work; a copy of a *keyed* hasher also copies the key (see Safety). They are `Zeroable` only because their fields are; a zeroed value is a defined but meaningless state (every method accepts it and never traps), so use `new`.

## Requirements

```
pub requirement Hash(T: type) where Eq(T) {
    fn hash(x: ref(T)) -> u64;
    law consistent(a: ref(T), b: ref(T)) -> (holds(equals(a, b))) -> eq(u64, hash(a), hash(b));
}

pub requirement StrKey(K: type) where AsStr(K), Hash(K) {
    law hash_view(k: ref(K)) -> eq(u64, hash(k), hash(&K.as_str(k)));
    law eq_view(a: ref(K), b: ref(K)) -> eq(bool, equals(a, b), equals(&K.as_str(a), &K.as_str(b)));
}

pub requirement Hasher(H: type) {
    fn write(self: mut(H), data: []u8);
    fn finish(self: ref(H)) -> u64;
}
```

- **`Hash(T)`** is the key requirement of `std/map` (`Map(K, V)` needs `Hash(K)` and, through `Hash`, `Eq(K)`). The signature `hash(x: ref(T)) -> u64` and the prerequisite `where Eq(T)` are those of `spec/modules-and-tooling.md` §2 and `spec/examples/map.sc`. The law (the only one) says equal values hash equally; each satisfaction states `law consistent by test(sample(n))` or `by proof`. It does not say that unequal values hash differently, and nothing is promised about the distribution of the low bits beyond what each algorithm below states. `hash` is a pure function of the value (no per-run seed, no address): the same value hashes the same in every run, which is what keeps `Map` iteration order reproducible (language Q17). Calls are written `Hash.hash(&k)`.
- **`StrKey(K)`** (Q163) lets a hashtable look up a text-like key by a borrowed `str`: a key type `K` that satisfies `AsStr(K)` (`language.md` §4.3, Q139) and `Hash(K)` also promises that its `as_str()` view hashes and compares like the key (`hash_view`, `eq_view`). `Map.get_str`, `contains_str`, `remove_str` and the `Set` twins require it (`map.md` §6.3). It lives here because its laws mention `Hash` (so it is not a prelude requirement); `std/hash` is place 1 for it. `String` satisfies it in `std/str` by `law ... by test(sample(n))` (a `String` needs a drop, so the laws are tested rather than proved); a user string or path type opts in with `AsStr` plus `StrKey`. There is no identity case (`get(&k)` covers it), no blanket satisfaction and so no overlap. A type that breaks the laws gets wrong lookups only, caught by its own build's test run. The slice analogue `SliceKey(K, E)` is deferred (`OPEN-QUESTIONS.md` group C).
- **Invariant for owners (Q156):** an owner's hash equals the hash of its borrowed view: `Hash(String)` delegates to `str` through `as_str()`, and `Hash(Vec(T))` to `[]T` through `as_slice()`. A satisfaction for an owner that breaks this also breaks `StrKey`.
- **`Hasher(H)`**: `write` appends bytes to the running state (writing `a` then `b` is the same as writing their concatenation: `law` not stated, because it is a property of the algorithm tested by the conformance vectors); `finish` returns the 64-bit digest of everything written so far, without changing the state (so more bytes may follow). Object-safe (`H` only as receiver). Satisfied by `Fnv1a64`, `SipHash24`, `SipHash13`. `Sha256` is not a `Hasher`: its digest is 256 bits.

Satisfactions of `Hash` provided here: `i8`, `i16`, `i32`, `i64`, `u8`, `u16`, `u32`, `u64`, `isize`, `usize`, every `c_*` integer type, `bool` and `char`, each as `mix64(widen(x))` with the rule below (these types have `Eq` in the prelude, `spec/generics.md` §4). Also here (requirement's unit, place 1, Q156; the prelude gives these types content `Eq`, Q140): `str(a)` as `hash_str`; `[]T` and `[N]T` where `T` is `Hash` (an element-wise `combine` fold; whether a length is mixed in is L-hash-5); tuples per arity where each field is `Hash`; and `Option(T)`/`Result(T, E)` may be written here too. `String` is satisfied in `std/str` and `Vec(T)` in `std/vec`, each importing `std/hash`, by delegation to `str` and `[]T` (the invariant above). No others: floats have no `Eq`; plain enums and structs are provided by `std/derive` (`derive Hash` combines fields with `combine`). Tier check: `std/hash` imports nothing above Tier 1.

**`widen(x)`**: an unsigned integer is zero-extended to `u64`; a signed integer is sign-extended to `i64` and read as `u64` (two's complement); `bool` is 0 or 1; `char` is its scalar value. A value of a width that fits several types therefore hashes the same in each when it is non-negative: `hash(&5_u8) == hash(&5_u64)`. This also makes the hash of a `usize` the same on 32-bit and 64-bit targets.

## Functions

### Primitives

```
pub fn mix64(x: u64) -> u64
pub fn combine(seed: u64, h: u64) -> u64
pub fn hash_bytes(b: []u8) -> u64
pub fn hash_str(s: str) -> u64
```

- `mix64`: the SplitMix64 output finalizer, all operations modulo 2^64: `z = x; z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9; z = (z ^ (z >> 27)) * 0x94D049BB133111EB; return z ^ (z >> 31)`. A bijection on `u64`; good avalanche in the low and high bits; `mix64(0) == 0` (the one fixed point, which is why `Hash` for integers hashes `0` to `0`; `Map` must not use the raw value as an unmixed table index for zero keys anyway). It is the same finalizer as `std/rand`'s `SplitMix64` (`spec/rules.md` B.2, Q92).
- `combine(seed, h)`: order-dependent combination for aggregates: `seed ^ (h + 0x9E3779B97F4A7C15 + (seed << 6) + (seed >> 2))` modulo 2^64. `combine(combine(0, ha), hb)` differs from `combine(combine(0, hb), ha)` in general.
- `hash_bytes(b)`: `mix64(fnv1a64(b))`. `hash_str(s)`: `hash_bytes` of the bytes of `s` (no length prefix, no terminator). The two values `hash_bytes` and `hash_str` of the same bytes are equal.
- All O(1) or O(n) in the byte count, no allocation, never trap.

### FNV-1a

```
pub fn fnv1a64(b: []u8) -> u64
pub fn Fnv1a64.new() -> Fnv1a64
pub fn Fnv1a64.write(self: ^Fnv1a64, data: []u8)
pub fn Fnv1a64.finish(self: &Fnv1a64) -> u64
```

64-bit FNV-1a: offset basis `0xCBF29CE484222325`, prime `0x100000001B3`; for each byte `h = (h ^ byte) * prime` modulo 2^64; `finish` is `h` (no final mix). `fnv1a64(b)` is `new`, one `write`, `finish`. These are the constants and the algorithm that `spec/rules.md` B.2 uses to derive per-law streams for `sample(n)`. Not keyed and weak against adversarial input; do not use it for untrusted keys. Conformance: `fnv1a64("")` is `0xCBF29CE484222325`, `fnv1a64("a")` is `0xAF63DC4C8601EC8C`, `fnv1a64("foobar")` is `0x85944171F73967E8`. Satisfies `Hasher`.

### SipHash

```
pub fn SipHash24.new(k0: u64, k1: u64) -> SipHash24
pub fn SipHash24.from_key(key: [16]u8) -> SipHash24
pub fn SipHash24.write(self: ^SipHash24, data: []u8)
pub fn SipHash24.finish(self: &SipHash24) -> u64
pub fn siphash24(k0: u64, k1: u64, data: []u8) -> u64
```

and the same five operations on `SipHash13` (`SipHash13.new`, `from_key`, `write`, `finish`, `siphash13`). SipHash-c-d of Aumasson and Bernstein: 128-bit key `(k0, k1)` (`from_key` reads the 16 bytes as two little-endian `u64`, first `k0`), initial state `v0 = k0 ^ 0x736F6D6570736575`, `v1 = k1 ^ 0x646F72616E646F6D`, `v2 = k0 ^ 0x6C7967656E657261`, `v3 = k1 ^ 0x7465646279746573`; the message is processed in 8-byte little-endian words `m` (`v3 ^= m`, `c` SipRounds, `v0 ^= m`); the last block is `(len mod 256) << 56` or-ed with the remaining bytes; finalisation `v2 ^= 0xFF` then `d` SipRounds and result `v0 ^ v1 ^ v2 ^ v3`, with `(c, d)` equal to `(2, 4)` or `(1, 3)`. `write` may be called with any chunking; the result depends only on the concatenation. `finish` does not modify the state. Conformance (SipHash-2-4, key bytes `00 01 ... 0F`): the empty message gives `0x726FDB47DD0E0E31`, the one-byte message `00` gives `0x74F839C593DC67FD`. SipHash-2-4 is the recommended keyed hash; SipHash-1-3 is faster and weaker (use only for hashtables). Both satisfy `Hasher`. The key must be secret and random (`std/rand` with an `EntropySource`) to resist HashDoS; with a fixed key the function is a plain deterministic hash.

### SHA-256

```
pub fn Sha256.new() -> Sha256
pub fn Sha256.update(self: ^Sha256, data: []u8)
pub fn Sha256.finish(self: Sha256) -> [32]u8
pub fn Sha256.reset(self: ^Sha256)
pub fn sha256(data: []u8) -> [32]u8
```

FIPS 180-4 SHA-256. `update` appends `data` (any chunking gives the same digest); it **traps** if the total length would exceed 2^61 - 1 bytes (the 2^64 - 1 bit limit of the algorithm). `finish` takes the state by value (a copy, since `Sha256` is `Copy`), pads and returns the 32-byte digest in the standard big-endian byte order; the caller's own state is unchanged, so a running digest can be forked. `reset` is `*self = Sha256.new()`. `sha256(data)` is the one-shot form. Time O(n) for n bytes, 64-byte block steps, 108 bytes of state, no allocation. Conformance: `sha256("")` is `e3b0c442 98fc1c14 9afbf4c8 996fb924 27ae41e4 649b934c a495991b 7852b855` and `sha256("abc")` is `ba7816bf 8f01cfea 414140de 5dae2223 b00361a3 96177a9c b410ff61 f20015ad` (hexadecimal, byte order as printed). The hexadecimal text of a digest is `std/encoding`'s `hex_encode`.

### Hasher helpers

```
pub fn write_u8(H: type, h: ^H, v: u8) where Hasher(H)
pub fn write_u32(H: type, h: ^H, v: u32) where Hasher(H)
pub fn write_u64(H: type, h: ^H, v: u64) where Hasher(H)
pub fn write_str(H: type, h: ^H, s: str) where Hasher(H)
pub fn hash_with(H: type, h: H, data: []u8) -> u64 where Hasher(H)
```

`write_u32` and `write_u64` write the value as 4 or 8 little-endian bytes (so the hash does not depend on target endianness); `write_u8` writes one byte. `write_str` writes the bytes of `s` followed by the single byte `0xFF`, so that the concatenation of two strings written one after another is not confused with one longer string (`"ab","c"` differs from `"a","bc"`). `hash_with(h, data)` writes `data` into `h` (taken by value) and returns `finish`. Each is O(bytes), no allocation, no traps.

### Constant-time comparison

```
pub fn ct_eq(a: []u8, b: []u8) -> bool
```

True when `a.len == b.len` and all bytes are equal. For equal lengths the running time and memory access pattern do not depend on the contents (no early exit; the byte differences are or-ed together). Different lengths return false at once (lengths are public). Use it to compare digests and MACs; do not compare secrets with a hand-written loop. **(new, Q172)** Semantics are `a == b` on the bytes, and lengths are public. The guarantee is **best effort**, nothing is promised about timing: `ct_eq` is a libsafec C function (`sc_ct_eq`) that uses no data-dependent branch, early exit or table lookup, accumulates the byte differences in a `volatile` accumulator (or behind an optimisation barrier), lives in its own translation unit that is excluded from link-time optimisation, and is never inlined into SafeC output; the build report lists "constant time: best effort" for a program that uses it (L-hash-4).

## Errors

None. No function returns a `Result`. Traps: `Sha256.update` past 2^61 - 1 total bytes. Diagnostics raised by misuse: E505 (a type without `Hash(T)` used as a `Map` key, a type without `Eq` in a `Hash` satisfaction, a float key), E506 (a second `Hash` satisfaction for a type already covered), E300.

## Safety

All public functions are safe. `unsafe` is used only internally, to read a byte view as aligned words (`raw_ptr`) where the loop is proven in range; every read has an in-range byte offset and unaligned loads are composed from bytes, never cast. Algorithm state is plain data; there are no pointers, so no `unsafe satisfy` is needed (`Send` and `Sync` are structural).

Secret hygiene: `SipHash*` copies and `Sha256` states contain key material or message residue, and SafeC has no "secure erase". A program that cares must overwrite the struct (`*h = SipHash24.new(0, 0)`) and accept that the C compiler may elide dead stores (L-hash-4).

## C lowering and platform

- Pure C99: `uint64_t`/`uint32_t` arithmetic with explicit shifts and rotates (`(x << r) | (x >> (64 - r))` with `r` never 0 or 64, so no C shift UB); words are assembled from bytes, so the result is independent of target endianness and alignment.
- `usize` values are widened to `uint64_t` before hashing (`widen`), so `hash(&n)` of a `usize` is the same on all targets for values both can hold.
- Freestanding: no library calls; no dependence on the C library.
- Instantiations of the generic helpers are `static` per unit (Q71). The `Hash` satisfactions are plain functions with external mangled names (`spec/language.md` §6.8).

## Examples

```
use hash = include(std/hash.sc);

struct Key { id: u32, name: str(static) }

fn Key.hash(x: &Key) -> u64 {
    return hash.combine(Hash.hash(&x.id), hash.hash_str(x.name));
}
// satisfy Eq(Key) { ... } is required first (prerequisite)
satisfy hash.Hash(Key) { const hash = Key.hash; law consistent by test(sample(10000)); }

fn main() -> i32 {
    const msg: [3]u8 = [97, 98, 99];
    const d = hash.sha256(msg[..]);                     // 32-byte digest
    var hasher = hash.SipHash24.new(0x0706050403020100, 0x0f0e0d0c0b0a0908);
    hash.write_u32(^hasher, 7);
    hash.write_str(^hasher, "key");
    const tag = hasher.finish();
    return if hash.ct_eq(d[..], d[..]) && tag != 0 { 0 } else { 1 };
}
```

## Open questions

- **L-hash-1** (conflict with language documents). **Resolved (Q140):** the prelude gives `str`, slices, arrays, tuples, `Option` and `Result` content `PartialEq`/`Eq` (`spec/generics.md` §4), so `Map(str, V)`, `Map(String, V)` and `Set(str)` satisfy `Hash`; the `Hash` satisfactions for them are written here and in `std/str`/`std/vec`.
- **L-hash-2** (conflict between `stdlib.md` and `modules-and-tooling.md`). **Resolved (Q156):** `Hash` is declared in `std/hash`; `modules-and-tooling.md` §2 says `std/map` imports it, and `examples/map.sc` drops its declaration and uses `include(std/hash.sc)`.
- **L-hash-3.** Keyed hashing for `Map`. `Hash.hash(x) -> u64` has no seed, so a `Map` cannot be made HashDoS-resistant by the key type. Options: the `Map` constructor takes a `Hasher` factory and a `HashInto(T)` requirement (`fn hash_into(H, x: &T, h: ^H)`); or `Hash` stays unkeyed and `Map` post-mixes with a per-map secret (`mix64(hash ^ key)`). Recommendation: the second (no change to user satisfactions): `Map` applies a per-map `SipHash`-derived finaliser when it was created with `Map.new_keyed(k0, k1)`; decide in `std/map` with Q17.
- **L-hash-4.** Constant-time and secure erase are best effort in portable C99 (no way to forbid the compiler from optimising). Options: leave as documented; or implement via a libsafec C file compiled with a barrier. Recommendation: libsafec C implementation with a compiler barrier, behind the same signatures. **Resolved (Q172):** `ct_eq` is a libsafec C implementation as the recommendation says (no data-dependent branch, early exit or table lookup; `volatile` accumulator or barrier; own translation unit excluded from LTO), documented and reported as "constant time: best effort", with no timing promise; secure erase stays unprovided.
- **L-hash-5.** Hash of `Option(T)`, tuples, arrays and slices as generic satisfactions `satisfy(T: type) Hash(Option(T)) where Hash(T)`: the `Eq` they need now exists (Q140, L-hash-1 resolved); still open is the decision on length prefixing for slices (this file's `hash_bytes` has none).
- **L-hash-6.** Distribution of `mix64` for sequential integer keys is excellent, but `mix64(0) == 0` could surprise a table that uses `hash % cap`; a nonzero fixed point would need a different finalizer (for example hashing `x + gamma`). Recommendation: keep SplitMix64's finalizer unchanged for consistency with `std/rand` and document it.
