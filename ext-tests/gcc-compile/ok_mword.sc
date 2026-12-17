// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/mword.c
// tags: portable c89
// c-note: K&R definitions normalised; dereferences and indexing
// c-note: are inside unsafe. foo2's untyped x is implicit int.
fn foo(a: ptr i32, b: ptr i32) -> i32 {
    var x: i32 = 0;
    var y: i32 = 0;
    x += 1;
    unsafe {
        *a = *b;
        y = *b;
    }
    if (x != 0) {
        return 1;
    } else {
        return y;
    }
}
fn foo1(p: ptr i32) -> i32 {
    unsafe {
        p[0 as usize] = p[1 as usize];
        return p[0 as usize];
    }
}
fn foo2(p: ptr i32, x: i32) -> i32 {
    unsafe {
        p[0 as usize] = x;
        return p[0 as usize];
    }
}
