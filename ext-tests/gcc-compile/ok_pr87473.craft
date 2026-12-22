// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr87473.c
// tags: portable c89
// c-note: qz is a var parameter; the 1.0 / 0 comparison is kept as an
// c-note: f64 division in a local (this is a compile-only fragment).
fn t6(var qz: i32, wh: i32) -> void {
    var jl: i32 = wh;
    var dv: f64 = 1.0 / 0.0;
    while (dv < 1.0) {
        qz = wh * (wh + 2);
        while (wh < 1) {
            jl = 0;
        }
    }
    while (qz < 1) {
        qz = jl * wh;
    }
}
