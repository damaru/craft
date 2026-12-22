// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr38051.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the word-at-a-time mymemcmp1/2/3 implementations cast
// c-note: pointers to long, load unaligned unsigned long values and
// c-note: shift-assemble unaligned words (little-endian type
// c-note: punning); they are rewritten as one byte-wise memcmp loop,
// c-note: which returns the same first-differing-byte difference.
// c-note: __builtin_memcpy buffer setup becomes u8 array literals in
// c-note: main (the first difference is at byte 6: 0x9d - 0xd0 = -51);
// c-note: __builtin_abort becomes abort. The alignment and endian
// c-note: early-outs in C main are dropped with those rewrites.
extern "C" {
    fn abort() -> void;
}
fn mymemcmp(s1: ptr u8, s2: ptr u8, len: usize) -> i32 {
    var idx: usize = 0;
    while (idx < len) {
        var a0: u8 = 0;
        var b0: u8 = 0;
        unsafe {
            a0 = s1[idx];
            b0 = s2[idx];
        }
        if (a0 != b0) {
            return (a0 as i32) - (b0 as i32);
        }
        idx += 1;
    }
    return 0;
}
fn main() -> i32 {
    var b1: [33]u8 = [1, 55, 130, 167, 85, 73, 157, 191, 248, 68, 182, 85, 23, 142, 249, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0];
    var b2: [33]u8 = [1, 55, 130, 167, 85, 73, 208, 243, 183, 42, 109, 35, 113, 73, 106, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0];
    if (mymemcmp((&b1[0]) as ptr u8, (&b2[0]) as ptr u8, 33 as usize) != 0 - 51) {
        abort();
    }
    return 0;
}
