// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/anon-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the anonymous nested struct/union members are flattened into
// c-note: outer_s (foo.a/foo.b become direct fields); the file-scope
// c-note: foo becomes a main local.
struct outer_s { x: i32, a: i32, b: i32 }
extern "C" {
    fn abort() diverges;
}
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    var foo: outer_s = outer_s { x: 0, a: 0, b: 0 };
    foo.b = 6;
    foo.a = 5;
    if (foo.b != 6) {
        abort();
    }
    return 0;
}
