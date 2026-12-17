// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/aos.c
// tags: portable c89
// c-note: K&R definition normalized; the pointer-to-int cast is
// c-note: sequenced through a usize temp inside unsafe.
fn foo(p: ptr i32) -> i32 {
    var pv: usize = 0;
    unsafe {
        pv = p as usize;
    }
    if (pv > (0 as usize)) {
        return 1;
    } else {
        return 0;
    }
}
