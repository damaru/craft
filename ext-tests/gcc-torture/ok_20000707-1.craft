// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000707-1.c
// tags: portable c89 needs-libc
// c-note: struct baz keeps its tag; bar passes x.b to foo; main initializes
// c-note: x with a struct literal { a: 3, b: 4, c: 5 }.
struct baz { a: i32, b: i32, c: i32 }
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn foo(a: i32, b: i32, c: i32) -> void {
    if (a != 4) {
        abort();
    }
}
fn bar(x: baz, b: i32, c: i32) -> void {
    foo(x.b, b, c);
}
fn main() -> i32 {
    var x: baz = baz { a: 3, b: 4, c: 5 };
    bar(x, 1, 2);
    exit(0);
    return 0;
}
