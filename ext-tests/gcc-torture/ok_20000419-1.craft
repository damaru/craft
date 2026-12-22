// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000419-1.c
// tags: portable c89 needs-libc
// c-note: struct foo renamed Foo; sister's (f.b == b) bool is cast to i32
// c-note: for brother's int parameter; the abort test is a != 0.
struct Foo { a: i32, b: i32, c: i32 }
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn brother(a: i32, b: i32, c: i32) -> void {
    if (a != 0) {
        abort();
    }
}
fn sister(f: Foo, b: i32, c: i32) -> void {
    brother((f.b == b) as i32, b, c);
}
fn main() -> i32 {
    var f: Foo = Foo { a: 7, b: 8, c: 9 };
    sister(f, 1, 2);
    exit(0);
    return 0;
}
