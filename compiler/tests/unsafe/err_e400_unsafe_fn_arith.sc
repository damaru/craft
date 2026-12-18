// expect: E400 line 7 col 5
// q: Q23 Q58
// R6-08 (spec §12.2): the body of an `unsafe fn` is checked like any other
// code, so pointer arithmetic in it still needs its own `unsafe` block.
unsafe fn f(p: ptr i32) -> ptr i32 {
    var q: ptr i32 = p;
    q += 1;
    return q;
}

fn main() -> void {
}
