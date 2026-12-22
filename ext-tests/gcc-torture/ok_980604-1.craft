// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/980604-1.c
// tags: portable c89 needs-libc
// c-note: globals a/b/c/d are var globals read in unsafe in main; the
// c-note: ternary assigning e becomes an if/else.
var a: i32 = 1;
var b: i32 = -1;
var c: i32 = 1;
var d: i32 = 0;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var e: f64 = 0.0;
    var f: f64 = 0.0;
    var g: f64 = 0.0;
    unsafe {
        f = c as f64;
        g = d as f64;
        if (a < b) {
            e = f;
        } else {
            e = g;
        }
    }
    if (e != 0.0) {
        abort();
    }
    exit(0);
    return 0;
}
