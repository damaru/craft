// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20021024-1.c
// tags: portable c89 needs-libc
// c-note: the goto top loop is rewritten as while true with continue on
// c-note: rd == 0 and break after storing r[rd]; the static local array r
// c-note: is file-scope r64; global accesses and pointer indexing are
// c-note: inside unsafe; unsigned shifts stay c_uint.
use libc = cinclude("stdlib.h");
var cp: ptr c_ulonglong = null;
var m: c_ulonglong = 0;
var r64: [64]c_ulonglong = [0, ..];
fn foo() -> void {
}
fn bar(rop: c_uint, r: ptr c_ulonglong) -> void {
    var rs1: c_uint = 0;
    var rs2: c_uint = 0;
    var rd: c_uint = 0;
    unsafe {
        while (true) {
            rs2 = (rop >> 23) & (0x1ff as c_uint);
            rs1 = (rop >> 9) & (0x1ff as c_uint);
            rd = rop & (0x1ff as c_uint);
            *cp = 1 as c_ulonglong;
            m = r[rs1 as usize] + r[rs2 as usize];
            *cp = 2 as c_ulonglong;
            foo();
            if (rd == 0 as c_uint) {
                continue;
            }
            r[rd as usize] = 1 as c_ulonglong;
            break;
        }
    }
}
fn main() -> i32 {
    var cr: c_ulonglong = 0;
    unsafe {
        cp = (&cr) as ptr c_ulonglong;
        r64[4] = 47 as c_ulonglong;
        r64[8] = 11 as c_ulonglong;
        bar((((8 << 23) | (4 << 9)) | 15) as c_uint, (&r64[0]) as ptr c_ulonglong);
        if (m != (47 + 11) as c_ulonglong) {
            libc.abort();
        }
    }
    libc.exit(0);
    return 0;
}
