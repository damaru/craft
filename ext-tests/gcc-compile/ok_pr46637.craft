// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr46637.c
// tags: portable c99 gcc-ext
// c-note: the empty asm("" : "+m" (p->s[a])) barrier is dropped (an
// c-note: empty asm barrier is a no-op here); a is otherwise unused,
// c-note: so it is consumed by an empty test. p is a var global read
// c-note: inside unsafe for the p->s[0]++ store.
struct S {
    s: [5]i32
}
var p: ptr S = null;
fn foo(x: c_long) -> void {
    var a: c_long = 1;
    if (x == 1) {
        a = 4;
    }
    if (a == 0) {
    } else {
    }
    unsafe {
        (*p).s[0 as usize] = (*p).s[0 as usize] + 1;
    }
}
