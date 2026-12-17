// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/libcall-1.c
// tags: portable c89 gcc-ext
// c-note: bar is declared extern "C" (the pure attribute is dropped); the
// c-note: digit table is a const str indexed directly and widened to c_int.
extern "C" {
    fn bar() -> i32;
}
const digs: str = "0123456789ABCDEF";
fn foo(i: i32) -> i32 {
    var len: i32 = 0;
    if (i != 0) {
        return 0;
    }
    len = bar();
    return digs[len as usize] as i32;
}
