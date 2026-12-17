// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pta-field-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noinline is dropped. The (struct Foo *) cast of an int **
// c-note: and the *(f->q) = 0 store through the aliased field are
// c-note: inside unsafe, via a local copy of the q pointer.
struct Foo { p: ptr i32, q: ptr i32 }
extern "C" {
    fn abort() -> void;
}
fn bar_fn(x: ptr ptr i32) -> void {
    unsafe {
        var fp: ptr Foo = x as ptr Foo;
        var qp: ptr i32 = (*fp).q;
        *qp = 0;
    }
}
fn foo_fn() -> i32 {
    var f: Foo = Foo { p: null, q: null };
    var i: i32 = 1;
    var j: i32 = 2;
    f.p = (&i) as ptr i32;
    f.q = (&j) as ptr i32;
    bar_fn((&f.p) as ptr ptr i32);
    return j;
}
fn main() -> i32 {
    if (foo_fn() != 0) {
        abort();
    }
    return 0;
}
