// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr47148.c
// tags: portable c89 needs-libc gcc-ext
// c-note: static inline is dropped to plain fn; x - 2 is computed
// c-note: in c_uint (x promoted then converted, same bits); var
// c-note: globals a and b are read/written inside unsafe; the shift
// c-note: amount in bar is y as i32 (y < 32 on that path).
var a: c_uint = 1;
var b: c_uint = 1;
extern "C" {
    fn abort() -> void;
}
fn bar(x: c_uint, y: c_uint) -> c_uint {
    if (y >= 32 as c_uint) {
        return x;
    } else {
        return x >> (y as i32);
    }
}
fn foo(x: c_uchar, y: c_uint) -> void {
    if (y == (0 as c_uint)) {
        return;
    }
    var xd: c_uint = x as c_uint;
    var den: c_uint = xd - (2 as c_uint);
    var cc: c_uint = 0;
    unsafe {
        cc = ((0x7000 as c_uint) / den) ^ a;
        var dd: c_uint = bar(a, a);
        var t1: bool = (a - dd) != (0 as c_uint);
        var t2: bool = (a - 1 as c_uint) != (0 as c_uint);
        var t3: bool = t1 && t2;
        b = b & (((t3 as i32) as c_uint) + cc);
    }
}
fn main() -> i32 {
    foo(1 as c_uchar, 1 as c_uint);
    foo((0 - 1) as c_uchar, 1 as c_uint);
    var bv: c_uint = 0;
    unsafe {
        bv = b;
    }
    if (bv != (0 as c_uint) && ((0 - 1) as c_uchar) == (255 as c_uchar)) {
        abort();
    }
    return 0;
}
