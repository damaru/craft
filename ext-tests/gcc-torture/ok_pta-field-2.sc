// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pta-field-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noinline is dropped. The (x - 1) pointer arithmetic and
// c-note: the (struct Foo *) cast are inside unsafe (via local
// c-note: copies), and *(f->p) = 0 stores through the aliased field.
struct Foo { p: ptr i32, q: ptr i32 }
extern "C" {
    fn abort() -> void;
}
fn bar_fn(x: ptr ptr i32) -> void {
    unsafe {
        var xm: ptr ptr i32 = x - 1;
        var fp: ptr Foo = xm as ptr Foo;
        var pp: ptr i32 = (*fp).p;
        *pp = 0;
    }
}
fn foo_fn() -> i32 {
    var f: Foo = Foo { p: null, q: null };
    var i: i32 = 1;
    var j: i32 = 2;
    f.p = (&i) as ptr i32;
    f.q = (&j) as ptr i32;
    bar_fn((&f.q) as ptr ptr i32);
    return i;
}
fn main() -> i32 {
    if (foo_fn() != 0) {
        abort();
    }
    return 0;
}
