// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/memcpy-bi.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the aligned attribute is dropped (no alignment is observed);
// c-note: the TN/T macro sizes are concretized to loops over base sizes
// c-note: 0,4,...,76 and offsets 0..3. memcmp is not in c99.sc, so it is
// c-note: declared in an extern "C" block. The parameter named match in C
// c-note: is renamed mch (match is a SafeC keyword); check is renamed
// c-note: checkq because test/check-style prelude names are avoided.
use cs = cinclude("string.h");
extern "C" {
    fn abort() -> void;
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
}
var srcb: [80]c_char = [0 as c_char, ..];
var dstb: [80]c_char = [0 as c_char, ..];
fn checkq(tst: ptr c_char, mch: ptr c_char, n: i32) -> void {
    var r: c_int = 0 as c_int;
    unsafe {
        r = memcmp(tst as ptr const void, mch as ptr const void, n as usize);
    }
    if (r != (0 as c_int)) {
        abort();
    }
}
fn tn(n: i32) -> void {
    unsafe {
        cs.memset((&dstb[0]) as ptr void, 0, n as usize);
        cs.memcpy((&dstb[0]) as ptr void, (&srcb[0]) as ptr const void, n as usize);
        checkq((&dstb[0]) as ptr c_char, (&srcb[0]) as ptr c_char, n);
    }
}
fn main() -> i32 {
    unsafe {
        for (var i: i32 = 0; i < 80; i += 1) {
            srcb[i] = (97 + (i % 26)) as c_char;
        }
    }
    for (var k: i32 = 0; k < 80; k += 4) {
        for (var j: i32 = 0; j < 4; j += 1) {
            tn(k + j);
        }
    }
    return 0;
}
