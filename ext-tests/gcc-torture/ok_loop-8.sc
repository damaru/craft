// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/loop-8.c
// tags: portable c89 needs-libc
// c-note: the file-scope double array is a var array (a const float
// c-note: aggregate is rejected, E603) read inside unsafe; the
// c-note: double * parameter is copied to a local and dereferenced
// c-note: inside unsafe; goto e is rewritten with a found flag and
// c-note: break; the uninitialised double c is zero-initialised.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var arr_d: [3]f64 = [0.0, 1.0, 2.0];
fn bar(x: i32, y: ptr f64) -> void {
    var yp: ptr f64 = y;
    var yv: f64 = 0.0;
    unsafe {
        yv = *yp;
    }
    if (x != 0 || yv != 1.0) {
        abort();
    }
}
fn main() -> i32 {
    var c: f64 = 0.0;
    var found: bool = false;
    for (var d: i32 = 0; d < 3; d += 1) {
        unsafe {
            c = arr_d[d];
        }
        if (c > 0.0) {
            found = true;
            break;
        }
    }
    var cp: ptr f64 = null;
    unsafe {
        cp = (&c) as ptr f64;
    }
    if (found) {
        bar(0, cp);
        exit(0);
    } else {
        bar(1, cp);
        exit(1);
    }
    return 0;
}
