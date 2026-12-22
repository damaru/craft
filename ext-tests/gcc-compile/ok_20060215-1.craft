// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20060215-1.c
// tags: portable c89 gcc-ext
// c-note: the extern struct S *u, *v globals become defined var
// c-note: globals (extern var declarations are not available);
// c-note: noreturn on fn1 is dropped; the fn named test is
// c-note: renamed test_fn (test is reserved).
struct S {
    c: c_char,
    d: ptr S,
    e: ptr S
}
var u: ptr S = null;
var v: ptr S = null;
extern "C" {
    fn fn1(p: ptr S) -> void;
    fn fn2(p: ptr S) -> void;
}
fn fn3(x: ptr S) -> ptr S {
    var bad: bool = false;
    unsafe {
        bad = ((*x).c as i32) != 6;
    }
    if (bad) {
        var np: ptr S = null;
        fn1(np);
    }
    return x;
}
fn fn4(x: ptr S) -> i32 {
    var uv: ptr S = null;
    unsafe {
        uv = u;
    }
    if (x != uv) {
        return 3;
    }
    fn2(x);
    return 0;
}
fn test_fn(x: ptr S) -> i32 {
    var r: ptr S = null;
    var m: i32 = 0;
    unsafe {
        r = x;
        while (r != v) {
            var bad: bool = ((*r).c as i32) != 6;
            if (bad) {
                fn1(x);
            } else {
                var ep: ptr S = (*r).e;
                var fv: i32 = fn4(fn3(ep));
                m = m | (1 << (fv - 1));
            }
            r = (*fn3(r)).d;
        }
    }
    return m;
}
