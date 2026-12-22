// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr78477.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__ annotations dropped; the __CHAR_BIT__/sizeof guard
// c-note: is resolved by hand (false here); promotions and conversions use
// c-note: explicit i32 temporaries; global accesses are in unsafe.
var a: c_uint = 0 as c_uint;
var b: c_ushort = 0 as c_ushort;
extern "C" {
    fn abort() -> void;
}
fn foo(var x: c_uint) -> c_uint {
    unsafe {
        b = x as c_ushort;
        a = a >> ((b & (1 as c_ushort)) as i32);
        var t1: i32 = (b as i32) << 5;
        b = (1 as c_ushort) | (t1 as c_ushort);
        b = b >> 15;
        var bu: c_uchar = b as c_uchar;
        var lhs: i32 = bu as i32;
        var rhs_c: c_uchar = ((2 as i32) - (bu as i32)) as c_uchar;
        var rhs: i32 = (rhs_c & (1 as c_uchar)) as i32;
        x = ((lhs > rhs) as i32) as c_uint;
        b = 0 as c_ushort;
        return x;
    }
}
fn main() -> i32 {
    var x: c_uint = foo(12345 as c_uint);
    if (x != 0 as c_uint) {
        abort();
    }
    return 0;
}
