// expect: E400 line 6 col 12
// q: Q23 Q58
// R6-08 (spec §12.2): a dereference in an `unsafe fn` body still needs an
// `unsafe` block.
unsafe fn f(p: ptr i32) -> i32 {
    return *p;
}

fn main() -> void {
}
