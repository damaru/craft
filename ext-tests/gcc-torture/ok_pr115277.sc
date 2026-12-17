// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr115277.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_expect(e, 1) is rewritten as the plain condition e;
// c-note: the function name test is reserved in SafeC and becomes test_fn
// c-note: (test2 becomes test2_fn); writes to and reads of the var global
// c-note: array are in unsafe.
extern "C" {
    fn abort() -> void;
}
var garray: [1000]i32 = [0, ..];
fn test_fn(a: i32) -> void {
    if (a > 3) {
        return;
    }
    for (var i: i32 = 0; i < a; i += 1) {
        unsafe {
            garray[i] = i;
        }
    }
}
fn test2_fn(a: i32) -> void {
    if (a > 10) {
        return;
    }
    for (var i: i32 = 0; i < a; i += 1) {
        unsafe {
            garray[i] = i;
        }
    }
}
fn main() -> i32 {
    test_fn(1);
    test_fn(2);
    test_fn(3);
    test2_fn(10);
    var av: i32 = 0;
    unsafe {
        av = garray[9];
    }
    if (av != 9) {
        abort();
    }
    return 0;
}
