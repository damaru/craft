// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr94724.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the comma expression is sequenced: a is assigned the 0/1
// c-note: value of (0 >= 0); the discarded comparison result is omitted.
var a_g: c_short = 0 as c_short;
var b_g: c_short = 0 as c_short;
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var t: i32 = 0;
    if (0 >= 0) {
        t = 1;
    }
    unsafe {
        a_g = t as c_short;
        var bv: c_short = b_g;
        if (bv != bv) {
            abort();
        }
    }
    var av: c_short = 0 as c_short;
    unsafe {
        av = a_g;
    }
    if (av != (1 as c_short)) {
        abort();
    }
    return 0;
}
