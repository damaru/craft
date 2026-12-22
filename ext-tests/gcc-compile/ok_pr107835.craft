// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr107835.c
// tags: portable c89
// c-note: unsigned n = n reads the uninitialised local in C; it
// c-note: is zero-initialised here. The comma-operator loop step
// c-note: --n, ++x is sequenced as two statements.
fn foo() -> ptr i32 {
    var x: ptr i32 = null;
    var n: c_uint = 0;
    while (n != (0 as c_uint)) {
        n = n - (1 as c_uint);
        unsafe {
            x = x + 1;
        }
    }
    return x;
}
