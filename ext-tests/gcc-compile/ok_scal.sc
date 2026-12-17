// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/scal.c
// tags: portable c89 needs-libc
// c-note: &g2 - &g1 is spelled by casting both pointers to usize
// c-note: in unsafe and subtracting (pointer subtraction is not
// c-note: defined); implicit int return types fall off with 0.
use io = cinclude("stdio.h");
var g1: i32 = 0;
var g2: i32 = 0;
fn write_at(addr: ptr i32, off: i32, val: i32) -> i32 {
    unsafe {
        g2 = 1;
        addr[off as usize] = val;
        g2 += 1;
    }
    return 0;
}
fn main() -> i32 {
    var off: i32 = 0;
    var p: ptr i32 = null;
    var gv: i32 = 0;
    unsafe {
        g2 = 12;
        off = (((&g2) as ptr i32) as usize - ((&g1) as ptr i32) as usize) as i32;
        p = (&g1) as ptr i32;
        gv = g2;
    }
    write_at(p, off, 12345);
    io.printf("%d\n", gv);
    return 0;
}
