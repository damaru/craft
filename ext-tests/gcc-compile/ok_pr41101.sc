// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr41101.c
// tags: portable c89
// c-note: func is a declaration-only extern "C" fn. x and y are var
// c-note: parameters (the body swaps them); indexing is in unsafe.
extern "C" {
    fn func(x: i32) -> i32;
}
fn bug(var x: ptr i32, var y: ptr i32, N: c_ulong) -> void {
    var i: c_ulong = 0;
    var t: ptr i32 = null;
    while (true) {
        for (i = 1 as c_ulong; i <= N; i += 1 as c_ulong) {
            var xv: i32 = 0;
            var x1: i32 = 0;
            unsafe {
                xv = x[i as usize];
                x1 = x[1 as usize];
            }
            var rv: i32 = func(xv - x1);
            unsafe {
                y[i as usize] = rv;
            }
            if (rv != 0) {
                return;
            }
        }
        t = x;
        x = y;
        y = t;
    }
}
