// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr66757.c
// tags: portable c89 needs-libc gcc-ext
// c-note: global a is unused and dropped; global b is never
// c-note: written so it is const gb; the unsigned char cast is
// c-note: sequenced through a c_uchar local; __builtin_abort
// c-note: becomes abort.
extern "C" {
    fn abort() -> void;
}
const gb: i32 = 0;
fn main() -> i32 {
    var tu: c_uchar = (~gb) as c_uchar;
    var t: c_uint = tu as c_uint;
    if (((t ^ (1 as c_uint)) / (255 as c_uint)) != (0 as c_uint)) {
        abort();
    }
    return 0;
}
