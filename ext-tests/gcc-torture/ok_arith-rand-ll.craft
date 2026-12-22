// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/arith-rand-ll.c
// tags: portable c89 needs-libc
// c-note: the static seed becomes the file-scope var seed_g, read and
// c-note: written inside unsafe; the local named this is cur; the ABS
// c-note: macro is inlined per signed type; the goto save_time becomes
// c-note: the if (sizeof(i32) != sizeof(c_longlong)) guard around the
// c-note: c_ulonglong/c_longlong blocks (continue inside still skips the rest of the
// c-note: iteration, as in C).
var seed_g: c_ulonglong = 47114711;
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn simple_rand() -> c_longlong {
    var cur: c_ulonglong = 0;
    var nxt: c_ulonglong = 0;
    unsafe {
        cur = seed_g;
        nxt = cur * (1103515245 as c_ulonglong) + 12345;
        seed_g = nxt;
    }
    return (nxt >> 8) as c_longlong;
}
fn random_bitstring() -> c_ulonglong {
    var x: c_ulonglong = 0;
    var tot_bits: i32 = 0;
    while (true) {
        var ran: c_longlong = simple_rand();
        var n_bits: i32 = ((ran >> 1) % 16) as i32;
        tot_bits += n_bits;
        if (n_bits == 0) {
            return x;
        }
        x = x << (n_bits as c_ulonglong);
        if ((ran & 1) != 0) {
            x = x | (((1 as c_ulonglong) << (n_bits as c_ulonglong)) - 1);
        }
        if ((tot_bits as usize) > (8 * sizeof(c_longlong) + 6)) {
            return x;
        }
    }
    return x;
}
fn main() -> i32 {
    for (var i: c_longlong = 0; i < 10000; i += 1) {
        var x: c_ulonglong = random_bitstring();
        var y: c_ulonglong = random_bitstring();
        if (sizeof(i32) != sizeof(c_longlong)) {
        {
            var xx: c_ulonglong = x as c_ulonglong;
            var yy: c_ulonglong = y as c_ulonglong;
            var r1: c_ulonglong = 0;
            var r2: c_ulonglong = 0;
            if (yy == 0) {
                continue;
            }
            r1 = xx / yy;
            r2 = xx % yy;
            if (r2 >= yy || r1 * yy + r2 != xx) {
                abort();
            }
        }
        {
            var xx: c_longlong = x as c_longlong;
            var yy: c_longlong = y as c_longlong;
            var r1: c_longlong = 0;
            var r2: c_longlong = 0;
            if (((xx as c_ulonglong) << 1) == 0 && yy == -1) {
                continue;
            }
            r1 = xx / yy;
            r2 = xx % yy;
            var absr2: c_longlong = r2;
            if (r2 < 0) {
                absr2 = -r2;
            }
            var absyy: c_longlong = yy;
            if (yy < 0) {
                absyy = -yy;
            }
            if ((absr2 as c_ulonglong) >= (absyy as c_ulonglong) || ((r1 * yy + r2) as c_longlong) != xx) {
                abort();
            }
        }
        }
        {
            var xx: c_uint = x as c_uint;
            var yy: c_uint = y as c_uint;
            var r1: c_uint = 0;
            var r2: c_uint = 0;
            if (yy == 0) {
                continue;
            }
            r1 = xx / yy;
            r2 = xx % yy;
            if (r2 >= yy || r1 * yy + r2 != xx) {
                abort();
            }
        }
        {
            var xx: i32 = x as i32;
            var yy: i32 = y as i32;
            var r1: i32 = 0;
            var r2: i32 = 0;
            if (((xx as c_uint) << 1) == 0 && yy == -1) {
                continue;
            }
            r1 = xx / yy;
            r2 = xx % yy;
            var absr2: i32 = r2;
            if (r2 < 0) {
                absr2 = -r2;
            }
            var absyy: i32 = yy;
            if (yy < 0) {
                absyy = -yy;
            }
            if ((absr2 as c_uint) >= (absyy as c_uint) || ((r1 * yy + r2) as i32) != xx || (((xx < 0) != (r2 < 0)) && (r2 != 0))) {
                abort();
            }
        }
        {
            var xx: c_ushort = x as c_ushort;
            var yy: c_ushort = y as c_ushort;
            var r1: c_ushort = 0;
            var r2: c_ushort = 0;
            if (yy == 0) {
                continue;
            }
            r1 = xx / yy;
            r2 = xx % yy;
            if (r2 >= yy || r1 * yy + r2 != xx) {
                abort();
            }
        }
        {
            var xx: c_short = x as c_short;
            var yy: c_short = y as c_short;
            var r1: c_short = 0;
            var r2: c_short = 0;
            r1 = xx / yy;
            r2 = xx % yy;
            var absr2: c_short = r2;
            if (r2 < 0) {
                absr2 = -r2;
            }
            var absyy: c_short = yy;
            if (yy < 0) {
                absyy = -yy;
            }
            if ((absr2 as c_ushort) >= (absyy as c_ushort) || ((r1 * yy + r2) as c_short) != xx) {
                abort();
            }
        }
        {
            var xx: c_uchar = x as c_uchar;
            var yy: c_uchar = y as c_uchar;
            var r1: c_uchar = 0;
            var r2: c_uchar = 0;
            if (yy == 0) {
                continue;
            }
            r1 = xx / yy;
            r2 = xx % yy;
            if (r2 >= yy || r1 * yy + r2 != xx) {
                abort();
            }
        }
        {
            var xx: c_schar = x as c_schar;
            var yy: c_schar = y as c_schar;
            var r1: c_schar = 0;
            var r2: c_schar = 0;
            r1 = xx / yy;
            r2 = xx % yy;
            var absr2: c_schar = r2;
            if (r2 < 0) {
                absr2 = -r2;
            }
            var absyy: c_schar = yy;
            if (yy < 0) {
                absyy = -yy;
            }
            if ((absr2 as c_uchar) >= (absyy as c_uchar) || ((r1 * yy + r2) as c_schar) != xx) {
                abort();
            }
        }
    }
    exit(0);
    return 0;
}
