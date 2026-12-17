// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr52437.c
// tags: portable c89
// c-note: the bodiless fn2 prototype becomes an extern "C"
// c-note: declaration. The comma expression f = 0, j &= 11 is
// c-note: sequenced; var-global accesses are inside unsafe.
var f: i32 = 0;
var g: i32 = 0;
var i: i32 = 0;
var j: i32 = 0;
extern "C" {
    fn fn2() -> void;
}
fn fn1() -> void {
    while (true) {
        fn2();
        unsafe {
            j = 1;
            for (i = 0; i <= 3; i += 1) {
                for (g = 1; g >= 0; g -= 1) {
                    f = 0;
                    j = j & 11;
                }
            }
        }
    }
}
