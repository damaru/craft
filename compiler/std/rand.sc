// ============================================================================
// STATUS: EARLY DRAFT — verified with `safec check` only (NOT runtime-tested).
// This file MUST be reviewed, audited (especially SplitMix64/Pcg32 output
// vectors and Lemire bounded-range unbiasedness), and runtime-tested in M6.
//
// Spec:         spec/lib/rand.md
// Bindings:     none (Tier 1, freestanding; OS entropy is std/os.OsEntropy)
// Revisit for:  M6 runtime tests; M7 contracts, laws, and theorems.
//
// REVISIT-M7-RULES:
//   - below_u64: requires(n > 0); ensures((v) => v < n);
//     rejection loop termination by assume("rejection sampling terminates a.s.").
//   - range_i64: requires(lo < hi); ensures((v) => lo <= v && v < hi).
//   - SplitMix64 constants must match spec/rules.md §B.2 verbatim.
// ============================================================================

use error = include(std/error.sc);
use hash = include(std/hash.sc);
use sl = include(std/slice.sc);

const SM_INC: u64 = 0x9e3779b97f4a7c15;
const PCG_MUL: u64 = 6364136223846793005;

pub enum EntropyErr {
    Unavailable,
    Failed,
}

pub fn EntropyErr.message(a: lifetime, self: ref(a, EntropyErr)) -> str(a) {
    match *self {
        EntropyErr.Unavailable => { return "entropy source unavailable"; }
        EntropyErr.Failed      => { return "entropy source failed"; }
    }
}

satisfy error.Error(EntropyErr) {
    const message = EntropyErr.message;
}

pub requirement Rng(R: type) {
    fn next_u64(self: ^R) -> u64;
    fn next_u32(self: ^R) -> u32;
}

pub requirement EntropySource(E: type) {
    fn fill(self: ^E, dst: ^[]u8) -> Result(void, EntropyErr);
}

pub fn seed_bytes(E: type, src: ^E, buf: ^[]u8) -> Result(void, EntropyErr) where EntropySource(E) {
    return src.fill(buf);
}

pub fn seed_u64(E: type, src: ^E) -> Result(u64, EntropyErr) where EntropySource(E) {
    var b: [8]u8;
    match src.fill(^b[0..8]) {
        Err(e) => { return Err(e); }
        Ok(_) => {
            const v: u64 = (b[0] as u64)
                         | ((b[1] as u64) << 8)
                         | ((b[2] as u64) << 16)
                         | ((b[3] as u64) << 24)
                         | ((b[4] as u64) << 32)
                         | ((b[5] as u64) << 40)
                         | ((b[6] as u64) << 48)
                         | ((b[7] as u64) << 56);
            return Ok(v);
        }
    }
}

// ---- SplitMix64 (Q184: pragma(no_copy)) ----

pragma(no_copy)
pub struct SplitMix64 {
    state: u64,
}

pub fn SplitMix64.new(seed: u64) -> SplitMix64 {
    return SplitMix64 { state: seed };
}

pub fn SplitMix64.for_name(seed: u64, name: str) -> SplitMix64 {
    return SplitMix64 { state: seed ^ hash.hash_str(name) };
}

pub fn SplitMix64.from_entropy(E: type, src: ^E) -> Result(SplitMix64, EntropyErr) where EntropySource(E) {
    match seed_u64(src) {
        Err(e) => { return Err(e); }
        Ok(s) => { return Ok(SplitMix64.new(s)); }
    }
}

pub fn SplitMix64.next_u64(self: ^SplitMix64) -> u64 {
    self.state = self.state + SM_INC;
    return hash.mix64(self.state);
}

pub fn SplitMix64.next_u32(self: ^SplitMix64) -> u32 {
    return (self.next_u64() >> 32) as u32;
}

pub fn SplitMix64.split(self: ^SplitMix64) -> SplitMix64 {
    return SplitMix64.new(self.next_u64());
}

satisfy Rng(SplitMix64) {
    const next_u64 = SplitMix64.next_u64;
    const next_u32 = SplitMix64.next_u32;
}

// ---- Pcg32 (Q184: pragma(no_copy)) ----

pragma(no_copy)
pub struct Pcg32 {
    state: u64,
    inc: u64,
}

pub fn Pcg32.new(seed: u64, stream: u64) -> Pcg32 {
    var p: Pcg32 = Pcg32 { state: 0, inc: (stream << 1) | 1 };
    const _ = p.next_u32();
    p.state = p.state + seed;
    const _ = p.next_u32();
    return p;
}

