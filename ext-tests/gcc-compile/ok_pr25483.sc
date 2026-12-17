// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr25483.c
// tags: portable c89
// c-note: the missing return becomes return 0. mdct_win writes go
// c-note: through the var global inside unsafe. The dg option line
// c-note: is dropped.
var mdct_win: [8]i32 = [0, ..];
var x: i32 = 0;
fn decode_init(d: f64) -> i32 {
    var dv: f64 = d;
    for (var j: i32 = 4; j != 0; j -= 1) {
        dv = dv * 0.5;
        unsafe {
            mdct_win[j] = ((dv * 3.0) as i32);
        }
    }
    return 0;
}
