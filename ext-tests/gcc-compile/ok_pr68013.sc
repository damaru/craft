// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr68013.c
// tags: portable c89
// c-note: All of a through f are globals, so every read and write is
// c-note: sequenced inside unsafe temp blocks. The a || d predicate is
// c-note: spelled with != 0 and cast back to i32 for the ternary.
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
var e: i32 = 0;
var f: i32 = 0;
fn fn1() -> void {
    while (true) {
        var ev: i32 = 0;
        unsafe {
            ev = e;
        }
        if (ev == 0) {
            break;
        }
        unsafe {
            e = f;
        }
        while (true) {
            var bv: i32 = 0;
            unsafe {
                bv = b;
            }
            if (bv == 0) {
                break;
            }
            unsafe {
                b = a;
                f = 0;
                if ((a != 0) || (d != 0)) {
                    f = 0;
                } else {
                    f = c;
                }
            }
        }
        unsafe {
            d = 0;
        }
    }
}
