// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/950922-1.c
// tags: portable c89
// c-note: register is dropped; the local int f is renamed flg
// c-note: (it shadows the fn name). ap is a var parameter (the
// c-note: switch cases assign to it) and the static zeroes array
// c-note: becomes a file-scope var global. Comma expressions in
// c-note: the cases are sequenced (advance ap, then read through
// c-note: ap-8/ap-4 cast to the case type) inside unsafe. goto
// c-note: nosign targets an empty if statement and becomes the
// c-note: empty shared tail of each arm; the switch matches on
// c-note: the i32 codes of ch. goto error (a label at the end of
// c-note: f) becomes return 0. The repeated p->x/p->r blocks are
// c-note: kept per site inside unsafe; "0" and "." reach ptr
// c-note: const void through named str consts and raw_ptr.
struct sw {
    x: ptr const void,
    r: i32
}
struct sq {
    q_w: ptr sw,
    t: i32,
    z: i32
}
const zero_str: str = "0";
const dot_str: str = ".";
var zeroes: [16]c_char = [0, ..];
extern "C" {
    fn g(fp: ptr c_char, q: ptr sq) -> i32;
}
fn f(ch: i32, fp: ptr c_char, var ap: ptr c_char) -> i32 {
    var n: i32 = 0;
    var cp: ptr c_char = null;
    var p: ptr sw = null;
    var flg: i32 = 0;
    var prec: i32 = 0;
    var _double: f64 = 0.0;
    var expt: i32 = 0;
    var ndig: i32 = 0;
    var expstr: [7]c_char = [0, ..];
    var _uquad: c_ulonglong = 0;
    var q: sq = sq { q_w: null, t: 0, z: 0 };
    var wval: [8]sw = [sw { x: null, r: 0 }, ..];
    while (true) {
        match (ch) {
            100 => {
                unsafe {
                    ap = ap + 8;
                    var dpd: ptr f64 = ((ap - 8) as ptr f64);
                    _double = (*dpd) as f64;
                }
            }
            111 => { }
            117 => {
                if ((flg & 32) != 0) {
                    unsafe {
                        ap = ap + 8;
                        var dpl: ptr c_longlong = ((ap - 8) as ptr c_longlong);
                        _uquad = ((*dpl) as c_ulonglong);
                    }
                } else if ((flg & 16) != 0) {
                    unsafe {
                        ap = ap + 4;
                        var dpo: ptr c_long = ((ap - 4) as ptr c_long);
                        _uquad = ((*dpo) as c_ulonglong);
                    }
                } else if ((flg & 64) != 0) {
                    unsafe {
                        ap = ap + 4;
                        var dpi: ptr i32 = ((ap - 4) as ptr i32);
                        var iv: i32 = (*dpi);
                        _uquad = (((iv as c_short) as c_long) as c_ulonglong);
                    }
                } else {
                    unsafe {
                        ap = ap + 4;
                        var dpi2: ptr i32 = ((ap - 4) as ptr i32);
                        var iv2: i32 = (*dpi2);
                        _uquad = (((iv2) as c_long) as c_ulonglong);
                    }
                }
            }
            120 => {
                if ((flg & 32) != 0) {
                    unsafe {
                        ap = ap + 8;
                        var dpl: ptr c_longlong = ((ap - 8) as ptr c_longlong);
                        _uquad = ((*dpl) as c_ulonglong);
                    }
                } else if ((flg & 16) != 0) {
                    unsafe {
                        ap = ap + 4;
                        var dpo: ptr c_long = ((ap - 4) as ptr c_long);
                        _uquad = ((*dpo) as c_ulonglong);
                    }
                } else if ((flg & 64) != 0) {
                    unsafe {
                        ap = ap + 4;
                        var dpi: ptr i32 = ((ap - 4) as ptr i32);
                        var iv: i32 = (*dpi);
                        _uquad = (((iv as c_ushort) as c_long) as c_ulonglong);
                    }
                } else {
                    unsafe {
                        ap = ap + 4;
                        var dpi2: ptr i32 = ((ap - 4) as ptr i32);
                        var iv2: i32 = (*dpi2);
                        _uquad = (((iv2) as c_long) as c_ulonglong);
                    }
                }
            }
            default => { }
        }
        if ((flg & 256) == 0) {
        } else {
            if (ch >= 102) {
                if (_double == 0.0) {
                    if ((expt < ndig) || ((flg & 1) != 0)) {
                        n = ndig - 1;
                        if (n > 0) {
                            while (n > 16) {
                                unsafe {
                                    (*p).x = ((&zeroes[0]) as ptr const void);
                                    (*p).r = 16;
                                    q.z += 16;
                                    p = p + 1;
                                    q.t += 1;
                                    if (q.t >= 8) {
                                        if (g(fp, (&q) as ptr sq) != 0) {
                                            return 0;
                                        }
                                        p = (&wval[0]) as ptr sw;
                                    }
                                }
                                n -= 16;
                            }
                            unsafe {
                                (*p).x = ((&zeroes[0]) as ptr const void);
                                (*p).r = n;
                                q.z += n;
                                p = p + 1;
                                q.t += 1;
                                if (q.t >= 8) {
                                    if (g(fp, (&q) as ptr sq) != 0) {
                                        return 0;
                                    }
                                    p = (&wval[0]) as ptr sw;
                                }
                            }
                        }
                    }
                } else if (expt <= 0) {
                    unsafe {
                        (*p).x = (raw_ptr(zero_str) as ptr const void);
                        (*p).r = 1;
                        q.z += 1;
                        p = p + 1;
                        q.t += 1;
                        if (q.t >= 8) {
                            if (g(fp, (&q) as ptr sq) != 0) {
                                return 0;
                            }
                            p = (&wval[0]) as ptr sw;
                        }
                    }
                    unsafe {
                        (*p).x = null;
                        (*p).r = 1;
                        q.z += 1;
                        p = p + 1;
                        q.t += 1;
                        if (q.t >= 8) {
                            if (g(fp, (&q) as ptr sq) != 0) {
                                return 0;
                            }
                            p = (&wval[0]) as ptr sw;
                        }
                    }
                    n = 0 - expt;
                    if (n > 0) {
                        while (n > 16) {
                            unsafe {
                                (*p).x = ((&zeroes[0]) as ptr const void);
                                (*p).r = 16;
                                q.z += 16;
                                p = p + 1;
                                q.t += 1;
                                if (q.t >= 8) {
                                    if (g(fp, (&q) as ptr sq) != 0) {
                                        return 0;
                                    }
                                    p = (&wval[0]) as ptr sw;
                                }
                            }
                            n -= 16;
                        }
                        unsafe {
                            (*p).x = ((&zeroes[0]) as ptr const void);
                            (*p).r = n;
                            q.z += n;
                            p = p + 1;
                            q.t += 1;
                            if (q.t >= 8) {
                                if (g(fp, (&q) as ptr sq) != 0) {
                                    return 0;
                                }
                                p = (&wval[0]) as ptr sw;
                            }
                        }
                    }
                    unsafe {
                        (*p).x = (cp as ptr const void);
                        (*p).r = ndig;
                        q.z += ndig;
                        p = p + 1;
                        q.t += 1;
                        if (q.t >= 8) {
                            if (g(fp, (&q) as ptr sq) != 0) {
                                return 0;
                            }
                            p = (&wval[0]) as ptr sw;
                        }
                    }
                } else {
                    unsafe {
                        (*p).x = (cp as ptr const void);
                        (*p).r = expt;
                        q.z += expt;
                        p = p + 1;
                        q.t += 1;
                        if (q.t >= 8) {
                            if (g(fp, (&q) as ptr sq) != 0) {
                                return 0;
                            }
                            p = (&wval[0]) as ptr sw;
                        }
                    }
                    unsafe {
                        cp = cp + (expt as usize);
                    }
                    unsafe {
                        (*p).x = (raw_ptr(dot_str) as ptr const void);
                        (*p).r = 1;
                        q.z += 1;
                        p = p + 1;
                        q.t += 1;
                        if (q.t >= 8) {
                            if (g(fp, (&q) as ptr sq) != 0) {
                                return 0;
                            }
                            p = (&wval[0]) as ptr sw;
                        }
                    }
                    unsafe {
                        (*p).x = (cp as ptr const void);
                        (*p).r = (ndig - expt);
                        q.z += (ndig - expt);
                        p = p + 1;
                        q.t += 1;
                        if (q.t >= 8) {
                            if (g(fp, (&q) as ptr sq) != 0) {
                                return 0;
                            }
                            p = (&wval[0]) as ptr sw;
                        }
                    }
                }
            }
        }
    }
    return 0;
}
