// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/strlen-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: sizeof(long long) folds to 8, so MAX_OFFSET/MAX_EXTRA are
// c-note: 8, MAX_TEST is 64 and the union buffer is 81 chars. The
// c-note: long double union member maps to f64 (no layout is
// c-note: observed). The C pointer walks *p++ are rewritten with
// c-note: indices into u_g.buf; global accesses are inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
    fn strlen(s: ptr const c_char) -> usize;
}
union U1 { buf: [81]c_char, align_int: c_longlong, align_fp: f64 }
var u_g: U1 = U1 { buf: [0 as c_char, ..] };
fn main() -> i32 {
    for (var off: usize = (0 as usize); off < (8 as usize); off += 1) {
        for (var len: usize = (0 as usize); len < (64 as usize); len += 1) {
            unsafe {
                for (var q1: usize = (0 as usize); q1 < off; q1 += 1) {
                    u_g.buf[q1] = 0 as c_char;
                }
                for (var q2: usize = (0 as usize); q2 < len; q2 += 1) {
                    u_g.buf[off + q2] = 'a' as c_char;
                }
                u_g.buf[off + len] = 0 as c_char;
                for (var q3: usize = (0 as usize); q3 < (8 as usize); q3 += 1) {
                    u_g.buf[off + len + (1 as usize) + q3] = 'b' as c_char;
                }
                if (strlen((&u_g.buf[off]) as ptr const c_char) != len) {
                    abort();
                }
            }
        }
    }
    exit(0);
    return 0;
}
