// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/compare-3.c
// tags: portable c89
// c-note: the empty then-branches of test4-test6 become early returns.
// c-note: link_error0/link_error1 are defined (the !__OPTIMIZE__ branch).
fn link_error0() -> void {
    return;
}
fn link_error1() -> void {
    return;
}
fn test1(x: i32, y: i32) -> void {
    if ((x == y) && (x != y)) {
        link_error0();
    }
}
fn test2(x: i32, y: i32) -> void {
    if ((x < y) && (x > y)) {
        link_error0();
    }
}
fn test3(x: i32, y: i32) -> void {
    if ((x < y) && (y < x)) {
        link_error0();
    }
}
fn test4(x: i32, y: i32) -> void {
    if ((x == y) || (x != y)) {
        return;
    }
    link_error1();
}
fn test5(x: i32, y: i32) -> void {
    if ((x >= y) || (x < y)) {
        return;
    }
    link_error1();
}
fn test6(x: i32, y: i32) -> void {
    if ((x <= y) || (y < x)) {
        return;
    }
    link_error1();
}
fn all_tests(x: i32, y: i32) -> void {
    test1(x, y);
    test2(x, y);
    test3(x, y);
    test4(x, y);
    test5(x, y);
    test6(x, y);
}
fn main() -> i32 {
    all_tests(0, 0);
    all_tests(1, 2);
    all_tests(4, 3);
    return 0;
}
