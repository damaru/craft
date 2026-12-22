// source: refs/chibicc/test/cast.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// run: OK
// c-note: ASSERT(x, y) from test.h is expanded by hand to chk/chk64 calls;
// c-note: chk carries the abort-on-mismatch if and mirrors test.h
// c-note: assert(int, int) conversion. Large constants are composed in u64
// c-note: locals before casting (TI-06). Pointer casts are inside unsafe.
// c-note: The discarded (void)1 statement is dropped. _Bool casts of floats
// c-note: become != 0.0 tests. Local typedefs become the named c_* types.
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
fn chk(e: i32, a: i32) -> void {
    if (a != e) {
        libc.abort();
    }
}
fn chk64(e: i64, a: i64) -> void {
    if (a != e) {
        libc.abort();
    }
}
fn main() -> i32 {
    var big: u64 = 8590066177;
    chk(131585, (big as i64) as i32);
    chk(513, (big as i64) as c_short as i32);
    chk(1, (big as i64) as c_char as i32);
    chk(1, (1 as c_long) as i32);
    chk(0, {
        var p: ptr i32 = null;
        var t: i32 = 0;
        unsafe { t = (p as usize) as i32; }
        t
    });
    chk(513, {
        var x: i32 = 512;
        unsafe {
            var pc: ptr c_char = (&x) as ptr c_char;
            *pc = 1 as c_char;
        }
        x
    });
    chk(5, {
        var x: i32 = 5;
        var y: usize = 0;
        var t: i32 = 0;
        unsafe {
            y = (&x) as ptr i32 as usize;
            var pi: ptr i32 = y as ptr i32;
            t = *pi;
        }
        t
    });
    chk(0 - 1, (255 as c_char) as i32);
    chk(0 - 1, (255 as c_schar) as i32);
    chk(255, (255 as c_uchar) as i32);
    chk(0 - 1, (65535 as c_short) as i32);
    chk(65535, (65535 as c_ushort) as i32);
    var ffull: u64 = 4294967295;
    chk(0 - 1, (ffull as i64) as i32);
    chk64(ffull as i64, (ffull as c_uint) as u64 as i64);
    chk(1, ((0 - 1) < 1) as i32);
    chk(0, (((0 - 1) as c_uint) < (1 as c_uint)) as i32);
    chk(254, ((127 as c_char) as i32) + ((127 as c_char) as i32));
    chk(65534, ((32767 as c_short) as i32) + ((32767 as c_short) as i32));
    chk(0 - 1, (0 - 1) >> 1);
    chk64(0 - 1, ((0 - 1) as c_long) as u64 as i64);
    chk(2147483647, ((((0 - 1) as c_uint) >> (1 as c_uint))) as i32);
    chk(0 - 50, (0 - 100) / 2);
    chk(2147483598, (((0 - 100) as c_uint) / (2 as c_uint)) as i32);
    var exp64: u64 = 9223372036854775758;
    chk64(exp64 as i64, (((0 - 100) as c_ulong) / (2 as c_ulong)) as i64);
    chk(0, ((((0 - 1) as c_long) as c_ulong) / (100 as c_ulong)) as i32);
    chk(0 - 2, (0 - 100) % 7);
    chk(2, (((0 - 100) as c_uint) % (7 as c_uint)) as i32);
    chk(6, (((0 - 100) as c_ulong) % (9 as c_ulong)) as i32);
    chk(65535, (65535 as c_ushort) as i32);
    chk(65535, { var x: c_ushort = 65535 as c_ushort; x as i32 });
    chk(65535, { var x: c_ushort = 65535 as c_ushort; x as i32 });
    chk(0 - 1, { var x: c_short = 65535 as c_short; x as i32 });
    chk(65535, { var x: c_ushort = 65535 as c_ushort; x as i32 });
    chk(0, ((0.0 as f64) != 0.0) as i32);
    chk(1, ((0.1 as f64) != 0.0) as i32);
    chk(3, (3.0 as f64) as c_char as i32);
    chk(1000, (1000.3 as f64) as c_short as i32);
    chk(3, (3.99 as f64) as i32);
    var e15: u64 = 2000000000000000;
    chk64(e15 as i64, (2e15 as f64) as c_long as i64);
    chk(3, (3.5 as f32) as i32);
    chk(5, (((5.5 as f32) as f64)) as i32);
    chk(3, ((3 as i32) as f32) as i32);
    chk(3, ((3 as i32) as f64) as i32);
    chk(3, ((3 as c_long) as f32) as i32);
    chk(3, ((3 as c_long) as f64) as i32);
    var r: c_int = io.printf("OK\n");
    return 0;
}