// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr55875.c
// tags: portable c89 needs-libc gcc-ext
// c-note: implicit-int t gains an explicit i32 return (0) where C
// c-note: falls off the end; the caller ignores it. The infinite main
// c-note: loop ends via exit(0) inside t, as in C. __attribute__
// c-note: ((noinline)) is dropped. Global a is renamed ga and its
// c-note: writes are inside unsafe.
var ga: [251]i32 = [0, ..];
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn t(i: i32) -> i32 {
    if (i == 0) {
        exit(0);
    }
    if (i > 255) {
        abort();
    }
    return 0;
}
fn main() -> i32 {
    var i: c_uint = 0 as c_uint;
    while (true) {
        var arg: i32 = ((i + (5 as c_uint)) as c_uchar) as i32;
        var rv: i32 = t(arg);
        unsafe {
            ga[i as usize] = rv;
        }
        i = i + (1 as c_uint);
    }
    return 0;
}
