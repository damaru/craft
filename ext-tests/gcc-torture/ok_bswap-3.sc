// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/bswap-3.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_bswap32 in f is rewritten with plain shifts and masks;
// c-note: the noipa attributes are dropped.

extern "C" {
    fn abort() -> void;
}
fn f(av: c_uint) -> i32 {
    var bw: c_uint = ((av & (255 as c_uint)) << 24) | (((av >> 8) & (255 as c_uint)) << 16) | (((av >> 16) & (255 as c_uint)) << 8) | ((av >> 24) & (255 as c_uint));
    var r: c_uint = (bw >> 24) & (3 as c_uint);
    return r as i32;
}
fn g(av: c_uint) -> i32 {
    var r: c_uint = av & (3 as c_uint);
    return r as i32;
}
fn main() -> i32 {
    for (var b: i32 = 0; b <= 15; b += 1) {
        if (f(b as c_uint) != g(b as c_uint)) {
            abort();
        }
    }
    return 0;
}
