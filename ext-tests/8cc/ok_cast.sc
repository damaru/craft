// source: refs/8cc/test/cast.c
// tags: portable c89 needs-libc needs-cpp
// c-note: test.h expect/expectf macros are expanded by hand to
// c-note: abort-on-mismatch comparisons; print("...") is written as the
// c-note: printf of the same Testing text. Casts to signed/unsigned char
// c-note: are written with explicit as casts; (unsigned char)-1 is
// c-note: (0 as c_uchar) - 1.
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
fn test_signedcast() -> void {
    var c: c_uchar = (0 as c_uchar) - (1 as c_uchar);
    var i: i32 = (c as c_schar) as i32;
    if (((0 - 1) as i32) != ((i) as i32)) { abort(); };
}
fn test_unsignedcast() -> void {
    var c: c_schar = (0 as c_schar) - (1 as c_schar);
    var i: i32 = (c as c_uchar) as i32;
    if (((i > 0) as i32) != ((1) as i32)) { abort(); };
}
fn testmain() -> void {
    io.printf("Testing cast ... ");;
    if (((1.0) as f32) != ((1.0) as f32)) { abort(); };
    if (((1.0) as f32) != ((1.0) as f32)) { abort(); };
    if (((2.0) as f64) != ((2.0) as f64)) { abort(); };
    var a: [3]i32 = [0, 0, 0];
    var p: ptr i32 = (&a[0]) as ptr i32;
    unsafe {
        p = p + 2;
        *p = 5;
    }
    if (((a[2]) as i32) != ((5) as i32)) { abort(); };
    test_signedcast();
    test_unsignedcast();
}
