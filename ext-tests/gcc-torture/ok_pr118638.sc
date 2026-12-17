// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr118638.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the bool x != -3 is converted to i32 with as; *= is sequenced as
// c-note: a plain multiplication assignment; noipa dropped.
extern "C" {
    fn abort() -> void;
}
fn foo(x: i32) -> i32 {
    var a: i32 = ((x != (0 - 3)) as i32);
    a = a * 3;
    var b: i32 = (2 * x) - 9;
    a = a + b;
    a = ~a;
    var c: i32 = a & 1;
    return 0 - c;
}
fn main() -> i32 {
    if (foo(0) != 0 - 1) {
        abort();
    }
    return 0;
}
