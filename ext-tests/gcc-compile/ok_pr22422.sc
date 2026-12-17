// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr22422.c
// tags: portable c89
// c-note: b->a / b->d / d->c[d->n] are spelled (*b).a etc. inside
// c-note: unsafe. The discarded &d->c[d->n] is sequenced into a
// c-note: temporary pointer.
struct D {
    n: i32,
    c: [8]i32
}
struct A {
    i: i32,
    p: ptr c_char
}
struct B {
    a: ptr A,
    d: ptr D
}
fn dtInsert1(b: ptr B) -> i32 {
    var a: A = A { i: 0, p: null };
    var d: ptr D = null;
    var tmp: ptr i32 = null;
    unsafe {
        (*b).a = (&a) as ptr A;
        d = (*b).d;
        var base: ptr i32 = (&((*d).c[0])) as ptr i32;
        tmp = base + ((*d).n as usize);
    }
    return 0;
}
