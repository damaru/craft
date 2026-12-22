// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr55569.c
// tags: portable c89 gcc-ext needs-cpp
// c-note: __INTPTR_TYPE__ is spelled isize; sizeof(int) folds to
// c-note: (4 as c_ulong), so -1 / sizeof(int) is the unsigned wrap
// c-note: (0 - 1) / 4 cast to isize. The dg-options line is dropped.
// c-note: --x / ++y in the loop step are sequenced inside unsafe.
extern "C" {
    fn bar() -> ptr i32;
}
fn foo() -> void {
    var ux: c_ulong = (0 as c_ulong) - (1 as c_ulong);
    var x: isize = ((ux / (4 as c_ulong)) as isize);
    var y: ptr i32 = bar();
    while (x != (0 as isize)) {
        unsafe {
            *y = 0;
            y = y + 1;
        }
        x -= 1;
    }
}
