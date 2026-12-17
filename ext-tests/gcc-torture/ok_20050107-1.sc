// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20050107-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the mode(byte) attribute on the enum fields is dropped; the
// c-note: test only checks the field values. The local struct value is
// c-note: named sval (s would collide with struct S in SafeC).
extern "C" {
    fn abort() -> void;
}
enum B {
    C = 1,
    D = 2,
}
struct S { a: B, b: B }
fn foo(x: ptr S) -> void {
    unsafe {
        if ((*x).a != B.C || (*x).b != B.D) {
            abort();
        }
    }
}
fn main() -> i32 {
    var sval: S = S { a: B.C, b: B.D };
    foo((&sval) as ptr S);
    return 0;
}
