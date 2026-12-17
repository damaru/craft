// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/packed-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the packed attribute on the single short field is
// c-note: dropped (no layout is observed); struct t becomes
// c-note: Packed1 and the globals x1/t become var globals
// c-note: accessed in unsafe.
struct Packed1 {
    i: c_short
}
var x1_g: c_short = 17;
var t_g: Packed1 = Packed1 { i: 0 };
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f() -> void {
    unsafe {
        t_g.i = x1_g;
        if (t_g.i != (17 as c_short)) {
            abort();
        }
    }
}
fn main() -> i32 {
    f();
    exit(0);
    return 0;
}
