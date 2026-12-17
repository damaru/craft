// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/900409-1.c
// tags: portable c89 needs-libc
// c-note: long masks above i32 max are built with c_long shifts (and ~
// c-note: for the complement forms) because large cast literals fail.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f1(a: c_long) -> c_long { return a & ((0xff as c_long) << (24 as c_long)); }
fn f2(a: c_long) -> c_long { return a & ~((0xff as c_long) << (24 as c_long)); }
fn f3(a: c_long) -> c_long { return a & (0xff as c_long); }
fn f4(a: c_long) -> c_long { return a & ~(0xff as c_long); }
fn f5(a: c_long) -> c_long { return a & (0xffff as c_long); }
fn f6(a: c_long) -> c_long { return a & ~(0xffff as c_long); }
fn main() -> i32 {
    var a: c_long = ((0x89ab as c_long) << (16 as c_long)) | (0xcdef as c_long);
    if (f1(a) != ((0x89 as c_long) << (24 as c_long)) || f2(a) != (0x00abcdef as c_long) || f3(a) != (0xef as c_long) || f4(a) != (((0x89ab as c_long) << (16 as c_long)) | (0xcd00 as c_long)) || f5(a) != (0xcdef as c_long) || f6(a) != ((0x89ab as c_long) << (16 as c_long))) {
        abort();
    }
    exit(0);
    return 0;
}
