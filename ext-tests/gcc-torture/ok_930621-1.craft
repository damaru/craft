// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930621-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: #if __INT_MAX__ < 2147483647 resolved to the else branch; the
// c-note: 18/14-bit fields become plain i32 fields (10 and 20 fit).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct FooB { x: i32, y: i32 }
fn f() -> i32 {
    var foo: FooB = FooB { x: 0, y: 0 };
    foo.x = 10;
    foo.y = 20;
    return foo.y;
}
fn main() -> i32 {
    if (f() != 20) {
        abort();
    }
    exit(0);
    return 0;
}
