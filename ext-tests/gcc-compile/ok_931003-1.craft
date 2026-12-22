// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/931003-1.c
// tags: portable c89
// c-note: K&R definition normalised (a is ptr f64); the implicit-int
// c-note: return gains a return 0. b[i++] = 0 is sequenced explicitly;
// c-note: the store through a is inside unsafe. dg lines dropped.
fn f(n: i32, a: ptr f64) -> i32 {
    var b: [51]f64 = [0.0, ..];
    var i: i32 = 0;
    var j: i32 = 0;
    for (j = n - 1; j > 0; j -= 1) {
        b[i as usize] = 0.0;
        i += 1;
    }
    if (b[0] > b[(i - 1) as usize]) {
        unsafe {
            a[i as usize] = b[(i - 1) as usize];
        }
    }
    return 0;
}
