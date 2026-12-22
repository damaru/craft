// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/i.c
// tags: portable c89
// c-note: dg -std=gnu89 dropped. K&R definition with implicit int
// c-note: return normalized (a return 0 is added; the C body falls
// c-note: off the end). Dereferences are inside unsafe.

fn ase(p: ptr c_short) -> i32 {
    var a: c_short = 0;
    unsafe {
        a = *p;
        *p = ((a as i32) + 1) as c_short;
    }
    return 0;
}
