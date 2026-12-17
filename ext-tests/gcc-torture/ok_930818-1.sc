// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930818-1.c
// tags: portable c89 needs-libc
// c-note: static double one becomes a file-scope var one read inside
// c-note: unsafe; the comparison predicate is converted with as i32;
// c-note: the -fpermissive harness flag is dropped.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var one: f64 = 1.0;
fn f() -> i32 {
    var colinear: i32 = 0;
    unsafe {
        colinear = ((one == 0.0) as i32);
    }
    if (colinear != 0) {
        abort();
    }
    return colinear;
}
fn main() -> i32 {
    if (f() != 0) {
        abort();
    }
    exit(0);
    return 0;
}
