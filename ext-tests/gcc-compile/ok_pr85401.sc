// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr85401.c
// tags: portable c89
// c-note: the 4-bit bit-field c is rewritten as a plain c_uint field;
// c-note: it is only read (shifted) from the zero-initialized global b,
// c-note: so the width is unobserved. The uninitialized local e is
// c-note: zero-initialized (SafeC locals need a value).
struct a {
    c: c_uint
}
var b: a = a { c: 0 };
extern "C" {
    fn h() -> i32;
    fn i(x: i32) -> i32;
}
fn d() -> a {
    var e: i32 = 0;
    var f: i32 = 0;
    unsafe {
        f = (b.c << (2 as c_uint)) as i32;
    }
    var g: i32 = h();
    while (g != 0) {
    }
    if (e == 0) {
        if (f != 0) {
            i(f);
        }
    }
    unsafe {
        return b;
    }
}
