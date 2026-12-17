// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930421-1.c
// tags: portable c89
// c-note: the locals f and g shadow the function name and are
// c-note: renamed f_val/g_val. The double-to-int assignment of
// c-note: q(1.5) + q(2.5) is an explicit cast; the mixed
// c-note: arithmetic m*2*d/3.0 - d is sequenced with C
// c-note: precedence (integer part promoted to double). x[i][j]
// c-note: reads are inside unsafe. q is an extern C declaration;
// c-note: f (implicit int) adds a fall-off return 0.
extern "C" {
    fn q(x: f64) -> f64;
}
fn f(x: ptr ptr i32, r: ptr i32, s: ptr i32, a: i32, b: i32, c: i32, d: i32) -> i32 {
    var e: i32 = 0;
    var f_val: i32 = 0;
    var g_val: i32 = 0;
    var z: [1024]i32 = [0, ..];
    var y: [2]i32 = [0, ..];
    e = 0;
    g_val = 0;
    for (var i: i32 = 0; i < a; i += 1) {
        for (var j: i32 = 0; j < b; j += 1) {
            var cond: bool = false;
            unsafe {
                cond = x[i as usize][j as usize] != 0;
            }
            if (cond) {
                for (var k: i32 = 0; k < c; k += 1) {
                    f_val = (q(1.5) + q(2.5)) as i32;
                    if (g_val < y[f_val as usize]) {
                        g_val = e;
                    }
                }
            }
        }
    }
    for (var m: i32 = 0; m < 1; m += 1) {
        z[0 as usize] = ((((m as f64) * (2 as f64) * (d as f64)) / (3.0)) - (d as f64)) as i32;
    }
    return 0;
}
