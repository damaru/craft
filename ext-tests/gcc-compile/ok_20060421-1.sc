// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20060421-1.c
// tags: portable c89
// c-note: register becomes plain locals; the uninitialized a and
// c-note: c are zero-initialized (SafeC locals need a value).
fn foo() -> void {
    var a: c_longlong = 0;
    var b: [249]c_ulong = [0, ..];
    var c: c_uint = 0;
    unsafe {
        var bit: c_longlong = (1 as c_longlong) << (c as i32);
        if ((a & bit) != 0) {
            b[c as usize] = 1 as c_ulong;
        } else {
            b[c as usize] = 0 as c_ulong;
        }
    }
}
