// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040820-1.c
// tags: portable c89 needs-libc
// c-note: test is a reserved name, so that fn is renamed testfn; the
// c-note: ternary (a ? 1 : 0) becomes an if expression.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn check(a: i32) -> void {
    if (a != 1) {
        abort();
    }
}
fn testfn(a: i32, b: i32) -> void {
    var av: i32 = if (a != 0) { 1 } else { 0 };
    var bv: i32 = if (b != 0) { 2 } else { 0 };
    check(av | bv);
}
fn main() -> i32 {
    testfn(1, 0);
    exit(0);
    return 0;
}
