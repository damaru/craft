// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020216-1.c
// tags: portable c89 needs-libc
// c-note: 0xffffffff cast to signed char is -1; the large unsigned
// c-note: literals 0x99999999 and 0xffff0066 are built from 16-bit halves
// c-note: because SafeC literals have no suffixes; sizeof uses the types.
use libc = cinclude("stdlib.h");
const c_val: c_schar = (0 - 1) as c_schar;
fn foo() -> i32 {
    var s9: c_schar = ((((0x9999 as u32) << 16) | (0x9999 as u32)) as c_schar);
    return ((c_val as c_ushort) as i32) ^ (s9 as i32);
}
fn main() -> i32 {
    if (((0 - 1) as c_uchar) != 0xff as c_uchar || sizeof(c_short) != 2 || sizeof(i32) != 4) {
        libc.exit(0);
    }
    var want: i32 = (((((0xffff as u32) << 16) | (0x66 as u32)) as i32));
    if (foo() != want) {
        libc.abort();
    }
    libc.exit(0);
    return 0;
}
