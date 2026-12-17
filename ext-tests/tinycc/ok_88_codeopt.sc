// source: refs/tinycc/tests/tests2/88_codeopt.c
// tags: portable c89 needs-libc gcc-ext
// run: okay
// run: okay
// run: okay: 42 1
// c-note: __builtin_expect dropped (plain conditions). The dead
// c-note: statement-expression in bla is dropped; get_args receives
// c-note: !!__ret and sizeof(__ret) as concrete values. The _Bool
// c-note: chk body is dead in C beyond its return 0.
use io = cinclude("stdio.h");

var brk_start: usize = 0;
var brk_end: usize = 0;
var ext_g: i32 = 0;
fn extend_brk(size: usize, align: usize) -> ptr void {
    var mask: usize = align - (1 as usize);
    unsafe {
        brk_end = (brk_end + mask) & ~mask;
    }
    var ret: ptr void = null;
    unsafe {
        ret = brk_end as ptr void;
        brk_end += size;
    }
    return ret;
}
fn get_args(a: i32, b: i32) -> void {
    if (a != 1) {
        io.printf("wrong2\n");
    } else {
        io.printf("okay\n");
    }
}
fn bla() -> void {
    var ret_val: i32 = 42;
    get_args((ret_val != 0) as i32, sizeof(typeof(ret_val)) as i32);
}
fn broken_jumpopt(xxx: i32) -> void {
    unsafe {
        ext_g = (((xxx != 0) || (1 != 0)) || (((xxx != 0) && (1 != 0)) || (1 != 0))) as i32;
    }
    var ev: i32 = 0;
    unsafe { ev = ext_g; }
    io.printf("okay: %d %d\n", xxx, ev);
}
fn chk(addr: c_ulong, limit: c_ulong, size: c_ulong) -> bool {
    return false;
}
fn main() -> i32 {
    unsafe {
        brk_start = 1024;
        brk_end = 1024;
    }
    var r: ptr void = extend_brk(4096 as usize, 16 as usize);
    if (r == null) {
        io.printf("wrong4\n");
    } else {
        io.printf("okay\n");
    }
    bla();
    broken_jumpopt(42);
    return 0;
}
