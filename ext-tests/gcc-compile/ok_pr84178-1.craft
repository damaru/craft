// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr84178-1.c
// tags: portable c89
// c-note: the do-while is rewritten as while (true) with a break when
// c-note: *jr != 0; !!h4 and the ternary are sequenced through locals,
// c-note: with operands widened to i32 (the C promotions) before the cast
// c-note: to c_uchar. mu is a var parameter; dereferences are in unsafe.
var zy: i32 = 0;
var h4: i32 = 0;
fn r8(var mu: c_long, jr: ptr i32, fi: ptr i32, dv: c_short) -> void {
    unsafe {
        while (true) {
            var tx: i32 = 1;
            if (h4 != 0) {
                tx = zy / h4;
            }
            mu = tx as c_long;
            var uch: i32 = (mu as c_uchar) as i32;
            var bound: i32 = (254 as i32) >> (dv as i32);
            var lhs: i32 = 0;
            if (uch > bound) {
                lhs = 0;
            } else {
                lhs = (tx as c_uchar) as i32;
            }
            *jr = lhs + *fi;
            if (*jr != 0) {
                break;
            }
        }
        r8(mu, jr, fi, 1 as c_short);
    }
}
