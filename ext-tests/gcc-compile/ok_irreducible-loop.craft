// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/irreducible-loop.c
// tags: portable c89
// c-note: The goto sec that jumps into the middle of the for loop becomes
// c-note: a first-iteration flag that skips the b[i] load; the goto path
// c-note: leaves y (and j) indeterminate in C, so both are zero-initialized.
fn foo(n: i32, a: f64, b: ptr f64, x: ptr f64) -> void {
    var i: i32 = 0;
    var j: i32 = 0;
    var y: f64 = 0.0;
    if (n <= 0) {
        return;
    }
    if (a == 0.0) {
        return;
    }
    var skip_load: bool = a > 5.0;
    i = 0;
    while (i < 1024) {
        if (!skip_load) {
            unsafe {
                y = b[i as usize];
            }
        }
        skip_load = false;
        unsafe {
            b[(i + 1) as usize] = y + 5.0;
        }
        for (j = 0; j < n; j += 1) {
            unsafe {
                x[j as usize] = x[j as usize] + a;
            }
        }
        i += 1;
    }
}
