// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr84111.c
// tags: portable c89
// c-note: x, y and z are var parameters (assigned in the body); the
// c-note: goto lab is kept inside unsafe, where goto checks.
fn foo(var x: i32, var y: i32, var z: i32) -> void {
    var a: i32 = 0;
    var b: ptr i32 = null;
    unsafe {
        b = (&x) as ptr i32;
        while (a < 1) {
            var c: i32 = y;
            *b = x;
            lab: for (a = 0; a < 36; a += 1) {
                *b = 0;
                if (x != 0) {
                    y = 0;
                }
                while (c < 1) {
                }
            }
        }
        if (z < 33) {
            b = null;
            y += 1;
            z += 1;
            if ((x / *b) != 0) {
                goto lab;
            }
        }
    }
}
