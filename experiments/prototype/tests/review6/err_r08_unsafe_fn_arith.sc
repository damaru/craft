// expect: pointer arithmetic on a raw pointer requires an unsafe block
// R6-08 (spec 12.2): the body of an unsafe fn is checked like any other code; q += 1 needs unsafe { }
unsafe fn f(p: ptr i32) -> ptr i32 {
    var q: ptr i32 = p;
    q += 1;
    return q;
}

fn main() -> void {
}
