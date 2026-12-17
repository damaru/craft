// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/940712-1.c
// tags: portable c89
// c-note: volatile is dropped (no SafeC spelling); the integer-to-
// c-note: pointer cast and the dereference are inside unsafe.
fn f() -> i32 {
    unsafe {
        var p: ptr c_uint = 8000 as ptr c_uint;
        return ((*p / 3) as i32);
    }
}
