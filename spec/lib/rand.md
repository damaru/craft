# std/rand: deterministic pseudo-random generators and entropy seeding

Date: 2026-12-05
Status: Candidate (proposal; this file is the only specification)
Tier: 1 (generators, distributions and the entropy interface); the OS entropy source is `std/os`'s `OsEntropy`, a binding-backed item of a Tier 2 module (Q171)
Anchor: none (the `sample(n)` generator of `spec/rules.md` B.2, Q92 is normative for the checker; this module's `SplitMix64` is defined to produce the same stream)
Depends on: `std/hash` (`mix64`, `fnv1a64`), `std/slice` (`swap_at`), `std/error` (the `Error` requirement)
Replaces: `<stdlib.h>` `rand`, `srand`, `RAND_MAX`

## Purpose and scope

`std/rand` provides reproducible pseudo-random number generators and the operations built on them (bounded integers, floats in `[0, 1)`, booleans, bytes, shuffling, choosing). Every generator is a plain value: there is **no global state**, no hidden seeding, no locale and no `errno`, so, unlike `rand()`/`srand()`, programs are reproducible, thread-safe by construction and testable. The same seed gives the same sequence on every target and every version of the module (the algorithms below are normative).

Seeding from the operating system is split in two (see §Seeding): this module defines the *interface* `EntropySource` and the functions that turn entropy into a generator, which need nothing but bytes; the *source* that reads the OS (`getrandom`, `arc4random`, `BCryptGenRandom`, `/dev/urandom`) is `std/os`'s `OsEntropy` (a binding-backed item, Q171). A freestanding target supplies its own `EntropySource` (a hardware RNG register, a boot seed, a test vector).

**Not cryptographically secure.** `SplitMix64` and `Pcg32` are statistical generators: their state can be recovered from a few outputs. Never derive keys, tokens, nonces or session identifiers from them. Use an `EntropySource` directly (or a future `std/crypto`). Not provided: CSPRNGs, distributions other than uniform (normal, exponential, ...), `rand_r`, random-number thread-local state.

## Import

```
use rand = include(std/rand.sc);
```

Names are qualified: `rand.SplitMix64`, `rand.Pcg32`, `rand.Rng`, `rand.below_u64`, `rand.shuffle_slice`, ...

## Types

```
pragma(no_copy) pub struct SplitMix64 { s: u64 }
pragma(no_copy) pub struct Pcg32      { state: u64, stream: u64 }
pub enum   EntropyErr { Unavailable, Failed }
```

- **`SplitMix64`** and **`Pcg32`**: private fields; created by `new`/`from_entropy`. Both are declared `pragma(no_copy)` (Q184, `language.md` §3.1, §9.8): **not `Copy`**, so a generator is move-only and `var b = a;` moves the stream instead of duplicating it. They are not owners and have no `Drop` (the pragma implies none), are `Send` and `Sync` (a generator is used through `^g`, so there is no shared mutation), not GC-carrying, and plain C structs (`uint64_t` fields). `split` is the fork: it derives an independent generator from the stream; there is no way to replay a stream from a copy, so a test that wants a replay creates the generator again from the same seed (`new(seed)`, `for_name`). Zero state is a valid state for `SplitMix64`; for `Pcg32` `new` stores the `stream` and every step computes the odd increment `(stream << 1) | 1`, so every state, including a zeroed one, is valid (L-rand-4).
- **`EntropyErr`**: `Unavailable` (no source on this system or the interface is not yet ready) and `Failed` (the source reported an error). A plain enum: `Copy`, `Zeroable` (zero is `Unavailable`), `Send`, `Sync`; satisfies `Error` (`message` returns `"entropy source unavailable"` or `"entropy source failed"`, `str(static)`).

## Requirements

```
pub requirement Rng(R: type) {
    fn next_u32(self: mut(R)) -> u32;
    fn next_u64(self: mut(R)) -> u64;
}

pub requirement EntropySource(E: type) {
    fn fill(self: mut(E), buf: ^[]u8) -> Result(void, EntropyErr);
}
```

- **`Rng(R)`**: `next_u32` and `next_u64` advance the generator and return the next 32 or 64 uniformly distributed bits. Their relationship is fixed by the generator, not by the requirement. Object-safe (`R` only as receiver), so `dyn_mut(a, Rng)` can be passed where code must not be generic over the generator. No laws: randomness quality is not a proposition of the proof language (and floats and tests of distributions are outside `by proof`, `spec/rules.md` C.5).
- **`EntropySource(E)`**: `fill` overwrites **every** byte of `buf` with fresh unpredictable bytes or returns an error, in which case the content of `buf` is unspecified. It may block (a hosted source may wait for the pool); a blocking source documents that it is a cancellation point (`spec/concurrency.md` §4).

Satisfactions provided here: `Rng(SplitMix64)` and `Rng(Pcg32)`. `std/os` provides `EntropySource(OsEntropy)` (L-rand-1).

## Generators

### SplitMix64

```
pub fn SplitMix64.new(seed: u64) -> SplitMix64
pub fn SplitMix64.for_name(seed: u64, name: str) -> SplitMix64
pub fn SplitMix64.from_entropy(E: type, src: ^E) -> Result(SplitMix64, EntropyErr) where EntropySource(E)
pub fn SplitMix64.next_u64(self: ^SplitMix64) -> u64
pub fn SplitMix64.next_u32(self: ^SplitMix64) -> u32
pub fn SplitMix64.split(self: ^SplitMix64) -> SplitMix64
```

State `s` is a `u64`, all arithmetic modulo 2^64.
- `new(seed)`: `s = seed` (any value is valid, including 0).
- `next_u64`: `s = s + 0x9E3779B97F4A7C15; z = s; z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9; z = (z ^ (z >> 27)) * 0x94D049BB133111EB; return z ^ (z >> 31)`. This is exactly `next()` of the checker's generator in `spec/rules.md` B.2 (Q92), and the finalizer is `std/hash`'s `mix64`, so `next_u64() == mix64(s_after_add)`.
- `next_u32`: the high 32 bits of `next_u64` (`(next_u64() >> 32) as u32`).
- `for_name(seed, name)`: the stream of one test obligation: `new(seed ^ fnv1a64(bytes of name))`, with `fnv1a64` the 64-bit FNV-1a of `std/hash` (the derivation `spec/rules.md` B.2 specifies for `by test(sample(n))`; `seed` is the build seed `0x5AFEC0DE5AFEC0DE` unless `--test-seed` gives another). A tool that reruns tests (`spec/rules.md` B.2) can use this module.
- `split()`: a new, independent generator `SplitMix64.new(self.next_u64())`. The two streams do not overlap in practice and each stays reproducible.
- Period 2^64, one `u64` of state, ~4 simple operations per output; passes BigCrush. Conformance vector (reference implementation, seed 0): `next_u64` yields `0xE220A8397B1DCDAF`, `0x6E789E6AA1B965F4`, `0x06C45D188009454F`.

### PCG32

```
pub fn Pcg32.new(seed: u64, stream: u64) -> Pcg32
pub fn Pcg32.from_entropy(E: type, src: ^E) -> Result(Pcg32, EntropyErr) where EntropySource(E)
pub fn Pcg32.next_u32(self: ^Pcg32) -> u32
pub fn Pcg32.next_u64(self: ^Pcg32) -> u64
```

PCG-XSH-RR 64/32 (O'Neill), modulo 2^64.
- `new(seed, stream)`: `state = 0; self.stream = stream;` then one step, `state = state + seed`, one more step. A *step* is `state = state * 6364136223846793005 + inc` with `inc = (stream << 1) | 1` computed from the stored `stream`. Different `stream` values give independent sequences (2^63 streams).
- `next_u32`: `inc = (stream << 1) | 1; old = state; state = old * 6364136223846793005 + inc; xs = (((old >> 18) ^ old) >> 27) as u32; rot = (old >> 59) as u32; return (xs >> rot) | (xs << ((32 - rot) & 31))`, with the shift left done in `u32` modulo 2^32.
- `next_u64`: `hi = next_u32(); lo = next_u32(); return (hi as u64) << 32 | lo as u64`.
- Period 2^64 per stream, 16 bytes of state. Conformance vector (the published PCG reference demo): `Pcg32.new(42, 54)` yields `0xA15C02B7`, `0x7B47F409`, `0xBA1D3330`, `0x83D2F293`, `0xBFA4784B`, `0xCBED606E`.

## Derived operations

All are free functions generic over any `Rng`. They are deterministic functions of the generator's output, with the exact algorithms below (so a program's output is reproducible), never allocate, and never fail except for the stated contract traps.

```
pub fn next_bool(R: type, r: ^R) -> bool where Rng(R)
pub fn next_f64(R: type, r: ^R) -> f64 where Rng(R)
pub fn next_f32(R: type, r: ^R) -> f32 where Rng(R)
pub fn below_u64(R: type, r: ^R, n: u64) -> u64 where Rng(R) requires(n > 0)
pub fn range_i64(R: type, r: ^R, lo: i64, hi: i64) -> i64 where Rng(R) requires(lo < hi)
pub fn fill_bytes(R: type, r: ^R, buf: ^[]u8) where Rng(R)
pub fn shuffle_slice(R: type, T: type, r: ^R, s: ^[]T) where Rng(R)
pub fn choose(R: type, T: type, a: lifetime, r: ^R, s: slice(a, T)) -> Option(ref(a, T)) where Rng(R)
```

- `next_bool`: the low bit of `next_u32()`.
- `next_f64`: `(next_u64() >> 11) as f64 * 2^-53` (uniform on the 2^53 multiples of 2^-53 in `[0, 1)`; never 1.0). `next_f32`: `(next_u32() >> 8) as f32 * 2^-24`. Both conversions are exact. Floats are outside `by proof` (`spec/rules.md` C.5).
- `below_u64(n)`: an unbiased uniform integer in `[0, n)` by Lemire's multiply-and-reject method: `t = (0 - n) % n` (modulo 2^64: the rejection threshold `2^64 mod n`); loop: `x = next_u64(); (hi, lo) = the 128-bit product x * n; if lo >= t { return hi }` repeat. The 128-bit product is computed from 32-bit limbs (no `__int128`), so the result is identical on every target. Expected `< 2` draws; **traps** when `n == 0`.
- `range_i64(lo, hi)`: `lo + (below_u64(hi - lo) as i64)` where `hi - lo` is computed in `u64` modulo 2^64 (correct for the full `i64` range); half-open, **traps** when `lo >= hi`.
- `fill_bytes(buf)`: successive `next_u64()` words written as 8 little-endian bytes each; a last partial word contributes its low bytes. An empty `buf` draws nothing.
- `shuffle_slice(s)` (named `shuffle_slice` because `shuffle` is reserved by Q204 for a future SIMD primitive): the Fisher-Yates shuffle from the end: for `i` from `s.len - 1` down to 1, `j = below_u64(i + 1) as usize` and `swap_at(s, i, j)` (via `std/slice`). Uniform over all permutations if the generator is. A slice of fewer than 2 elements draws nothing. No `Copy` is needed; move-only elements are permuted by swaps.
- `choose(s)`: `None` for an empty `s`, else `Some(&s[below_u64(s.len)])` (one draw). Shared view of the element, lifetime `a`.

Complexity: O(1) expected for scalar draws, O(n) for `fill_bytes` and `shuffle`.

## Seeding from entropy

```
pub fn seed_u64(E: type, src: ^E) -> Result(u64, EntropyErr) where EntropySource(E)
pub fn seed_bytes(E: type, src: ^E, buf: ^[]u8) -> Result(void, EntropyErr) where EntropySource(E)
```

`seed_u64` fills 8 bytes through `src.fill` and reads them as a little-endian `u64`; `seed_bytes` is `src.fill(buf)`. `SplitMix64.from_entropy` is `seed_u64` then `SplitMix64.new`; `Pcg32.from_entropy` draws 16 bytes (seed then stream, each a little-endian `u64`) and calls `Pcg32.new`. An `EntropyErr` is returned, never a weak seed: there is no fallback to the clock or an address. The functions block exactly as the source blocks.

**The split between tiers.** Tier 1 (this module, freestanding): the generators, the derived operations, `EntropySource`, `seed_*` and `from_entropy`. binding-backed (`std/os`, Tier 2): `pub struct OsEntropy` (a zero-state struct) with `satisfy rand.EntropySource(OsEntropy)`, declared in `os.md` §6.7 under the capability `HAS_ENTROPY`, implemented with `getrandom(2)` (Linux), `arc4random_buf` (BSD, macOS), `BCryptGenRandom` (Windows) or `/dev/urandom` as the last resort; where `HAS_ENTROPY` is false it is not declared (E200), and it returns `Failed` on a platform error. `std/os` therefore depends on `std/rand` and not the reverse, so `std/rand` stays usable on freestanding targets and C99 has nothing to link for it. A freestanding program writes its own small `satisfy rand.EntropySource(MyHwRng)`.

## Errors

`EntropyErr` (above). Contract traps: `below_u64` with `n == 0`; `range_i64` with `lo >= hi`. Diagnostics raised by misuse: E505 (a type without `Rng` or `EntropySource` passed to a generic function), E300, E001 (two uses of one `^g` at once).

## Safety

All functions are safe: pure integer arithmetic on private state; no `unsafe`, no `unsafe satisfy`. The only invariant is arithmetic modulo 2^64 (wrapping is the language's integer behaviour, `spec/language.md` §4.1, so there is no overflow UB). `shuffle` uses `swap_at`, which traps on out-of-range, but its indices are in range by construction. Entropy buffers filled by a source are plain bytes (no invalid bit patterns for `u8`).

## C lowering and platform

Pure C99 on `uint64_t`/`uint32_t`; `<<` counts are in range (`rot` is masked, so no shift by the type width). No library calls, no `rand`/`srand`, no `time(NULL)`, no static state: freestanding and re-entrant. The 128-bit product of `below_u64` uses four 32x32 -> 64 multiplications. The module never calls `std/os` or any system interface.

## Examples

```
use rand = include(std/rand.sc);
use os   = include(std/os.sc);

fn main() -> i32 {
    var g = rand.SplitMix64.new(42);                  // reproducible
    const die = rand.below_u64(^g, 6) + 1;            // 1..6
    var deck: [5]u8 = [1, 2, 3, 4, 5];
    rand.shuffle_slice(^g, ^deck[..]);
    const pick = rand.choose(^g, deck[..]);           // Option(ref(u8))

    var ent = os.OsEntropy{};                         // OS seeding (binding-backed)
    var h = rand.Pcg32.from_entropy(^ent) or else (e) { return 1; };
    const coin = rand.next_bool(^h);
    return (die as i32) + (if coin { 1 } else { 0 });
}
```

## Open questions

- **L-rand-1.** Placement and coordination of OS entropy. `spec/lib/fs.md` says `fs.temp_dir.create` takes a random suffix from "OS entropy, `std/rand`"; this module says `std/os`'s `OsEntropy` supplies it. Options: (a) `OsEntropy` in `std/os` (this file); (b) a separate file `std/rand_os`; (c) put it in `std/rand` guarded by `std/target` conditions, which breaks "Tier 1 = no OS". Recommendation: (a); `std/os` must declare `OsEntropy` and `std/fs` must use `os.OsEntropy` with `rand.seed_u64`. Resolved in consistency pass: `os.md` §6.7 declares `OsEntropy` (capability `target.HAS_ENTROPY`, binding function `sc_os_entropy`) and `fs.md` `TempDir.create` names it.
- **L-rand-2.** Whether the generators should be `Copy`. Structural `Copy` makes `var b = a;` clone a stream silently. There is no way to opt a plain struct out of `Copy` (`spec/language.md` §9.8). Options: accept and document; or make the state private behind an `own` handle (allocation, not Tier 1); or add a language-level `!Copy` marker. Recommendation: accept and document; `split()` is the supported fork. **Resolved (Q184):** the generators are `pragma(no_copy)` (the language-level marker), so they are move-only, and `split()` is the fork.
- **L-rand-3.** **Resolved (group C):** two algorithms (SplitMix64, PCG32) in v1. Algorithm set. Provided: SplitMix64 (needed by `rules.md` B.2) and PCG32. Candidates: xoshiro256**, ChaCha20 (a CSPRNG, would need `std/crypto`), a `Rng` adapter for `dyn_mut`. Recommendation: keep the two for v1.
- **L-rand-4.** **Resolved (group C):** store `stream` and compute `inc = (stream << 1) | 1` at each step. `Pcg32` stores `{ state, stream }` and computes `inc = (stream << 1) | 1` at each step, so every state (including a zeroed value) is valid and the former zero-increment hazard does not exist; the stream in `new` is unchanged.
- **L-rand-5.** **Resolved (group C):** the conformance suite verifies the vectors against an independent implementation before approval. The conformance vectors for `SplitMix64` and `Pcg32` are taken from the public reference implementations; the conformance suite must verify them against an independent implementation before this file is approved.
- **L-rand-6.** **Resolved (group C):** no generic `range(T)`; other widths are casts (C26). `range_i64` and `below_u64` cover `u64`/`i64`; other widths are `as` casts of those results. A generic `range(T)` needs an integer-width requirement not in the prelude (compare L-math-5). Recommendation: leave to the caller.
- **L-rand-7.** **Resolved (Q161):** `T{}` is the field-less struct literal of the unit struct `struct T {}`, with a one-byte C lowering (`spec/language.md` §4.3a, Q146). The assumption was: syntax `os.OsEntropy{}` for a field-less struct literal is assumed to be valid (`spec/grammar.md` allows `struct_decl` with an empty `field_list`, and `postfix "{" [ field_init_list ] "}"`); confirm that an empty struct is allowed and has a defined C layout (C99 has no empty struct; `[0]T` rules of `spec/language.md` §4.3 suggest a one-byte placeholder).
