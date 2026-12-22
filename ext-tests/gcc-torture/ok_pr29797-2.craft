// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr29797-2.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
}
fn bar() -> c_ulong {
    return 32768 as c_ulong;
}
fn main() -> i32 {
    var nstyle: c_ulong = bar();
    if ((nstyle & (32768 as c_ulong)) != 0) {
        nstyle = nstyle | (65536 as c_ulong);
    }
    if (nstyle != (98304 as c_ulong)) {
        abort();
    }
    return 0;
}
