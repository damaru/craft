// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/950816-2.c
// tags: portable c89 gcc-ext
// c-note: the -fpermissive dg option is dropped. func(&c) passes a
// c-note: float* where C declares char* (accepted by GCC only under
// c-note: -fpermissive); it is spelled by casting &c to ptr c_char
// c-note: inside unsafe. The nested ternary is sequenced into res;
// c-note: the uninitialised floats are zero-initialised. The missing
// c-note: return becomes return 0.
extern "C" {
    fn func(p: ptr c_char) -> i32;
}
fn f() -> i32 {
    var i: i32 = 0;
    var a: f32 = 0.0;
    var b: f32 = 0.0;
    var c: f32 = 0.0;
    var val: [2]c_uchar = [0, ..];
    var fp: ptr c_char = null;
    unsafe {
        fp = (&c) as ptr void as ptr c_char;
    }
    i = func(fp);
    var res: f32 = 0.0;
    if (c < a) {
        res = a;
    } else if (c >= (1.0 as f32)) {
        res = b;
    } else {
        res = c;
    }
    val[0] = res as c_uchar;
    return 0;
}
