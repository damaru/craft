// source: refs/tinycc/tests/tests2/49_bracket_evaluation.c
// tags: portable c89 needs-libc
// run: 12.340000, 56.780000
// c-note: the float struct array is a var global (float const items are
// c-note: E603), so writes and reads go through unsafe copies.
use io = cinclude("stdio.h");

struct point { x: f64, y: f64 }
var point_array: [100]point = [point { x: 0.0, y: 0.0 }, ..];
fn main() -> i32 {
    var mp: i32 = 10;
    unsafe {
        point_array[mp].x = 12.34;
        point_array[mp].y = 56.78;
    }
    var px: f64 = 0.0;
    var py: f64 = 0.0;
    unsafe {
        px = point_array[mp].x;
        py = point_array[mp].y;
    }
    io.printf("%f, %f\n", px, py);
    return 0;
}
