// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20021118-1.c
// tags: portable c89 needs-libc
// c-note: C tag struct s renamed S because SafeC types and values share one
// c-note: namespace and locals/params are named s.
struct S {
    f: [4]i32,
}
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn foo(s: S, x1: i32, x2: i32, x3: i32, x4: i32, x5: i32, x6: i32, x7: i32) -> i32 {
    return s.f[3] + x7;
}
fn main() -> i32 {
    var s: S = S { f: [1, 2, 3, 4] };
    if (foo(s, 100, 200, 300, 400, 500, 600, 700) != 704) {
        abort();
    }
    exit(0);
    return 0;
}
