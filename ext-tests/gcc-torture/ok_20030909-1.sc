// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030909-1.c
// tags: portable c89 needs-libc
// c-note: test is renamed ctest (test is a reserved identifier); the nested
// c-note: goto a/goto b chain is rewritten with the identical nested ifs.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn ctest(x: i32, y: i32) -> void {
    if (x == y) {
        abort();
    }
}
fn foo(x: i32, y: i32) -> void {
    if (x == y) {
        if (x == y) {
            if (x != y) {
                ctest(x, y);
            }
        } else {
            if (x != y) {
                ctest(x, y);
            }
        }
    }
}
fn main() -> i32 {
    foo(0, 0);
    exit(0);
    return 0;
}
