// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr43220.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the VLA int x[n % 1000 + 1] is concretized to a fixed
// c-note: [1000]i32 local (n % 1000 ranges over 0..999, so 1000
// c-note: elements always suffice); the goto lab loop becomes a
// c-note: while (n < 1000000) loop with the two C blocks kept in
// c-note: order per iteration. The volatile void *p global becomes
// c-note: var p_g assigned in unsafe.
var p_g: ptr void = null;
fn main() -> i32 {
    var n: i32 = 0;
    while (n < 1000000) {
        {
            var x: [1000]i32 = [0, ..];
            x[0] = 1;
            x[(n % 1000) as usize] = 2;
            unsafe {
                p_g = (&x[0]) as ptr void;
            }
            n += 1;
        }
        {
            var x: [1000]i32 = [0, ..];
            x[0] = 1;
            x[(n % 1000) as usize] = 2;
            unsafe {
                p_g = (&x[0]) as ptr void;
            }
            n += 1;
        }
    }
    return 0;
}
