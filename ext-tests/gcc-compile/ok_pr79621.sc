// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr79621.c
// tags: portable c89
// c-note: The ((zb != 0) ? b5 : gv) && (b5 /= e7) expression is
// c-note: sequenced preserving the short-circuit: lhs is formed
// c-note: first, then b5 /= e7 runs only when lhs is nonzero. zb and
// c-note: e7 are var parameters because the body assigns them. The
// c-note: global b5 is accessed inside unsafe.
var b5: i32 = 0;
fn h6(var zb: i32, var e7: i32) -> void {
    unsafe {
        while (b5 > 0) {
            for (var gv: i32 = 1; gv < 4; gv = gv + 1) {
                var lhs: i32 = 0;
                if (zb != 0) {
                    lhs = b5;
                } else {
                    lhs = gv;
                }
                if (lhs != 0) {
                    b5 = (b5 / e7);
                }
                zb = 0;
            }
            e7 = 0;
        }
    }
}
