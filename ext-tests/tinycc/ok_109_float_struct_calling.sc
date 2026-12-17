// source: refs/tinycc/tests/tests2/109_float_struct_calling.c
// tags: portable c89 needs-libc
// run: 5.000000
// c-note: main's unused argc/argv parameters are dropped. Float
// c-note: passed to printf %f is promoted to double with as f64.
use io = cinclude("stdio.h");
struct Point { x: f32, y: f32 }
struct Rect { top_left: Point, size: Point }
fn foo(p: Point, r: Rect) -> f32 {
    return r.size.x;
}
fn main() -> i32 {
    var p: Point = Point { x: (1.0 as f32), y: (2.0 as f32) };
    var r: Rect = Rect { top_left: Point { x: (3.0 as f32), y: (4.0 as f32) }, size: Point { x: (5.0 as f32), y: (6.0 as f32) } };
    io.printf("%f\n", foo(p, r) as f64);
    return 0;
}
