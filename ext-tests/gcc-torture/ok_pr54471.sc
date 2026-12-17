// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr54471.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: the __int128 branch of the #ifdef is concretized to
// c-note: c_longlong/c_ulonglong (the computed values fit in
// c-note: 64 bits); __attribute__((noinline)) is dropped. ctr is a
// c-note: var parameter because the loop decrements it.
extern "C" {
    fn abort() -> void;
}
fn foo(ixi: c_longlong, var ctr: c_uint) -> c_ulonglong {
    var irslt: c_ulonglong = 1 as c_ulonglong;
    var ix: c_longlong = ixi;
    while (ctr != (0 as c_uint)) {
        irslt = irslt * (ix as c_ulonglong);
        ix = ix * ix;
        ctr = ctr - (1 as c_uint);
    }
    if (irslt != ((14348907 as i32) as c_ulonglong)) {
        abort();
    }
    return irslt;
}
fn main() -> i32 {
    var res: c_ulonglong = foo(3 as c_longlong, 4 as c_uint);
    return 0;
}
