// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr46934.c
// tags: portable c89
// c-note: dg option -fpermissive is dropped; the implicitly declared
// c-note: callees become extern "C" declarations returning i32 (the
// c-note: (int) casts are then no-ops). The 0x80000000 case constants
// c-note: are composed by multiplication (E313) and compared with
// c-note: if/else instead of match patterns; return 0 added for the
// c-note: switch fall-through end.
extern "C" {
    fn foo() -> i32;
    fn bar() -> i32;
    fn baz() -> i32;
    fn fooz() -> i32;
}
fn caller(reg_type: c_uint) -> i32 {
    var k0: c_uint = (32768 as c_uint) * (65536 as c_uint);
    var k1: c_uint = k0 + (1 as c_uint);
    var k3: c_uint = k0 + (3 as c_uint);
    var k4: c_uint = k0 + (4 as c_uint);
    if (reg_type == k0) {
        return foo();
    } else if (reg_type == k3) {
        return bar();
    } else if (reg_type == k1) {
        return baz();
    } else if (reg_type == k4) {
        return fooz();
    }
    return 0;
}
