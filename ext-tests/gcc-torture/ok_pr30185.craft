// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr30185.c
// tags: portable c89 needs-libc
// c-note: typedef struct S ... S becomes struct S directly.
// c-note: Field access on the call result (foo(a, b).b) is kept.
extern "C" {
    fn abort() -> void;
}
struct S { a: c_char, b: c_longlong }
fn foo(x: S, y: S) -> S {
    var z: S = S { a: 0, b: 0 };
    z.b = x.b / y.b;
    return z;
}
fn main() -> i32 {
    var a: S = S { a: 0, b: 0 };
    var b: S = S { a: 0, b: 0 };
    a.b = 32 as c_longlong;
    b.b = 4 as c_longlong;
    if (foo(a, b).b != (8 as c_longlong)) {
        abort();
    }
    a.b = 0 as c_longlong - (8 as c_longlong);
    b.b = 0 as c_longlong - (2 as c_longlong);
    if (foo(a, b).b != (4 as c_longlong)) {
        abort();
    }
    return 0;
}
