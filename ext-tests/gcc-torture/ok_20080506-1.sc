// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20080506-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: #define MIN/MAX rewritten inline for the concrete int/c_uint types
// c-note: used; (unsigned int) casts spelled with as.
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var i: i32 = 0 - 1;
    var ui: c_uint = 0 as c_uint - 1 as c_uint;
    var m1: i32 = if (i > 0) { i } else { 0 };
    var u: c_uint = m1 as c_uint;
    var r1: c_uint = if (u > 1 as c_uint) { u } else { 1 as c_uint };
    if (r1 != 1 as c_uint) {
        abort();
    }
    var r2: c_uint = if (u < ui) { u } else { ui };
    if (r2 != 0 as c_uint) {
        abort();
    }
    return 0;
}
