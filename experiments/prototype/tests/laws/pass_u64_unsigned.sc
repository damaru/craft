// expect: pass nonneg_u64
// Every u64 value is >= 0 only when comparisons are unsigned; a signed compare would fail above 2^63.
law nonneg_u64 over u64 {
    x >= 0
}

fn main() -> void {
}
