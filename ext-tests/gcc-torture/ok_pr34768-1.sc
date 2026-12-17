// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr34768-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the noinline/const attributes are dropped. The function
// c-note: test is renamed test_fn (test is reserved) and the
// c-note: conditional function-pointer call (c ? foo : bar)()
// c-note: becomes an if/else call. The global x is accessed inside
// c-note: unsafe, with tmp sequenced before the call as in C.
extern "C" {
    fn abort() -> void;
}
var x: i32 = 0;
fn foo() -> void {
    unsafe {
        x = -x;
    }
}
fn bar() -> void {
}
fn test_fn(c: i32) -> i32 {
    var tmp: i32 = 0;
    unsafe {
        tmp = x;
    }
    if (c != 0) {
        foo();
    } else {
        bar();
    }
    var xv: i32 = 0;
    unsafe {
        xv = x;
    }
    return tmp + xv;
}
fn main() -> i32 {
    unsafe {
        x = 1;
    }
    if (test_fn(1) != 0) {
        abort();
    }
    return 0;
}
