// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010421-1.c
// tags: portable c89
// c-note: long double maps to f64; the loop over the global j runs inside
// c-note: unsafe.
var j: i32 = 0;
fn residual() -> void {
    var s: f64 = 0.0;
    unsafe {
        for (j = 3; j < 9; j += 1) {
            s = s - 3.0;
        }
    }
}