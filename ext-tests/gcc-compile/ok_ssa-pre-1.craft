// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/ssa-pre-1.c
// tags: portable c89 needs-libc
// c-note: washQtoM3 prototype is extern "C"; sqrt comes from
// c-note: cinclude math.h. (double)(float)xi is two as casts.
// c-note: The comma assignments to q[] are sequenced. Array
// c-note: parameters decay via (&arr[0]) as ptr f64.
use ma = cinclude("math.h");
extern "C" {
    fn washQtoM3(m: ptr f64, q: ptr f64) -> void;
}
fn f(samp: i32) -> i32 {
    var clp: [2]f64 = [0.0, ..];
    var xyz: [3]f64 = [0.0, ..];
    var q: [4]f64 = [0.0, ..];
    var len: f64 = 0.0;
    var m_rf: [9]f64 = [0.0, ..];
    for (var xi: i32 = 0; xi < samp; xi += 1) {
        q[0] = 1.0;
        q[1] = ((((1 as f64) - (-1.0)) * (((xi as f32) as f64) - (-0.5))) / ((((samp as f64) - 0.5) - (-0.5)))) + (-1.0);
        q[2] = ((((1 as f64) - (-1.0)) * ((((0 as f32) as f64)) - (-0.5))) / ((((samp as f64) - 0.5) - (-0.5)))) + (-1.0);
        q[3] = ((((1 as f64) - (-1.0)) * ((((0 as f32) as f64)) - (-0.5))) / ((((samp as f64) - 0.5) - (-0.5)))) + (-1.0);
        len = ma.sqrt((((q[0] * q[0]) + (q[1] * q[1])) + (q[2] * q[2])) + (q[3] * q[3]));
        q[0] = ((q[0] * 1.0) / len);
        q[1] = ((q[1] * 1.0) / len);
        q[2] = ((q[2] * 1.0) / len);
        q[3] = ((q[3] * 1.0) / len);
        washQtoM3((&m_rf[0]) as ptr f64, (&q[0]) as ptr f64);
    }
    return 0;
}