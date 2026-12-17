// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920625-1.c
// tags: portable c89 needs-cpp needs-libc
// c-note: va_list/va_arg over struct values rewritten for the single
// c-note: concrete four-argument calls: the variadic points become
// c-note: explicit params collected into a local array. The float
// c-note: table pts is a var global (float const items are E603), so
// c-note: reads are copied out inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

struct point { x: f64, y: f64 }
struct ipoint { x: i32, y: i32 }
var pts: [4]point = [point { x: 1.0, y: 2.0 }, point { x: 3.0, y: 4.0 }, point { x: 5.0, y: 6.0 }, point { x: 7.0, y: 8.0 }];
const ipts: [4]ipoint = [ipoint { x: 1, y: 2 }, ipoint { x: 3, y: 4 }, ipoint { x: 5, y: 6 }, ipoint { x: 7, y: 8 }];
fn va1(nargs: i32, p0: point, p1: point, p2: point, p3: point) -> void {
    var arr: [4]point = [p0, p1, p2, p3];
    var i: i32 = 0;
    while (i < nargs) {
        var px: f64 = 0.0;
        var py: f64 = 0.0;
        unsafe { px = pts[i].x; py = pts[i].y; }
        if (arr[i].x != px || arr[i].y != py) { abort(); }
        i += 1;
    }
}
fn va2(nargs: i32, p0: ipoint, p1: ipoint, p2: ipoint, p3: ipoint) -> void {
    var arr: [4]ipoint = [p0, p1, p2, p3];
    var i: i32 = 0;
    while (i < nargs) {
        if (arr[i].x != ipts[i].x || arr[i].y != ipts[i].y) { abort(); }
        i += 1;
    }
}
fn main() -> i32 {
    var p0: point = point { x: 0.0, y: 0.0 };
    var p1: point = point { x: 0.0, y: 0.0 };
    var p2: point = point { x: 0.0, y: 0.0 };
    var p3: point = point { x: 0.0, y: 0.0 };
    unsafe { p0 = pts[0]; p1 = pts[1]; p2 = pts[2]; p3 = pts[3]; }
    va1(4, p0, p1, p2, p3);
    va2(4, ipts[0], ipts[1], ipts[2], ipts[3]);
    exit(0);
    return 0;
}
