// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr113228.c
// tags: portable c89
// c-note: var globals are read and written inside unsafe via locals.
// c-note: int k[3] = {} becomes a zero-filled local array.
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
var i: i32 = 0;
fn foo() -> void {
    var k: [3]i32 = [0, 0, 0];
    var l: ptr i32 = null;
    unsafe {
        l = (&a) as ptr i32;
    }
    while (true) {
        unsafe {
            d = 0;
        }
        var cv: i32 = 0;
        unsafe {
            cv = c;
        }
        if (cv == 0) {
            break;
        }
        unsafe {
            i = 0;
        }
        while (true) {
            var iv: i32 = 0;
            unsafe {
                iv = i;
            }
            if (iv > 9) {
                break;
            }
            unsafe {
                b = 1;
            }
            while (true) {
                var bv: i32 = 0;
                unsafe {
                    bv = b;
                }
                if (bv > 4) {
                    break;
                }
                var kb: bool = k[0] == 0;
                k[0] = kb as i32;
                unsafe {
                    b += 1;
                }
            }
            unsafe {
                var dv: usize = d as usize;
                *l = (*l) | k[dv];
                i += 1;
            }
        }
        unsafe {
            c -= 1;
        }
    }
}
