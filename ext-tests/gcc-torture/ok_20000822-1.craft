// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000822-1.c
// tags: portable c99 needs-libc
// c-note: param fn is renamed cb (fn is reserved). GNU nested function f2 is lifted to a top-level fn; its captured
// c-note: local i is reached through the file-scope pointer g_i. Pointer
// c-note: dereferences and writing g_i are inside unsafe.
var g_i: ptr i32 = null;
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
fn f0(cb: (ptr i32) -> i32, p: ptr i32) -> i32 {
    return cb(p);
}
fn f2(p: ptr i32) -> i32 {
    unsafe {
        *g_i = 1;
        return *p + 1;
    }
}
fn f1() -> i32 {
    var i: i32 = 0;
    unsafe {
        g_i = (&i) as ptr i32;
        return f0(f2, (&i) as ptr i32);
    }
}
fn main() -> i32 {
    if (f1() != 2) {
        abort();
    }
    exit(0);
    return 0;
}
