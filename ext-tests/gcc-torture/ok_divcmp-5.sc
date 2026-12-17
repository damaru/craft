// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/divcmp-5.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
}
fn always_one_1(a: i32) -> i32 {
    if (a / 100 >= -999999999) {
        return 1;
    }
    return 0;
}
fn always_one_2(a: i32) -> i32 {
    if (a / 100 < -999999999) {
        return 0;
    }
    return 1;
}
fn main() -> i32 {
    if (always_one_1(0) != 1) {
        abort();
    }
    if (always_one_2(0) != 1) {
        abort();
    }
    return 0;
}
