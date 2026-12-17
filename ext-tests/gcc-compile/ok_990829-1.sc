// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/990829-1.c
// tags: portable c89
// c-note: the 16-bit bit-fields a/b become plain i32 fields: layout
// c-note: and sizeof are not observed, only the comparison assignment.
// c-note: bar has implicit int return in C; a return 0 is added.
struct xs { a: i32, b: i32, c: i32 }
extern "C" {
    fn foo(p: ptr xs) -> void;
}
fn bar() -> i32 {
    var y: xs = xs { a: 0, b: 0, c: 0 };
    var lt: bool = 1 < y.a;
    if (lt) {
        y.b = 1;
    } else {
        y.b = 0;
    }
    foo((&y) as ptr xs);
    return 0;
}
