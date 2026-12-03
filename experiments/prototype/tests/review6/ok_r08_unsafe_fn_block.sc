// R6-08 (spec 12.2): inside unsafe { } the arithmetic in an unsafe fn body is accepted
unsafe fn f(p: ptr i32) -> ptr i32 {
    var q: ptr i32 = p;
    unsafe {
        q += 1;
    }
    return q;
}

fn main() -> void {
}
