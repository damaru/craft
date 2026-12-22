// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr21964-1.c
// tags: portable c89 needs-libc
// c-note: the postincrement in foo(n++, m - 1) only updates the dying
// c-note: parameter binding (the callee receives the old n, and n is not
// c-note: used afterwards), so the recursive call passes n unchanged.
// c-note: main gains an explicit return 0 (the C falls off the end).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn foo(n: i32, m: i32) -> void {
    if (m == 0) {
        exit(0);
    } else if (n != 0) {
        abort();
    } else {
        foo(n, m - 1);
    }
}
fn main() -> i32 {
    foo(0, 4);
    return 0;
}
