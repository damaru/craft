// expect: fail below_2_63
// counter: 18446744073709551615
// The domain of u64 covers values above LLONG_MAX; UINT64_MAX is a counterexample, printed unsigned.
law below_2_63 over u64 {
    x < 9223372036854775808
}

fn main() -> void {
}
