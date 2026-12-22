// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr60655-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the dg -fdata-sections options line is dropped
// c-note: (harness options). __SIZE_TYPE__ is spelled usize in
// c-note: the hand-written memcpy extern declaration. The extern
// c-note: short global_precision is given storage as a var
// c-note: global (extern data declarations are not accepted).
// c-note: register is dropped. r1 and r2 are var parameters
// c-note: because the body steps them; the pointer arithmetic,
// c-note: dereferences and post-decrements are sequenced inside
// c-note: unsafe. The do-while becomes a while loop testing the
// c-note: decremented precision at the end. mp_compare and
// c-note: upton_modmult fall off the end in C when their loops
// c-note: finish; return 0 is added to each. The static arrays
// c-note: are var globals sized 162 and 324 (the C sizes
// c-note: ((1280+(2*8))/8) and that doubled), read inside unsafe
// c-note: where their addresses are taken.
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
