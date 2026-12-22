// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr53163.c
// tags: portable c89
// c-note: var-global accesses and the struct assignment b = f are
// c-note: inside unsafe; loop counters are pre-declared locals.
struct S {
    s: i32
}
var b: S = S { s: 0 };
var f: S = S { s: 0 };
var a: i32 = 0;
var c: i32 = 0;
fn foo() -> void {
    var d: i32 = 0;
    var e: i32 = 0;
    for (d = 4; d < 19; d += 1) {
        for (e = 2; e >= 0; e -= 1) {
            unsafe {
                a = 0;
                a = 1;
            }
        }
    }
}
fn bar() -> void {
    var g: i32 = 0;
    var h: i32 = 0;
    var i: i32 = 0;
    for (i = 1; i >= 0; i -= 1) {
        unsafe {
            b = f;
        }
        for (g = 0; g <= 1; g += 1) {
            var cv: i32 = 0;
            unsafe {
                cv = c;
            }
            if (cv != 0) {
                break;
            }
            for (h = 0; h <= 1; h += 1) {
                foo();
            }
            foo();
        }
    }
}
