// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000726-1.c
// tags: portable c89 needs-libc
// c-note: K&R params become typed fn params; adjust_xy writes through its ptr
// c-note: params so they are var. adjust is a file-scope var, so reads of it
// c-note: and taking addresses are inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
struct adjust_template {
    kx_x: c_short,
    kx_y: c_short,
    kx: c_short,
    kz: c_short,
}
var adjust: adjust_template = adjust_template { kx_x: 0, kx_y: 0, kx: 1, kz: 1 };
fn adjust_xy(var x: ptr c_short, var y: ptr c_short) -> void {
    unsafe {
        *x = ((adjust.kx_x as i32) * (*x as i32) + (adjust.kx_y as i32) * (*y as i32) + (adjust.kx as i32)) as c_short;
    }
}
fn main() -> i32 {
    var x: c_short = 1;
    var y: c_short = 1;
    adjust_xy((&x) as ptr c_short, (&y) as ptr c_short);
    if (x != 1) {
        abort();
    }
    exit(0);
    return 0;
}
