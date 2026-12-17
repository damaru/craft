// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000717-3.c
// tags: portable c89 needs-libc
// c-note: K&R p parameter normalized to ptr i32; locals x/a initialized 0;
// c-note: p[0] reads/writes and reading global c are inside unsafe; global
// c-note: c is never written and becomes const.
const c: i32 = -1;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn foo(p: ptr i32) -> i32 {
    unsafe {
        var x: i32 = 0;
        var a: i32 = 0;
        a = p[0];
        x = a + 5;
        a = c;
        p[0] = x - 15;
        return a;
    }
}
fn main() -> i32 {
    var b: i32 = 1;
    var a: i32 = foo((&b) as ptr i32);
    if (a != -1 || b != (1 + 5 - 15)) {
        abort();
    }
    exit(0);
    return 0;
}
