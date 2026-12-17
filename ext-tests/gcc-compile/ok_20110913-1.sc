// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20110913-1.c
// tags: portable c89 gcc-ext
// c-note: __builtin_isless/__builtin_isgreater become plain < and >.
// c-note: The extern __exp_deltatable becomes a zero-filled var array
// c-note: (check mode). Uninitialized locals are zero-initialized.
struct ieee754_double {
    d: f64
}
var __exp_deltatable: [178]f32 = [0.0, ..];
fn __ieee754_expf(x: f32) -> f32 {
    var himark: f32 = 88.72283935546875;
    var lomark: f32 = -103.972084045410;
    if ((x < himark) && (x > lomark)) {
        var tval: i32 = 0;
        var x22: f64 = 0.0;
        var t: f64 = 0.0;
        var result: f64 = 0.0;
        var dx: f64 = 0.0;
        var delta: f32 = 0.0;
        var ex2_u: ieee754_double = ieee754_double { d: 0.0 };
        dx = dx - t;
        tval = (t * 512.0) as i32;
        if (t >= 0.0) {
            unsafe {
                delta = -__exp_deltatable[tval as usize];
            }
        } else {
            unsafe {
                delta = __exp_deltatable[(0 - tval) as usize];
            }
        }
        x22 = ((0.5000000496709180453 * dx) + 1.0000001192102037084) * dx + (delta as f64);
        result = x22 * ex2_u.d + ex2_u.d;
        return result as f32;
    }
    return x;
}
