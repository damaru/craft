// source: refs/c-testsuite/tests/single-exec/00077.c
// tags: portable c89
// review: ok
// c-note: the array parameter int x[100] is a ptr i32; p[0] becomes *(p + 0);
// sizeof(x) in C is sizeof(void*) because the parameter decays, written here
// as sizeof(ptr i32)
fn foo(x: ptr i32) -> i32 { unsafe {
    var y: [100]i32 = [0, ..];
    var p: ptr i32 = null;
    y[0] = 2000;
    if (*(x + 0) != 1000) { return 1; }
    p = x;
    if (*p != 1000) { return 2; }
    p = raw_ptr(y);
    if (*p != 2000) { return 3; }
    if (sizeof(ptr i32) != sizeof(ptr void)) { return 4; }
    if (sizeof([100]i32) <= sizeof(ptr i32)) { return 5; }
    return 0;
} }
fn main() -> i32 {
    var x: [100]i32 = [0, ..];
    x[0] = 1000;
    return foo(raw_ptr(x));
}
