// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040831-1.c
// tags: portable c89 needs-libc
// c-note: the ternary keeps its c_ulong/c_long casts; the positive
// c-note: branch value is cast back to c_long so both branches agree.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var d: f64 = -12.0;
    var l: c_long = 0;
    if (d > 10000.0) {
        l = (d as c_ulong) as c_long;
    } else {
        l = d as c_long;
    }
    if (l != (-12 as c_long)) {
        abort();
    }
    exit(0);
    return 0;
}