pub fn Pcg32.from_entropy(E: type, src: ^E) -> Result(Pcg32, EntropyErr) where EntropySource(E) {
    var b: [16]u8;
    match src.fill(^b[0..16]) {
        Err(e) => { return Err(e); }
        Ok(_) => {
            const s0: u64 = (b[0] as u64) | ((b[1] as u64) << 8) | ((b[2] as u64) << 16) | ((b[3] as u64) << 24)
                          | ((b[4] as u64) << 32) | ((b[5] as u64) << 40) | ((b[6] as u64) << 48) | ((b[7] as u64) << 56);
            const s1: u64 = (b[8] as u64) | ((b[9] as u64) << 8) | ((b[10] as u64) << 16) | ((b[11] as u64) << 24)
                          | ((b[12] as u64) << 32) | ((b[13] as u64) << 40) | ((b[14] as u64) << 48) | ((b[15] as u64) << 56);
            return Ok(Pcg32.new(s0, s1));
        }
    }
}

pub fn Pcg32.next_u32(self: ^Pcg32) -> u32 {
    const oldstate: u64 = self.state;
    self.state = oldstate * PCG_MUL + self.inc;
    const xorshifted: u32 = (((oldstate >> 18) ^ oldstate) >> 27) as u32;
    const rot: u32 = (oldstate >> 59) as u32;
    return (xorshifted >> rot) | (xorshifted << ((0 - rot) & 31));
}

pub fn Pcg32.next_u64(self: ^Pcg32) -> u64 {
    const hi: u64 = self.next_u32() as u64;
    const lo: u64 = self.next_u32() as u64;
    return (hi << 32) | lo;
}

pub fn Pcg32.split(self: ^Pcg32) -> Pcg32 {
    const s: u64 = self.next_u64();
    const st: u64 = self.next_u64();
    return Pcg32.new(s, st);
}

satisfy Rng(Pcg32) {
    const next_u64 = Pcg32.next_u64;
    const next_u32 = Pcg32.next_u32;
}

// ---- Generic RNG helpers ----

pub fn next_bool(R: type, r: ^R) -> bool where Rng(R) {
    return (r.next_u64() & 1) != 0;
}

pub fn next_f64(R: type, r: ^R) -> f64 where Rng(R) {
    const top53: u64 = r.next_u64() >> 11;
    return (top53 as f64) * (1.0 / 9007199254740992.0);
}

pub fn next_f32(R: type, r: ^R) -> f32 where Rng(R) {
    const top24: u32 = r.next_u32() >> 8;
    return (top24 as f32) * (1.0 / 16777216.0);
}

// TODO(M7-RULES): Revisit in M7:
//   requires(n > 0)
//   ensures((v) => v < n)
//   rejection loop termination by assume("rejection sampling terminates a.s.")
pub fn below_u64(R: type, r: ^R, n: u64) -> u64 where Rng(R) {
    if n == 0 {
        trap("rand.below_u64: n must be > 0");
    }
    const zone: u64 = ((0 as u64) - n) % n;
    while true {
        const x: u64 = r.next_u64();
        if x >= zone {
            return x % n;
        }
    }
}

// TODO(M7-RULES): Revisit in M7:
//   requires(lo < hi)
//   ensures((v) => lo <= v && v < hi)
pub fn range_i64(R: type, r: ^R, lo: i64, hi: i64) -> i64 where Rng(R) {
    if lo >= hi {
        trap("rand.range_i64: lo must be < hi");
    }
    const span: u64 = (hi as u64) - (lo as u64);
    const off: u64 = below_u64(r, span);
    return ((lo as u64) + off) as i64;
}

pub fn fill_bytes(R: type, r: ^R, buf: ^[]u8) -> void where Rng(R) {
    var i: usize = 0;
    while i < buf.len {
        var w: u64 = r.next_u64();
        var k: usize = 0;
        while k < 8 && i < buf.len {
            buf[i] = (w & 0xff) as u8;
            w = w >> 8;
            i = i + 1;
            k = k + 1;
        }
    }
}

// TODO(SI-Q204): spec/lib/rand.md names this `shuffle`, which conflicts with
// Q204's reserved primitive name `shuffle` (E209). Named `shuffle_slice` until resolved.
pub fn shuffle_slice(R: type, T: type, r: ^R, s: ^[]T) -> void where Rng(R) {
    if s.len <= 1 { return; }
    var i: usize = s.len - 1;
    while i > 0 {
        const n: u64 = (i + 1) as u64;
        const zone: u64 = ((0 as u64) - n) % n;
        var j: usize = 0;
        while true {
            const x: u64 = r.next_u64();
            if x >= zone {
                j = (x % n) as usize;
                break;
            }
        }
        sl.swap_at(^s[0..s.len], i, j);
        i = i - 1;
    }
}

pub fn choose(R: type, T: type, a: lifetime, r: ^R, s: slice(a, T)) -> Option(ref(a, T)) where Rng(R) {
    if s.len == 0 { return None; }
    const idx: usize = below_u64(r, s.len as u64) as usize;
    return Some(&s[idx]);
}
