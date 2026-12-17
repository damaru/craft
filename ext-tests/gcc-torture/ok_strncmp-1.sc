// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/strncmp-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: sizeof(long long) folds to 8, so MAX_OFFSET/MAX_EXTRA are
// c-note: 8, MAX_TEST is 64 and MAX_LENGTH/buffer size is 80. The
// c-note: long double union member maps to f64 (no layout is
// c-note: observed). The C pointer walks *p++ become index loops;
// c-note: u1/u2 become locals in main (rewritten each iteration),
// c-note: and mod pointers become index offsets. C octal escapes
// c-note: (\251, \252) become decimal c_uchar values 169/170. The
// c-note: helper test is renamed tst (test is reserved).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
    fn strncmp(a: ptr const c_char, b: ptr const c_char, n: usize) -> c_int;
}
union U1 { buf: [80]c_uchar, align_int: c_longlong, align_fp: f64 }
fn tst(s1: ptr const c_uchar, s2: ptr const c_uchar, len: usize, expected: i32) -> void {
    var value: c_int = (0 as c_int);
    unsafe {
        value = strncmp(s1 as ptr const c_char, s2 as ptr const c_char, len);
    }
    if (expected < 0 && value >= (0 as c_int)) {
        abort();
    } else if (expected == 0 && value != (0 as c_int)) {
        abort();
    } else if (expected > 0 && value <= (0 as c_int)) {
        abort();
    }
}
fn main() -> i32 {
    var u1v: U1 = U1 { buf: [0 as c_uchar, ..] };
    var u2v: U1 = U1 { buf: [0 as c_uchar, ..] };
    for (var off1: i32 = 0; off1 < 8; off1 += 1) {
        for (var off2: i32 = 0; off2 < 8; off2 += 1) {
            for (var len: i32 = 0; len < 64; len += 1) {
                var buf1o: i32 = off1;
                var buf2o: i32 = off2;
                var mod1o: i32 = off1 + len;
                var mod2o: i32 = off2 + len;
                unsafe {
                    for (var q1: i32 = 0; q1 < off1; q1 += 1) {
                        u1v.buf[q1 as usize] = 0 as c_uchar;
                    }
                    for (var q2: i32 = 0; q2 < len; q2 += 1) {
                        u1v.buf[(off1 + q2) as usize] = 'a' as c_uchar;
                    }
                    for (var q3: i32 = 0; q3 < 8; q3 += 1) {
                        u1v.buf[(off1 + len + q3) as usize] = 'x' as c_uchar;
                    }
                    for (var q4: i32 = 0; q4 < off2; q4 += 1) {
                        u2v.buf[q4 as usize] = 0 as c_uchar;
                    }
                    for (var q5: i32 = 0; q5 < len; q5 += 1) {
                        u2v.buf[(off2 + q5) as usize] = 'a' as c_uchar;
                    }
                    for (var q6: i32 = 0; q6 < 8; q6 += 1) {
                        u2v.buf[(off2 + len + q6) as usize] = 'x' as c_uchar;
                    }
                }
                unsafe {
                    u1v.buf[mod1o as usize] = 0 as c_uchar;
                    u2v.buf[mod2o as usize] = 0 as c_uchar;
                    tst((&u1v.buf[buf1o as usize]) as ptr const c_uchar, (&u2v.buf[buf2o as usize]) as ptr const c_uchar, (80 as usize), 0);
                    tst((&u1v.buf[buf1o as usize]) as ptr const c_uchar, (&u2v.buf[buf2o as usize]) as ptr const c_uchar, len as usize, 0);
                    u1v.buf[mod1o as usize] = 'a' as c_uchar;
                    u1v.buf[(mod1o + 1) as usize] = 0 as c_uchar;
                    u2v.buf[mod2o as usize] = 0 as c_uchar;
                    tst((&u1v.buf[buf1o as usize]) as ptr const c_uchar, (&u2v.buf[buf2o as usize]) as ptr const c_uchar, (80 as usize), 1);
                    tst((&u1v.buf[buf1o as usize]) as ptr const c_uchar, (&u2v.buf[buf2o as usize]) as ptr const c_uchar, len as usize, 0);
                    u1v.buf[mod1o as usize] = 0 as c_uchar;
                    u2v.buf[mod2o as usize] = 'a' as c_uchar;
                    u2v.buf[(mod2o + 1) as usize] = 0 as c_uchar;
                    tst((&u1v.buf[buf1o as usize]) as ptr const c_uchar, (&u2v.buf[buf2o as usize]) as ptr const c_uchar, (80 as usize), 0 - 1);
                    tst((&u1v.buf[buf1o as usize]) as ptr const c_uchar, (&u2v.buf[buf2o as usize]) as ptr const c_uchar, len as usize, 0);
                    u1v.buf[mod1o as usize] = 'b' as c_uchar;
                    u1v.buf[(mod1o + 1) as usize] = 0 as c_uchar;
                    u2v.buf[mod2o as usize] = 'c' as c_uchar;
                    u2v.buf[(mod2o + 1) as usize] = 0 as c_uchar;
                    tst((&u1v.buf[buf1o as usize]) as ptr const c_uchar, (&u2v.buf[buf2o as usize]) as ptr const c_uchar, (80 as usize), 0 - 1);
                    tst((&u1v.buf[buf1o as usize]) as ptr const c_uchar, (&u2v.buf[buf2o as usize]) as ptr const c_uchar, len as usize, 0);
                    u1v.buf[mod1o as usize] = 'c' as c_uchar;
                    u1v.buf[(mod1o + 1) as usize] = 0 as c_uchar;
                    u2v.buf[mod2o as usize] = 'b' as c_uchar;
                    u2v.buf[(mod2o + 1) as usize] = 0 as c_uchar;
                    tst((&u1v.buf[buf1o as usize]) as ptr const c_uchar, (&u2v.buf[buf2o as usize]) as ptr const c_uchar, (80 as usize), 1);
                    tst((&u1v.buf[buf1o as usize]) as ptr const c_uchar, (&u2v.buf[buf2o as usize]) as ptr const c_uchar, len as usize, 0);
                    u1v.buf[mod1o as usize] = 'b' as c_uchar;
                    u1v.buf[(mod1o + 1) as usize] = 0 as c_uchar;
                    u2v.buf[mod2o as usize] = 169 as c_uchar;
                    u2v.buf[(mod2o + 1) as usize] = 0 as c_uchar;
                    tst((&u1v.buf[buf1o as usize]) as ptr const c_uchar, (&u2v.buf[buf2o as usize]) as ptr const c_uchar, (80 as usize), 0 - 1);
                    tst((&u1v.buf[buf1o as usize]) as ptr const c_uchar, (&u2v.buf[buf2o as usize]) as ptr const c_uchar, len as usize, 0);
                    u1v.buf[mod1o as usize] = 169 as c_uchar;
                    u1v.buf[(mod1o + 1) as usize] = 0 as c_uchar;
                    u2v.buf[mod2o as usize] = 'b' as c_uchar;
                    u2v.buf[(mod2o + 1) as usize] = 0 as c_uchar;
                    tst((&u1v.buf[buf1o as usize]) as ptr const c_uchar, (&u2v.buf[buf2o as usize]) as ptr const c_uchar, (80 as usize), 1);
                    tst((&u1v.buf[buf1o as usize]) as ptr const c_uchar, (&u2v.buf[buf2o as usize]) as ptr const c_uchar, len as usize, 0);
                    u1v.buf[mod1o as usize] = 169 as c_uchar;
                    u1v.buf[(mod1o + 1) as usize] = 0 as c_uchar;
                    u2v.buf[mod2o as usize] = 170 as c_uchar;
                    u2v.buf[(mod2o + 1) as usize] = 0 as c_uchar;
                    tst((&u1v.buf[buf1o as usize]) as ptr const c_uchar, (&u2v.buf[buf2o as usize]) as ptr const c_uchar, (80 as usize), 0 - 1);
                    tst((&u1v.buf[buf1o as usize]) as ptr const c_uchar, (&u2v.buf[buf2o as usize]) as ptr const c_uchar, len as usize, 0);
                    u1v.buf[mod1o as usize] = 170 as c_uchar;
                    u1v.buf[(mod1o + 1) as usize] = 0 as c_uchar;
                    u2v.buf[mod2o as usize] = 169 as c_uchar;
                    u2v.buf[(mod2o + 1) as usize] = 0 as c_uchar;
                    tst((&u1v.buf[buf1o as usize]) as ptr const c_uchar, (&u2v.buf[buf2o as usize]) as ptr const c_uchar, (80 as usize), 1);
                    tst((&u1v.buf[buf1o as usize]) as ptr const c_uchar, (&u2v.buf[buf2o as usize]) as ptr const c_uchar, len as usize, 0);
                }
            }
        }
    }
    exit(0);
    return 0;
}
