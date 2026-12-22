// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr37056.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_constant_p('\0') is compile-time true, so the
// c-note: ternary picks the buf+off branch and the __builtin_memset
// c-note: branch is unreachable and dropped; the statement expression
// c-note: becomes a plain assignment. q is uninitialized in C and is
// c-note: initialised to p here. sizeof(long long) folds to 8, so the
// c-note: buffer is 12*8=96 chars and the loop bounds are literals.
union u_union { buf: [96]c_char }
var u: u_union = u_union { buf: [0, ..] };
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var off: i32 = 0;
    while (off < 8) {
        var len: i32 = 1;
        while (len < 80) {
            var i: i32 = 0;
            while (i < 96) {
                unsafe { u.buf[i as usize] = 97 as c_char; }
                i += 1;
            }
            var p: ptr c_char = null;
            var q: ptr c_char = null;
            var expectp: ptr c_char = null;
            unsafe {
                p = (&u.buf[off as usize]) as ptr c_char;
                q = p;
                expectp = (&u.buf[off as usize]) as ptr c_char;
            }
            if (p != expectp) {
                abort();
            }
            var j: i32 = 0;
            while (j < off) {
                var qv: c_char = 0;
                unsafe { qv = *q; }
                if (qv != (97 as c_char)) {
                    abort();
                }
                unsafe { q = q + (1 as usize); }
                j += 1;
            }
            len += 1;
        }
        off += 1;
    }
    return 0;
}
