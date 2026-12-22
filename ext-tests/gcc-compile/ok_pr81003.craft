// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr81003.c
// tags: portable c89
// c-note: unsigned maps to c_uint. !!b is the bool form of b cast to
// c_uint. The global loop counter b is stepped inside unsafe.
var a: c_uint = 0 as c_uint;
var b: c_uint = 0 as c_uint;
fn foo() -> void {
    unsafe {
        b = (0 as c_uint);
        while (b < (13 as c_uint)) {
            a = (a & ((b != (0 as c_uint)) as c_uint));
            b = ((b + (2 as c_uint)) as c_uint);
        }
    }
}
