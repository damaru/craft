// source: refs/c-testsuite/tests/single-exec/00195.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
// run: 12.340000, 56.780000
// c-note: the unnamed global array of struct point is zero-filled because
// SafeC globals need a value; the double literals are written 12.34 and
// 56.78 as in C; the fields are f64 and the variadic printf takes them as
// is
struct point { x: f64, y: f64 }
var point_array: [100]point;
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 { unsafe {
    var my_point: i32 = 10;
    point_array[my_point].x = 12.34;
    point_array[my_point].y = 56.78;
    var r: c_int = printf("%f, %f\n", point_array[my_point].x, point_array[my_point].y);
    return 0;
} }
