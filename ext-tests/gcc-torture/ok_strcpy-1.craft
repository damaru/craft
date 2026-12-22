// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/strcpy-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: sizeof(long long) resolves to 8 (MAX_OFFSET/MAX_EXTRA 8,
// c-note: MAX_COPY 80), so MAX_LENGTH is 97; the long double union
// c-note: member maps to f64. Pointer walks become index loops into
// c-note: the union buf (as in memset-1), with q an absolute index.
// c-note: The char c sequence counter is kept as an i32 code.
use cs = cinclude("string.h");
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
union Um { buf: [97]c_char, align_int: c_longlong, align_fp: f64 }
var u1: Um = Um { buf: [0, ..] };
var u2: Um = Um { buf: [0, ..] };
fn main() -> i32 {
    for (var off1: i32 = 0; off1 < 8; off1 += 1) {
        for (var off2: i32 = 0; off2 < 8; off2 += 1) {
            for (var len: i32 = 1; len < 80; len += 1) {
                var cv: i32 = 65;
                unsafe {
                    for (var i: i32 = 0; i < 97; i += 1) {
                        u1.buf[i] = 'a' as c_char;
                        if (cv >= 65 + 31) {
                            cv = 65;
                        }
                        u2.buf[i] = cv as c_char;
                        cv = cv + 1;
                    }
                    u2.buf[off2 + len] = 0 as c_char;
                }
                var p: ptr c_char = null;
                unsafe {
                    p = cs.strcpy((&u1.buf[off1]) as ptr c_char, (&u2.buf[off2]) as ptr const c_char);
                    if (p != ((&u1.buf[0]) as ptr c_char) + off1) {
                        abort();
                    }
                }
                var q: i32 = 0;
                for (var a: i32 = 0; a < off1; a += 1) {
                    var v1: c_char = 0;
                    unsafe {
                        v1 = u1.buf[q];
                    }
                    if (v1 != ('a' as c_char)) {
                        abort();
                    }
                    q += 1;
                }
                var cv2: i32 = 65 + off2;
                for (var b: i32 = 0; b < len; b += 1) {
                    var v2: c_char = 0;
                    if (cv2 >= 65 + 31) {
                        cv2 = 65;
                    }
                    unsafe {
                        v2 = u1.buf[q];
                    }
                    if (v2 != (cv2 as c_char)) {
                        abort();
                    }
                    q += 1;
                    cv2 += 1;
                }
                var v3: c_char = 0;
                unsafe {
                    v3 = u1.buf[q];
                }
                q += 1;
                if (v3 != (0 as c_char)) {
                    abort();
                }
                for (var d: i32 = 0; d < 8; d += 1) {
                    var v4: c_char = 0;
                    unsafe {
                        v4 = u1.buf[q];
                    }
                    if (v4 != ('a' as c_char)) {
                        abort();
                    }
                    q += 1;
                }
            }
        }
    }
    exit(0 as c_int);
    return 0;
}
