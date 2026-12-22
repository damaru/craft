// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20120808-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: volatile dropped (globals gi/gcp). *++p sequenced as p = p + 1 then a
// c-note: deref read. switch becomes match; x ^= k spelled x = x ^ k. Pointer
// c-note: arithmetic/indexing and global accesses are in unsafe.
var gi: i32 = 0;
var gcp: ptr c_uchar = null;
var gd: [32]c_uchar = [0 as c_uchar, ..];
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var c: [32]c_uchar = [0 as c_uchar, ..];
    var p: ptr c_uchar = null;
    unsafe {
        p = ((&gd[0]) as ptr c_uchar) + (gi as usize);
    }
    var j: i32 = 0;
    while (j < 30) {
        var x: i32 = 255;
        var y: c_uchar = 0 as c_uchar;
        unsafe {
            p = p + 1;
            y = p[0];
        }
        match (j) {
            1 => { x = x ^ 2; }
            2 => { x = x ^ 4; }
            25 => { x = x ^ 1; }
            default => { }
        }
        c[j as usize] = (((y) as i32) | x) as c_uchar;
        unsafe {
            gcp = p;
        }
        j += 1;
    }
    unsafe {
        var cpv: ptr c_uchar = gcp;
        var target: ptr c_uchar = ((&gd[0]) as ptr c_uchar) + (30 as usize);
        if (c[0] != 255 as c_uchar || c[1] != 253 as c_uchar || c[2] != 251 as c_uchar || c[3] != 255 as c_uchar || c[4] != 255 as c_uchar || c[25] != 254 as c_uchar || cpv != target) {
            abort();
        }
    }
    exit(0);
    return 0;
}
