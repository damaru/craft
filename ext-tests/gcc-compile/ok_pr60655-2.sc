// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr60655-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __SIZE_TYPE__ is spelled usize in the hand-written
// c-note: memcpy extern declaration. The extern short
// c-note: global_precision is given storage as a var global
// c-note: (extern data declarations are not accepted). register
// c-note: is dropped. r1 and r2 are var parameters because the
// c-note: body steps them; the pointer arithmetic, dereferences
// c-note: and post-decrements are sequenced inside unsafe. The
// c-note: do-while becomes a while loop testing the decremented
// c-note: precision at the end. mp_compare and upton_modmult fall
// c-note: off the end in C when their loops finish; return 0 is
// c-note: added to each. The static arrays are var globals sized
// c-note: 162 and 324 (the C sizes ((1280+(2*8))/8) and that
// c-note: doubled), read inside unsafe where their addresses are
// c-note: taken.
type unit = c_uchar;
type unitptr = ptr unit;
var global_precision: c_short = 0;
extern "C" {
    fn memcpy(dest: ptr void, src: ptr const void, n: usize) -> ptr void;
}
fn mp_compare(var r1: ptr const c_uchar, var r2: ptr const c_uchar) -> c_short {
    var precision: c_short = 0;
    unsafe {
        precision = global_precision;
    }
    unsafe {
        r1 = (r1 + (precision as usize)) - 1;
        r2 = (r2 + (precision as usize)) - 1;
    }
    while (true) {
        var v1: c_uchar = 0;
        var v2: c_uchar = 0;
        unsafe {
            v1 = *r1;
            v2 = *r2;
        }
        if (v1 < v2) {
            return (0 - 1) as c_short;
        }
        var w1: c_uchar = 0;
        var w2: c_uchar = 0;
        unsafe {
            w1 = *r1;
            r1 = r1 - 1;
            w2 = *r2;
            r2 = r2 - 1;
        }
        if (w1 > w2) {
            return (1 as c_short);
        }
        precision = (precision - (1 as c_short));
        if (precision == (0 as c_short)) {
            break;
        }
    }
    return (0 as c_short);
}
var modulus: [162]unit = [0, ..];
var d_data: [324]unit = [0, ..];
fn upton_modmult(prod: unitptr, multiplicand: unitptr, multiplier: unitptr) -> i32 {
    var d: unitptr = null;
    var mp: unitptr = null;
    unsafe {
        d = (&d_data[0]) as unitptr;
        mp = (&modulus[0]) as unitptr;
    }
    var cmp: c_short = mp_compare(d, mp);
    while (cmp > (0 as c_short)) {
        var pv: ptr void = null;
        var dv: ptr const void = null;
        var gp: c_short = 0;
        unsafe {
            pv = prod as ptr void;
            dv = d as ptr const void;
            gp = global_precision;
        }
        memcpy(pv, dv, gp as usize);
        cmp = mp_compare(d, mp);
    }
    return 0;
}
