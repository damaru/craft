// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/950621-1.c
// tags: portable c89 needs-libc
// c-note: Struct tag s becomes struct_s (a tag and a variable share
// c-note: one namespace). sp && ... short-circuits on null; field
// c-note: accesses through sp are (*sp).field inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct struct_s { a: i32, b: i32, dummy: ptr struct_s }
fn f(sp: ptr struct_s) -> i32 {
    unsafe {
        if (sp == null) {
            return 0;
        }
        if (((*sp).a == 0 - 1) && ((*sp).b == 0 - 1)) {
            return 1;
        }
    }
    return 0;
}
fn main() -> i32 {
    var x: struct_s = struct_s { a: 0, b: 0, dummy: null };
    x.a = 0 - 1;
    x.b = 0 - 1;
    if (f((&x) as ptr struct_s) == 0) {
        abort();
    }
    exit(0);
    return 0;
}
