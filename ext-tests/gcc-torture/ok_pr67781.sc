// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr67781.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: the __UINT32_TYPE__/__UINT8_TYPE__ typedef branches are
// c-note: resolved to c_uint/c_uchar; the anonymous struct is
// c-note: named Pr_s and global s is gs, read in unsafe; hex
// c-note: constants are composed byte-wise in c_uint; the
// c-note: sizeof guard is dropped (32-bit unsigned int assumed);
// c-note: __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
struct Pr_s { a: c_uint, b: c_uchar }
var gs: Pr_s = Pr_s { a: (((18 as c_uint) << (16 as c_uint)) | ((52 as c_uint) << (8 as c_uint)) | (86 as c_uint)), b: 120 as c_uchar };
fn pr67781() -> c_uint {
    var av: c_uint = 0 as c_uint;
    var bv: c_uchar = 0 as c_uchar;
    unsafe {
        av = gs.a;
        bv = gs.b;
    }
    return ((av << (8 as c_uint)) | (bv as c_uint));
}
fn main() -> i32 {
    var expv: c_uint = ((18 as c_uint) << (24 as c_uint)) | ((52 as c_uint) << (16 as c_uint)) | ((86 as c_uint) << (8 as c_uint)) | (120 as c_uint);
    if (pr67781() != expv) {
        abort();
    }
    return 0;
}
