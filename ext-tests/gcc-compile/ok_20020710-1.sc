// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020710-1.c
// tags: portable c89
fn foo(x: ptr i32, y: c_uint) -> void {
    var a: i32 = (y >> -13) as i32;
    if (a != 0) {
        unsafe {
            *x = a;
        }
    }
}
