// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000706-5.c
// tags: portable c89 needs-libc
// c-note: struct baz keeps its tag; global struct baz *c becomes var c:
// c-note: ptr baz = null; foo copies its by-value parameter a into local la
// c-note: so c = &la points at the copy; storing c and bar's field reads
// c-note: through c are inside unsafe.
struct baz { a: i32, b: i32, c: i32 }
var c: ptr baz = null;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn bar(b: i32) -> void {
    unsafe {
        if ((*c).a != 1 || (*c).b != 2 || (*c).c != 3 || b != 4) {
            abort();
        }
    }
}
fn foo(a: baz, b: i32) -> void {
    var la: baz = a;
    unsafe {
        c = (&la) as ptr baz;
    }
    bar(b);
}
fn main() -> i32 {
    var a: baz = baz { a: 0, b: 0, c: 0 };
    a.a = 1;
    a.b = 2;
    a.c = 3;
    foo(a, 4);
    exit(0);
    return 0;
}
