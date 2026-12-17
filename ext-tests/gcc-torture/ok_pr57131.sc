// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr57131.c
// tags: portable c89 needs-libc
// c-note: volatile qualifiers are dropped (no SafeC volatile
// c-note: spelling). The C integer promotions in the expression are
// c-note: written as explicit c_longlong conversions.
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var x1: i32 = 0;
    var x2: c_longlong = 0 as c_longlong;
    var x3: i32 = 0;
    var x4: i32 = 1;
    var x5: i32 = 1;
    var x6: c_longlong = 1 as c_longlong;
    var t: c_longlong = (((x1 as c_longlong) * (x2 << (x3 as c_longlong))) / ((x4 as c_longlong) * (x5 as c_longlong))) + x6;
    if (t != (1 as c_longlong)) {
        abort();
    }
    return 0;
}
