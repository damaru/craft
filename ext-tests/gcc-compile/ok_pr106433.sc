// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr106433.c
// tags: portable c89 gcc-ext
// c-note: the simd/noipa attributes are dropped (no SafeC
// c-note: equivalent); the plain integer body is kept. x is copied
// c-note: to a local because parameters are immutable. Taking the
// c-note: address of the local and storing it in the global p is
// c-note: done in unsafe; the C for(;;) becomes while(true).
var m: i32 = 0;
var p: ptr i32 = null;
fn bar(x: i32) -> i32 {
    var xv: i32 = x;
    if (xv != 0) {
        var mv: i32 = 0;
        unsafe {
            mv = m;
        }
        if (mv < 1) {
            while (true) {
                var mv2: i32 = 0;
                unsafe {
                    mv2 = m;
                }
                if (!(mv2 < 1)) {
                    break;
                }
                unsafe {
                    m = mv2 + 1;
                }
                xv += 1;
            }
        }
        var xp: ptr i32 = (&xv) as ptr i32;
        unsafe {
            p = xp;
        }
        while (true) {
            var mv3: i32 = 0;
            unsafe {
                mv3 = m;
                m = mv3 + 1;
            }
        }
    }
    return 0;
}
fn foo(x: i32) -> i32 {
    return bar(x);
}
