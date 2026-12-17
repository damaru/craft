// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/950322-1.c
// tags: portable c89 needs-libc
// c-note: Pointer indexing a[0]/a[1] is inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(a: ptr c_uchar) -> i32 {
    var x: i32 = 0;
    var y: i32 = 0;
    unsafe {
        var j: i32 = a[1] as i32;
        var i: i32 = (a[0] as i32) - j;
        if (i < 0) {
            x = 1;
            y = 0 - i;
        } else {
            x = 0;
            y = i;
        }
    }
    return x + y;
}
fn main() -> i32 {
    var a: [2]c_uchar = [(8 as c_uchar), (9 as c_uchar)];
    if (f((&a[0]) as ptr c_uchar) != 2) {
        abort();
    }
    exit(0);
    return 0;
}
