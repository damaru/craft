// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr52073.c
// tags: portable c89
// c-note: var-global accesses are inside unsafe; the ternaries and
// c-note: integer conditions are spelled with explicit != 0 tests.
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
var e: i32 = 0;
var f: i32 = 0;
fn foo(var x: i32) -> void {
    while (true) {
        var g: i32 = 0;
        unsafe {
            g = c;
        }
        if (x != 0) {
            var ev: i32 = 0;
            unsafe {
                ev = e;
            }
            if (ev != 0) {
                continue;
            }
            unsafe {
                while (a != 0) {
                    f = f - 1;
                }
            }
        } else {
            unsafe {
                for (b = 5; b != 0; b -= 1) {
                    d = g;
                    g = if (d == 0) { 1 } else { 0 };
                }
            }
        }
        if (g == 0) {
            x = 0;
        }
    }
}
