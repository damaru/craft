// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930513-3.c
// tags: portable c89
// c-note: the function name test is a reserved name in SafeC and
// c-note: is renamed test_f. p = q (array decay) becomes
// c-note: (&q[0]) as ptr c_short; *p++ = 0 is sequenced inside
// c-note: unsafe, and the for loop over the pre-declared x is a
// c-note: counting while. Uninitialized p is null-initialized.
fn test_f() -> void {
    var p: ptr c_short = null;
    var q: [3]c_short = [0, ..];
    var x: i32 = 0;
    p = (&q[0 as usize]) as ptr c_short;
    x = 0;
    while (x < 3) {
        unsafe {
            *p = 0;
            p = p + 1;
        }
        x += 1;
    }
}
