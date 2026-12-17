// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/compare-fp-3.c
// tags: portable c99 needs-cpp gcc-ext
// c-note: __builtin_isunordered(a, b) becomes a != a || b != b.
// c-note: the empty then-branches of test4-test7 become early returns.
// c-note: link_error0/link_error1 are defined (the !__OPTIMIZE__ branch).
fn link_error0() -> void {
    return;
}
fn link_error1() -> void {
    return;
}
fn isunord(a: f32, b: f32) -> bool {
    return a != a || b != b;
}
fn test1(x: f32, y: f32) -> void {
    if ((x == y) && (x != y)) {
        link_error0();
    }
}
fn test2(x: f32, y: f32) -> void {
    if ((x < y) && (x > y)) {
        link_error0();
    }
}
fn test3(x: f32, y: f32) -> void {
    if ((x < y) && (y < x)) {
        link_error0();
    }
}
fn test4(x: f32, y: f32) -> void {
    if ((x == y) || (x != y)) {
        return;
    }
    link_error1();
}
fn test5(x: f32, y: f32) -> void {
    if (isunord(x, y) || (x >= y) || (x < y)) {
        return;
    }
    link_error1();
}
fn test6(x: f32, y: f32) -> void {
    if (isunord(y, x) || (x <= y) || (y < x)) {
        return;
    }
    link_error1();
}
fn test7(x: f32, y: f32) -> void {
    if (isunord(x, y) || (!isunord(x, y))) {
        return;
    }
    link_error1();
}
fn all_tests(x: f32, y: f32) -> void {
    test1(x, y);
    test2(x, y);
    test3(x, y);
    test4(x, y);
    test5(x, y);
    test6(x, y);
    test7(x, y);
}
fn main() -> i32 {
    all_tests(0.0 as f32, 0.0 as f32);
    all_tests(1.0 as f32, 2.0 as f32);
    all_tests(4.0 as f32, 3.0 as f32);
    return 0;
}
