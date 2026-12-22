// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/bitw.c
// tags: portable c89
// c-note: K&R definition normalised (unsigned is c_uint). The mask
// c-note: 12345678 exceeds the c_uint literal cap (E313), so it is
// c-note: built in a u32 local and cast to c_uint.
fn foo(a: c_uint) -> i32 {
    var mv: u32 = 12345678;
    var mask: c_uint = mv as c_uint;
    var b: c_uint = 0 as c_uint;
    if ((a & mask) > b) {
        return 1;
    }
    return 0;
}
