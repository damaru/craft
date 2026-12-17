// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr43186.c
// tags: portable c89
// c-note: the nested for loops over predeclared a/b become while
// c-note: loops; n++ on the var global is inside unsafe.
var n: i32 = 0;
fn foo(i: i32) -> void {
    var a: i32 = 0;
    var b: i32 = 0;
    if (i == 0) {
        a = 1;
        while (a < 4) {
            if (a != 0) {
                b = 1;
                while (b < 3) {
                    foo(b);
                    b += 1;
                }
            }
            a += 1;
        }
    }
    unsafe {
        n = n + 1;
    }
}
