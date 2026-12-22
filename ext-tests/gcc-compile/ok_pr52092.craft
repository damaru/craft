// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr52092.c
// tags: portable c89
// c-note: var-global reads and writes are inside unsafe; &f is taken
// c-note: inside unsafe. Integer conditions use explicit != 0 tests
// c-note: and the ternaries become if expressions.
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
var e: i32 = 0;
var f: i32 = 0;
var g: i32 = 0;
fn foo() -> void {
    while (true) {
        var h: ptr i32 = null;
        var i: i32 = 3;
        var j: ptr ptr i32 = (&h) as ptr ptr i32;
        var ev: i32 = 0;
        unsafe {
            ev = e;
        }
        if (ev != 0) {
            unsafe {
                c = if ((d != 0) || (a != 0)) { 1 } else { 0 };
                g = if (c != 0) { a } else { b };
                if (((i * g) as c_char) != (0 as c_char)) {
                    h = (&f) as ptr i32;
                    *h = 0;
                }
                **j = 0;
            }
        }
    }
}
