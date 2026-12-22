// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr46248.c
// tags: portable c99
// c-note: the const locals l1..l7 chain is kept as written. The
// c-note: x[...] reads and the two x[...] updates are sequenced
// c-note: inside unsafe with i32 temps; z->s is read into a temp
// c-note: before the comparison. The ternaries are sequenced through
// c-note: abs temps a_abs/b_abs/c_abs and a sign temp.
struct S {
    s: i32
}
fn foo(x: ptr c_uchar, y: i32, z: ptr S) -> void {
    const l1: i32 = y;
    const l2: i32 = y + l1;
    const l3: i32 = y + l2;
    const l4: i32 = y + l3;
    const l5: i32 = y + l4;
    const l6: i32 = y + l5;
    const l7: i32 = y + l6;
    for (var i: i32 = 0; i < 8; i += 1) {
        var a: i32 = 0;
        var b: i32 = 0;
        var c: i32 = 0;
        var d: i32 = 0;
        unsafe {
            a = (x[l3 as usize] as i32) - (x[l4 as usize] as i32);
            b = (x[l4 as usize] as i32) - (x[l5 as usize] as i32);
            c = (x[l5 as usize] as i32) - (x[l6 as usize] as i32);
            var a_neg: i32 = 0 - a;
            var a_abs: i32 = a;
            if (a_neg > a) {
                a_abs = a_neg;
            }
            var b_neg: i32 = 0 - b;
            var b_abs: i32 = b;
            if (b_neg > b) {
                b_abs = b_neg;
            }
            var c_neg: i32 = 0 - c;
            var c_abs: i32 = c;
            if (c_neg > c) {
                c_abs = c_neg;
            }
            d = b_abs - (((a_abs + c_abs) >> 1));
        }
        var zs: i32 = 0;
        unsafe {
            zs = (*z).s;
        }
        if (d < zs * 2) {
            var sign: i32 = -1;
            if ((0 - b) > 0) {
                sign = 1;
            }
            var v: i32 = d * sign;
            var addv: c_uchar = (v >> 3) as c_uchar;
            unsafe {
                x[l2 as usize] = (x[l2 as usize] + addv) as c_uchar;
                x[l7 as usize] = (x[l7 as usize] - addv) as c_uchar;
            }
        }
    }
}
