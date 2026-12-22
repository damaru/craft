// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030110-1.c
// tags: portable c89 needs-libc
// c-note: extern char bpp becomes a zero-initialised var global read in
// c-note: unsafe; each do{}while(0) wrapper is dropped (it runs once);
// c-note: the empty while(cond) loops are written as while(true) with a
// c-note: break on a zero mask; hex constants are folded to decimal.
var bpp: c_char = 0;
extern "C" {
    fn inb(port: i32) -> i32;
}
fn foo() -> void {
    var bppv: c_char = 0;
    unsafe {
        bppv = bpp;
    }
    if (bppv == (32 as c_char)) {
        if (2 < 8) {
            while (true) {
                var w: i32 = inb(39656);
                var s: i32 = 256 >> 3;
                if ((w & s) == 0) {
                    break;
                }
            }
        } else {
            while (true) {
                var w: i32 = inb(39656);
                var s: i32 = 256 >> 2;
                if ((w & s) == 0) {
                    break;
                }
            }
        }
    } else {
        while (true) {
            var w: i32 = inb(39656);
            var s: i32 = 256 >> 1;
            if ((w & s) == 0) {
                break;
            }
        }
    }
    if (8 < 8) {
        while (true) {
            var w: i32 = inb(39656);
            var s: i32 = 256 >> 9;
            if ((w & s) == 0) {
                break;
            }
        }
    }
}
