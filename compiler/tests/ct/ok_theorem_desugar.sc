// dump: hir
// theorem with a body desugars to the canonical pair: a law line and a
// comptime fn proof def (ISS-219).
theorem count_down_zero(n: u32) -> prop {
    return n;
}

fn main() -> i32 { return 0; }
