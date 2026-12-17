// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/memset-4.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_memset becomes cinclude memset and __builtin_abort
// c-note: becomes abort; sizeof(b) is the literal SIZE 15 (sizeof takes a
// c-note: type only); the noinline attribute is dropped.
use cs = cinclude("string.h");
extern "C" {
    fn abort() -> void;
}
fn f(a: ptr c_char) -> void {
    unsafe {
        cs.memset(a as ptr void, 0, 15 as usize);
    }
}
fn main() -> i32 {
    var b: [15]c_char = [0 as c_char, ..];
    for (var i: i32 = 0; i < 15; i += 1) {
        b[i] = i as c_char;
    }
    f((&b[0]) as ptr c_char);
    for (var j: i32 = 0; j < 15; j += 1) {
        if (b[j] != (0 as c_char)) {
            abort();
        }
    }
    return 0;
}
