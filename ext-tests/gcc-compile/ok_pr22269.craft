// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr22269.c
// tags: portable c89 needs-libc
// c-note: printf via cinclude stdio.h. The comma-operator &= / |=
// c-note: sequences are spelled as separate assignments. Uninitialized
// c-note: d1/d2 (and unused s1/s2/b) are zero-initialized. 0xffff0000
// c-note: as i32 is spelled 0 - 65536 (E313). main falls off the end
// c-note: in C; return 0 added. Parameter names/types kept as written
// c-note: (argv is the int, argc is char **).
use io = cinclude("stdio.h");
fn main(argv: i32, argc: ptr ptr c_char) -> i32 {
    var d1: i32 = 0;
    var d2: i32 = 0;
    var s1: i32 = 0;
    var s2: i32 = 0;
    var b: i32 = 0;
    d1 = d1 & 65535;
    d1 = d1 | ((0x344 as c_short) as i32) << 16;
    d1 = d1 & (0 - 65536);
    d1 = d1 | ((0x4567 as c_ushort) as i32);
    d2 = d2 & 65535;
    d2 = d2 | ((0 as c_short) as i32) << 16;
    d2 = d2 & (0 - 65536);
    d2 = d2 | ((0x3b9a as c_ushort) as i32);
    io.printf(" dividend >>: %ld\n", d1);
    io.printf(" divisor  >>: %ld\n", d2);
    return 0;
}
