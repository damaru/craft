// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr36666.c
// tags: portable c89 gcc-ext
// c-note: the nested struct X moves to file scope as X_s and Foo as
// c-note: Foo_s. The const attribute on foo/foo2 is dropped. init and
// c-note: init2 are var globals read and written through temps inside
// c-note: unsafe.
struct X_s { a: i32, b: i32, c: i32, d: i32, e: i32, f: ptr i32 }
struct Foo_s { p: ptr i32, x: X_s }
var init: ptr Foo_s = null;
var init2: ptr Foo_s = null;
extern "C" {
    fn foo(x: X_s) -> X_s;
    fn foo2(x: Foo_s) -> Foo_s;
}
fn bar1() -> void {
    var src: X_s = X_s { a: 0, b: 0, c: 0, d: 0, e: 0, f: null };
    var dstinit: ptr Foo_s = null;
    unsafe {
        var srcinit: ptr Foo_s = init2;
        dstinit = init;
        src = (*srcinit).x;
    }
    var res: X_s = foo(src);
    unsafe {
        (*dstinit).x = res;
    }
}
fn bar2() -> void {
    var src: X_s = X_s { a: 0, b: 0, c: 0, d: 0, e: 0, f: null };
    var both: ptr Foo_s = null;
    unsafe {
        both = init;
        src = (*both).x;
    }
    var res: X_s = foo(src);
    unsafe {
        (*both).x = res;
    }
}
fn bar3() -> void {
    var src: Foo_s = Foo_s { p: null, x: X_s { a: 0, b: 0, c: 0, d: 0, e: 0, f: null } };
    var dstinit: ptr Foo_s = null;
    unsafe {
        var srcinit: ptr Foo_s = init2;
        dstinit = init;
        src = *srcinit;
    }
    var res: Foo_s = foo2(src);
    unsafe {
        *dstinit = res;
    }
}
