// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920501-19.c
// tags: portable c89
// c-note: The file-scope long long x is a var global; the store in y
// c-note: is inside unsafe.
var x: c_longlong = 0;
fn y() -> void {
    unsafe {
        x = 0 as c_longlong;
    }
}
