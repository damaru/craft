// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr42231.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the static int max global becomes var int max_g read and
// c-note: written in unsafe; __attribute__((noinline)) is dropped.
// c-note: function pointers become (i32) -> i32 parameters/values.
extern "C" {
    fn abort() -> void;
}
var max_g: i32 = 0;
fn storemax(i: i32) -> void {
    var cur: i32 = 0;
    unsafe {
        cur = max_g;
        if (i > cur) {
            max_g = i;
        }
    }
}
fn CallFunctionRec(fun: (i32) -> i32, depth: i32) -> i32 {
    if (fun(depth) == 0) {
        return 0;
    }
    if (depth < 10) {
        CallFunctionRec(fun, depth + 1);
    }
    return 1;
}
fn CallFunction(fun: (i32) -> i32) -> i32 {
    var r1: i32 = CallFunctionRec(fun, 1);
    var r2: i32 = fun(0);
    if (r1 != 0 && r2 == 0) {
        return 1;
    }
    return 0;
}
fn callback(depth: i32) -> i32 {
    storemax(depth);
    return (depth != 0) as i32;
}
fn main() -> i32 {
    CallFunction(callback);
    var mv: i32 = 0;
    unsafe {
        mv = max_g;
    }
    if (mv != 10) {
        abort();
    }
    return 0;
}
