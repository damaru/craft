// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr101335.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_abort becomes abort. The global a is built
// c-note: as all-ones unsigned ([0] - 1] style) in main because
// c-note: the 0xffffffff literal exceeds the i32 literal range;
// c-note: the globals become var globals accessed in unsafe.
var a_g: c_uint = 0;
var b_g: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    unsafe {
        a_g = (0 as c_uint) - (1 as c_uint);
    }
    var av: c_uint = 0 as c_uint;
    unsafe {
        av = a_g;
    }
    var c: i32 = (~av) as i32;
    var d: c_uint = (c as c_uint) - (10 as c_uint);
    if (d > (c as c_uint)) {
        c = 20;
    }
    var bv: i32 = 0 - (c | 0);
    unsafe {
        b_g = bv;
    }
    if (bv > -8) {
        abort();
    }
    return 0;
}
