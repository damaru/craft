// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/lll.c
// tags: portable c89
// c-note: K&R definition normalised (buf is ptr c_uint, the counters c_uint);
// c-note: n is a var parameter because n /= 4 writes it. bp steps and the
// c-note: bp < buf + n test are inside unsafe; *bp++ is sequenced as a read
// c-note: then a step. The (m & w) == 0 predicates are cast to c_uint.
fn byte_match_count2(buf: ptr c_uint, var n: c_uint, xm: c_uint, m1: c_uint, m2: c_uint, m3: c_uint, m4: c_uint) -> c_uint {
    var w: c_uint = 0;
    var cnt: c_uint = 0;
    var bp: ptr c_uint = null;
    n = n / 4;
    bp = buf;
    while (true) {
        var more: bool = false;
        unsafe {
            more = bp < buf + n;
        }
        if (!more) {
            break;
        }
        unsafe {
            w = *bp;
            bp = bp + 1;
        }
        w = w ^ xm;
        cnt = cnt + (((m1 & w) == 0) as c_uint);
        cnt = cnt + (((m2 & w) == 0) as c_uint);
        cnt = cnt + (((m3 & w) == 0) as c_uint);
        cnt = cnt + (((m4 & w) == 0) as c_uint);

        unsafe {
            w = *bp;
            bp = bp + 1;
        }
        w = w ^ xm;
        cnt = cnt + (((m1 & w) == 0) as c_uint);
        cnt = cnt + (((m2 & w) == 0) as c_uint);
        cnt = cnt + (((m3 & w) == 0) as c_uint);
        cnt = cnt + (((m4 & w) == 0) as c_uint);

        unsafe {
            w = *bp;
            bp = bp + 1;
        }
        w = w ^ xm;
        cnt = cnt + (((m1 & w) == 0) as c_uint);
        cnt = cnt + (((m2 & w) == 0) as c_uint);
        cnt = cnt + (((m3 & w) == 0) as c_uint);
        cnt = cnt + (((m4 & w) == 0) as c_uint);

        unsafe {
            w = *bp;
            bp = bp + 1;
        }
        w = w ^ xm;
        cnt = cnt + (((m1 & w) == 0) as c_uint);
        cnt = cnt + (((m2 & w) == 0) as c_uint);
        cnt = cnt + (((m3 & w) == 0) as c_uint);
        cnt = cnt + (((m4 & w) == 0) as c_uint);
    }
    return cnt;
}
