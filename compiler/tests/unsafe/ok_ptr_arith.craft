// q: Q34
// The accept side of E400 for pointer arithmetic (§7.3), ordered pointer
// comparison (§7.1) and compound assignment: inside an `unsafe` block all are
// allowed, and the address-to-pointer cast and pointer equality need no
// `unsafe` at all.
fn arith(p: ptr i32, q: ptr i32) -> i32 {
    var r: i32 = 0;
    unsafe {
        var t: ptr i32 = p + 1;
        t = t - 1;
        t += 2;
        t -= 1;
        r = (t < p) as i32;
    }
    return r;
}
fn addr(x: i32) -> ptr i32 { return (&x) as ptr i32; }
fn eq(p: ptr i32, q: ptr i32) -> bool { return p == q; }
