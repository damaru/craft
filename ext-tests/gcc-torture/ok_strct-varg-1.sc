// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/strct-varg-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: SafeC has no variadic functions or va_arg; the single
// c-note: call f(2, a, 3, b) is concretized to f(attr, a0, mid,
// c-note: a1) checking the arguments in the same order.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct S_s { x: i32, y: i32 }
fn f(attr: i32, a0: S_s, mid: i32, a1: S_s) -> void {
    if (attr != 2) {
        abort();
    }
    if (a0.x != 0xaaaa || a0.y != 0x5555) {
        abort();
    }
    if (mid != 3) {
        abort();
    }
    if (a1.x != 0xffff || a1.y != 0x1111) {
        abort();
    }
}
fn main() -> i32 {
    var a: S_s = S_s { x: 0, y: 0 };
    var b: S_s = S_s { x: 0, y: 0 };
    a.x = 0xaaaa;
    a.y = 0x5555;
    b.x = 0xffff;
    b.y = 0x1111;
    f(2, a, 3, b);
    exit(0);
    return 0;
}
