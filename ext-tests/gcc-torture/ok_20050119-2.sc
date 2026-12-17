// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20050119-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the mode(__byte__) attributes are dropped; the test only
// c-note: checks field values. foo's parameter is renamed sval (s would
// c-note: collide with struct S in SafeC). Field reads are unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
enum E {
    A,
    B,
    C,
    D,
}
struct S { a: E, b: E, c: E, d: E }
fn foo(sval: ptr S) -> E {
    unsafe {
        if ((*sval).a != (*sval).b) {
            abort();
        }
        if ((*sval).c != E.C) {
            abort();
        }
        return (*sval).d;
    }
}
fn main() -> i32 {
    var arr: [2]S = [S { a: E.B, b: E.B, c: E.C, d: E.D }, S { a: E.D, b: E.C, c: E.B, d: E.A }];
    if (foo((&arr[0]) as ptr S) != E.D) {
        abort();
    }
    exit(0);
    return 0;
}
