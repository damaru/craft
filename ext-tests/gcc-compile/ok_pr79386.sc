// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr79386.c
// tags: portable c89
// c-note: __UINTPTR_TYPE__ maps to usize; the integer-to-pointer
// c-note: cast for e is inside unsafe. The uninitialised g is
// c-note: zero-initialised. b += (a != 0) ? a : 1 is sequenced with
// c-note: an if. All global and dereference accesses are inside
// c-note: unsafe; &x is the parameter x cast to ptr i32.
var a: i32 = 0;
var b: i32 = 0;
fn foo(x: i32) -> i32 {
    unsafe {
        var c: i32 = 0;
        var d: ptr i32 = null;
        var e: ptr i32 = null;
        if (b == 0) {
            c = 0;
            e = ((&b) as ptr i32);
            d = ((&b) as ptr i32);
        } else {
            c = 1;
            for (var f: i32 = 0; f < 9; f = f + 1) {
                c = (c * 3);
            }
            e = (((c as usize)) as ptr i32);
            d = ((&x) as ptr i32);
        }
        *e = ((c < 3)) as i32;
        if (*e != 0) {
            var g: i32 = 0;
            if (a != 0) {
                b = (b + a);
            } else {
                b = (b + 1);
            }
            if ((g != 0) || (x != 0)) {
                *d = 0;
            }
            if (b >= 0) {
                if (g != 0) {
                    g = x;
                }
                var q: i32 = (*d / g);
                if (q != 0) {
                    while (true) {
                    }
                }
            }
        }
        return (b * (((a != 0) && (*d != 0)) as i32));
    }
}
