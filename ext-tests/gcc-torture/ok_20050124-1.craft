// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20050124-1.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
}
fn foo(i: i32, j: i32) -> i32 {
    var k: i32 = i + 1;
    if (j != 0) {
        if (k > 0) {
            k += 1;
        } else if (k < 0) {
            k -= 1;
        }
    }
    return k;
}
fn main() -> i32 {
    if (foo(-2, 0) != -1) {
        abort();
    }
    if (foo(-1, 0) != 0) {
        abort();
    }
    if (foo(0, 0) != 1) {
        abort();
    }
    if (foo(1, 0) != 2) {
        abort();
    }
    if (foo(-2, 1) != -2) {
        abort();
    }
    if (foo(-1, 1) != 0) {
        abort();
    }
    if (foo(0, 1) != 2) {
        abort();
    }
    if (foo(1, 1) != 3) {
        abort();
    }
    return 0;
}
