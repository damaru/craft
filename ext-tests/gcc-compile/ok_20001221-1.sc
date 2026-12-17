// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20001221-1.c
// tags: portable c99 gcc-ext
// c-note: nibbles is the const long 8, so each buffer is [9]c_char. The two
// c-note: statement-expression fills are concretised: the first switch has
// c-note: no case 8 and fills nothing; the other two reach case 8 and fall
// c-note: through case 4, writing the byte '0' over the first 8 bytes (the
// c-note: 0x01010101 chunk writes) before the terminators. Ternary results
// c-note: were discarded in C, so they are plain statements here.
fn foo() -> void {
    var buf1: [9]c_char = [0, ..];
    var buf2: [9]c_char = [0, ..];
    var buf3: [9]c_char = [0, ..];
    buf1[8] = 0 as c_char;
    buf2[8] = 0 as c_char;
    buf3[8] = 0 as c_char;
    for (var i: usize = 0; i < 8; i += 1) {
        buf2[i] = '0' as c_char;
    }
    for (var k: usize = 0; k < 8; k += 1) {
        buf3[k] = '0' as c_char;
    }
}