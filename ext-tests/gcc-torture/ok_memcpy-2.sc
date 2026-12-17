// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/memcpy-2.c
// tags: portable c89 needs-libc
// c-note: sizeof(long long) resolves to 8, so MAX_OFFSET/MAX_EXTRA are 8
// c-note: and MAX_COPY is 80; long double member maps to f64. The union
// c-note: globals become locals (rewritten each iteration anyway) and the
// c-note: pointer walk q is rewritten with indices; the memcpy result
// c-note: pointer comparison uses usize casts inside unsafe.
use cs = cinclude("string.h");
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
union U2 { buf: [96]c_char, align_int: c_longlong, align_fp: f64 }
fn main() -> i32 {
    var u1: U2 = U2 { buf: [0 as c_char, ..] };
    var u2: U2 = U2 { buf: [0 as c_char, ..] };
    for (var off1: i32 = 0; off1 < 8; off1 += 1) {
        for (var off2: i32 = 0; off2 < 8; off2 += 1) {
            for (var len: i32 = 1; len < 80; len += 1) {
                var cyc: i32 = 65;
                for (var ii: i32 = 0; ii < 96; ii += 1) {
                    if (cyc >= 65 + 31) {
                        cyc = 65;
                    }
                    unsafe {
                        u1.buf[ii] = 'a' as c_char;
                        u2.buf[ii] = cyc as c_char;
                    }
                    cyc += 1;
                }
                var rp: usize = 0 as usize;
                var ep: usize = 0 as usize;
                unsafe {
                    var pp: ptr void = cs.memcpy((&u1.buf[off1]) as ptr void, (&u2.buf[off2]) as ptr const void, len as usize);
                    rp = pp as usize;
                    ep = ((&u1.buf[off1]) as ptr c_char) as usize;
                }
                if (rp != ep) {
                    abort();
                }
                for (var ia: i32 = 0; ia < off1; ia += 1) {
                    var v1: c_char = 0 as c_char;
                    unsafe {
                        v1 = u1.buf[ia];
                    }
                    if (v1 != ('a' as c_char)) {
                        abort();
                    }
                }
                var cyc2: i32 = 65 + off2;
                for (var ib: i32 = 0; ib < len; ib += 1) {
                    if (cyc2 >= 65 + 31) {
                        cyc2 = 65;
                    }
                    var v2: c_char = 0 as c_char;
                    unsafe {
                        v2 = u1.buf[off1 + ib];
                    }
                    if (v2 != (cyc2 as c_char)) {
                        abort();
                    }
                    cyc2 += 1;
                }
                for (var ic: i32 = 0; ic < 8; ic += 1) {
                    var v3: c_char = 0 as c_char;
                    unsafe {
                        v3 = u1.buf[off1 + len + ic];
                    }
                    if (v3 != ('a' as c_char)) {
                        abort();
                    }
                }
            }
        }
    }
    exit(0);
    return 0;
}
