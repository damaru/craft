// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr21021.c
// tags: portable c89
// c-note: the pointer/integer casts and ordering comparisons are
// c-note: inside unsafe.
extern "C" {
    fn bar() -> ptr void;
}
fn foo(p: ptr c_uint, q: ptr c_uint) -> i32 {
    var r: ptr void = bar();
    unsafe {
        if ((r >= ((*p) as ptr void)) && (r < ((*q) as ptr void))) {
            return 1;
        }
    }
    return 0;
}
