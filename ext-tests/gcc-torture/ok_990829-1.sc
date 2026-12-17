// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/990829-1.c
// tags: portable c89 needs-libc
// c-note: test is a reserved name in SafeC, renamed to checkf.
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn checkf(le: f64, ri: f64) -> f64 {
    var val: f64 = (ri - le) / (ri * (le + 1.0));
    return val;
}
fn main() -> i32 {
    var retval: f64 = checkf(1.0, 2.0);
    if (retval < 0.24 || retval > 0.26) {
        abort();
    }
    exit(0);
    return 0;
}
