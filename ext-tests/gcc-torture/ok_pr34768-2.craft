// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr34768-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the noinline/const attributes are dropped. The function
// c-note: test is renamed test_fn (test is reserved) and the
// c-note: conditional function-pointer call (c ? foo : bar)()
// c-note: becomes an if/else call whose result is kept in res. The
// c-note: global x is accessed inside unsafe, with tmp sequenced
// c-note: before the call as in C.
extern "C" {
    fn abort() -> void;
}
var x: i32 = 0;
fn foo() -> i32 {
    unsafe {
        x = -x;
    }
    return 0;
}
fn bar() -> i32 {
    return 0;
}
fn test_fn(c: i32) -> i32 {
    var tmp: i32 = 0;
    unsafe {
        tmp = x;
    }
    var res: i32 = 0;
    if (c != 0) {
        res = foo();
    } else {
        res = bar();
    }
    var xv: i32 = 0;
    unsafe {
        xv = x;
    }
    return tmp + xv + res;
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
