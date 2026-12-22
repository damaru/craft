// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000717-5.c
// tags: portable c89 needs-libc
// c-note: typedef struct trio becomes struct trio; main initializes t with
// c-note: a struct literal; bar's C definition falls off the non-void end
// c-note: after its abort test, so an unreachable return 0 is added (its
// c-note: result is unused by the callers).
struct trio { a: i32, b: i32, c: i32 }
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn bar(i: i32, j: i32, k: i32, t: trio) -> i32 {
    if (t.a != 1 || t.b != 2 || t.c != 3 || i != 4 || j != 5 || k != 6) {
        abort();
    }
    return 0;
}
fn foo(t: trio, i: i32, j: i32, k: i32) -> i32 {
    return bar(i, j, k, t);
}
fn main() -> i32 {
    var t: trio = trio { a: 1, b: 2, c: 3 };
    foo(t, 4, 5, 6);
    exit(0);
    return 0;
}
