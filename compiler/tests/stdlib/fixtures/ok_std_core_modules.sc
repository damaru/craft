// Runtime test for std/rand (SplitMix64, Pcg32) and std/hash (mix64, combine, Fnv1a64, hash_str).
use rand = include(std/rand.sc);
use hash = include(std/hash.sc);

fn main() -> i32 {
    // std/rand: SplitMix64 determinism & split
    var sm1: rand.SplitMix64 = rand.SplitMix64.new(12345);
    var sm2: rand.SplitMix64 = rand.SplitMix64.new(12345);
    const a1: u64 = sm1.next_u64();
    const a2: u64 = sm2.next_u64();
    if a1 != a2 || a1 == 0 { return 1; }
    const b1: u64 = sm1.next_u64();
    if b1 == a1 { return 2; }

    // std/rand: Pcg32 determinism
    var pcg1: rand.Pcg32 = rand.Pcg32.new(42, 1);
    var pcg2: rand.Pcg32 = rand.Pcg32.new(42, 1);
    const p1: u32 = pcg1.next_u32();
    const p2: u32 = pcg2.next_u32();
    if p1 != p2 { return 3; }

    // std/hash: mix64, combine, hash_str determinism & collision avoidance
    const m1: u64 = hash.mix64(1);
    const m2: u64 = hash.mix64(2);
    if m1 == m2 { return 4; }
    const c1: u64 = hash.combine(m1, m2);
    const c2: u64 = hash.combine(m2, m1);
    if c1 == c2 { return 5; }
    const hs1: u64 = hash.hash_str("safec");
    const hs2: u64 = hash.hash_str("safec");
    const hs3: u64 = hash.hash_str("other");
    if hs1 != hs2 || hs1 == hs3 { return 6; }

    return 0;
}
