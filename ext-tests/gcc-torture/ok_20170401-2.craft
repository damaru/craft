// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20170401-2.c
// tags: portable c89 needs-libc
// c-note: adjust_xy had K&R parameters, normalized to typed ptr params;
// c-note: *x = adjust.kx_x * *x + adjust.kx_y * *y is computed in i32 and
// c-note: converted back to c_short, inside unsafe with the dereferences.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct AdjustTemplate { kx_x: c_short, kx_y: c_short }
var adjust: AdjustTemplate = AdjustTemplate { kx_x: 1, kx_y: 1 };
fn adjust_xy(x: ptr c_short, y: ptr c_short) -> void {
    unsafe {
        *x = (((adjust.kx_x as i32) * (*x as i32)) + ((adjust.kx_y as i32) * (*y as i32))) as c_short;
    }
}
fn main() -> i32 {
    var x: c_short = 1;
    var y: c_short = 1;
    adjust_xy((&x) as ptr c_short, (&y) as ptr c_short);
    if (x != (2 as c_short)) {
        abort();
    }
    exit(0);
    return 0;
}
