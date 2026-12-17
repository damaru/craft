// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr29797-1.c
// tags: portable c89 needs-libc
// c-note: 65536 and 98304 are E313 in c_uint literal context, so
// c-note: they are composed via u32 values cast to c_uint.
extern "C" {
    fn abort() -> void;
}
fn bar() -> c_uint {
    return 32768 as c_uint;
}
fn main() -> i32 {
    var nstyle: c_uint = bar();
    var mask: c_uint = ((32768 as u32) + (32768 as u32)) as c_uint;
    var expectv: c_uint = (98304 as u32) as c_uint;
    if ((nstyle & (32768 as c_uint)) != 0) {
        nstyle = nstyle | mask;
    }
    if (nstyle != expectv) {
        abort();
    }
    return 0;
}
