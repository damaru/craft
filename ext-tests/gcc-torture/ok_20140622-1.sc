// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20140622-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: C function name test is renamed testfn (test is reserved in
// c-note: SafeC); __attribute__ dropped, __builtin_abort becomes abort();
// c-note: var global p accesses are in unsafe; (unsigned)-2/-1 are built
// c-note: as (0 as c_uint) - 2 / - 1 in locals.
extern "C" {
    fn abort() -> void;
}
var p: c_uint = 0;
fn testfn(a: c_uint) -> c_long {
    unsafe {
        return (((p + a) as c_long) - (p as c_long));
    }
}
fn main() -> i32 {
    var u2: c_uint = (0 as c_uint) - (2 as c_uint);
    var u1: c_uint = (0 as c_uint) - (1 as c_uint);
    unsafe {
        p = u2;
    }
    if (testfn(0) != 0) {
        abort();
    }
    if (testfn(1) != 1) {
        abort();
    }
    if (testfn(2) != (0 - (u2 as c_long))) {
        abort();
    }
    unsafe {
        p = u1;
    }
    if (testfn(0) != 0) {
        abort();
    }
    if (testfn(1) != (0 - (u1 as c_long))) {
        abort();
    }
    if (testfn(2) != (0 - (u2 as c_long))) {
        abort();
    }
    return 0;
}
