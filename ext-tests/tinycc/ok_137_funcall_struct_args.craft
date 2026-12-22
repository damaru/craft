// source: refs/tinycc/tests/tests2/137_funcall_struct_args.c
// tags: portable c89 needs-libc
// run: x=999.500000
// run: y=999.500000
// c-note: C void main becomes fn main -> i32 returning 0.
use io = cinclude("stdio.h");
struct vec { x: f32, y: f32 }
fn bug(x: f32, y: f32) -> void {
    io.printf("x=%f\ny=%f\n", x, y);
}
fn dot(v: vec) -> f32 {
    if (v.x == (0.0 as f32)) {
    }
    return 999.5 as f32;
}
fn main() -> i32 {
    var a: vec = vec { x: 33.0 as f32, y: 77.0 as f32 };
    bug(dot(a), dot(a));
    return 0;
}
