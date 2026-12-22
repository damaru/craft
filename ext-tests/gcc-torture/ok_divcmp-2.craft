// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/divcmp-2.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
}
fn test1(x: i32) -> i32 {
    if (x / 10 == 2) {
        return 1;
    }
    return 0;
}
fn test2(x: i32) -> i32 {
    if (x / 10 == 0) {
        return 1;
    }
    return 0;
}
fn test3(x: i32) -> i32 {
    if (x / 10 == -2) {
        return 1;
    }
    return 0;
}
fn test4(x: i32) -> i32 {
    if (x / -10 == 2) {
        return 1;
    }
    return 0;
}
fn test5(x: i32) -> i32 {
    if (x / -10 == 0) {
        return 1;
    }
    return 0;
}
fn test6(x: i32) -> i32 {
    if (x / -10 == -2) {
        return 1;
    }
    return 0;
}
fn main() -> i32 {
    if (test1(19) != 0) { abort(); }
    if (test1(20) != 1) { abort(); }
    if (test1(29) != 1) { abort(); }
    if (test1(30) != 0) { abort(); }
    if (test2(-10) != 0) { abort(); }
    if (test2(-9) != 1) { abort(); }
    if (test2(9) != 1) { abort(); }
    if (test2(10) != 0) { abort(); }
    if (test3(-30) != 0) { abort(); }
    if (test3(-29) != 1) { abort(); }
    if (test3(-20) != 1) { abort(); }
    if (test3(-19) != 0) { abort(); }
    if (test4(-30) != 0) { abort(); }
    if (test4(-29) != 1) { abort(); }
    if (test4(-20) != 1) { abort(); }
    if (test4(-19) != 0) { abort(); }
    if (test5(-10) != 0) { abort(); }
    if (test5(-9) != 1) { abort(); }
    if (test5(9) != 1) { abort(); }
    if (test5(10) != 0) { abort(); }
    if (test6(19) != 0) { abort(); }
    if (test6(20) != 1) { abort(); }
    if (test6(29) != 1) { abort(); }
    if (test6(30) != 0) { abort(); }
    return 0;
}
