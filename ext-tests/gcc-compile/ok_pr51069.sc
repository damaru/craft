// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr51069.c
// tags: portable c89
// c-note: the whole body is unsafe (var globals a..f are read and
// c-note: written throughout, including the recursive call site).
// c-note: for (; c; c--) ; is while (c != 0) c -= 1. The
// c-note: local loop variable d is renamed dl (shadowing).
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
var e: i32 = 0;
var f: i32 = 0;
extern "C" {
    fn bar() -> i32;
}
fn foo(x: i32) -> void {
    unsafe {
        while (true) {
            if (x == 0) {
                var dl: i32 = 0;
                for (dl = 6; dl >= 0; dl -= 1) {
                    while (b == 0) { }
                    if (e != 0) {
                        foo(x);
                        return;
                    }
                    if (f != 0) {
                        a = 0;
                        continue;
                    }
                    while (c != 0) {
                        c -= 1;
                    }
                }
            }
            if (bar() != 0) {
                break;
            }
            e = 0;
            if (x != 0) {
                while (true) { }
            }
        }
    }
}
