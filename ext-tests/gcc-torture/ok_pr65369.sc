// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr65369.c
// tags: portable c99 needs-libc gcc-ext
// c-note: __builtin_memcpy/__builtin_memset/__builtin_memcmp are
// c-note: concretised as byte loops (little-endian 4-byte chunk
// c-note: compose into uint32 words, c_uint); the aligned(16)
// c-note: attribute on the local input array is dropped (no local
// c-note: pragma form; byte copies do not observe alignment); the
// c-note: memset is the zero initialiser; sizeof data is 81
// c-note: (80 digits plus NUL) as a const str; noinline dropped.
extern "C" {
    fn abort() -> void;
}
const gdata: str = "12345678901234567890123456789012345678901234567890123456789012345678901234567890";
fn foo_fn(buf: ptr c_uint) -> void {
    var bp: ptr c_uchar = null;
    unsafe {
        bp = (buf) as ptr c_uchar;
        for (var i: i32 = 0; i < 64; i += 1) {
            var bv: i32 = bp[i as usize] as i32;
            var dv: i32 = gdata[i as usize] as i32;
            if (bv != dv) {
                abort();
            }
        }
    }
}
fn bar_fn(block: ptr c_uchar) -> void {
    var bp: ptr c_uchar = block;
    var buf: [16]c_uint = [0 as c_uint, ..];
    unsafe {
        for (var kk: i32 = 0; kk < 16; kk += 1) {
            var w: c_uint = 0 as c_uint;
            for (var jj: i32 = 0; jj < 4; jj += 1) {
                var idx: i32 = (kk * 4) + jj;
                var by: c_uint = bp[idx as usize] as c_uint;
                w = w | (by << (((jj as c_uint) * (8 as c_uint))));
            }
            buf[kk as usize] = w;
        }
    }
    foo_fn((&buf[0]) as ptr c_uint);
}
fn main() -> i32 {
    var input: [97]c_uchar = [0 as c_uchar, ..];
    for (var ii: i32 = 0; ii < 81; ii += 1) {
        input[(ii + 1) as usize] = gdata[ii as usize] as c_uchar;
    }
    unsafe {
        var bp: ptr c_uchar = (&input[1]) as ptr c_uchar;
        bar_fn(bp);
    }
    return 0;
}
