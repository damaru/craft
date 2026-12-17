// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr44164.c
// tags: portable c89 needs-libc gcc-ext
// c-note: nested struct tags are flattened to Zx, YY, Y, X (the C
// c-note: names Z, YY, Y, X); the compound literal (struct Y){}
// c-note: becomes a zero Y value; noinline/noclone are dropped; a.b
// c-note: assignment and (*p).i reads are inside unsafe.
struct Zx { i: i32 }
struct YY { c: Zx }
struct Y { bb: YY }
struct X { b: Y }
var a: X = X { b: Y { bb: YY { c: Zx { i: 0 } } } };
extern "C" {
    fn abort() -> void;
}
fn foo(p: ptr Zx) -> i32 {
    var pp: ptr Zx = p;
    var i: i32 = 0;
    unsafe {
        i = (*pp).i;
        a.b = Y { bb: YY { c: Zx { i: 0 } } };
        return (*pp).i + i;
    }
}
fn main() -> i32 {
    unsafe {
        a.b.bb.c.i = 1;
        if (foo((&a.b.bb.c) as ptr Zx) != 1) {
            abort();
        }
    }
    return 0;
}
