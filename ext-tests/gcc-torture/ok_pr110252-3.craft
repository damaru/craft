// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr110252-3.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the large c_uint initializer is built from a u64 local and the
// c-note: global is set inside unsafe in main; the ternary is sequenced
// c-note: reusing ~a computed once; noipa dropped.
extern "C" {
    fn abort() -> void;
}
var ga: c_uint = 0;
fn sinkandcheck(b: c_uint) -> void {
    var av: c_uint = 0;
    unsafe {
        av = ga;
    }
    if (av != b) {
        abort();
    }
}
fn main() -> i32 {
    var big: u64 = 1387579096;
    unsafe {
        ga = big as c_uint;
        var na: c_uint = ~ga;
        if ((1 as c_uint) < na) {
            ga = 1 as c_uint;
        } else {
            ga = na;
        }
    }
    sinkandcheck(1 as c_uint);
    return 0;
}
