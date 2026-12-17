// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr39120.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the global struct X is renamed x_g and foo local struct
// c-note: is lx (C local shadowed the global with the same name);
// c-note: __attribute__((noinline)) is dropped. Global access and
// c-note: the dereference store are in unsafe.
extern "C" {
    fn abort() -> void;
}
struct X_s {
    p: ptr i32
}
var x_g: X_s = X_s { p: null };
fn foo(p: ptr i32) -> X_s {
    var lx: X_s = X_s { p: p };
    return lx;
}
fn bar() -> void {
    var ip: ptr i32 = null;
    unsafe {
        ip = x_g.p;
        *ip = 1;
    }
}
fn main() -> i32 {
    var i: i32 = 0;
    unsafe {
        x_g = foo((&i) as ptr i32);
    }
    bar();
    if (i != 1) {
        abort();
    }
    return 0;
}
