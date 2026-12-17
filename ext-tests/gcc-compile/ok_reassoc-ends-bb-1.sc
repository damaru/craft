// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/reassoc-ends-bb-1.c
// tags: portable c99 gcc-ext
// c-note: the bodiless prototypes are spelled as extern "C"
// c-note: declarations; __attribute__((returns_twice)) on rt is
// c-note: dropped (it only marks an abnormal-call block boundary).
// c-note: The ternary is sequenced through a temporary.
extern "C" {
    fn rt() -> i32;
    fn cmp() -> bool;
}
fn f() -> c_uint {
    var s: c_uint = 0;
    var m: i32 = 0;
    rt();
    var c: bool = cmp();
    for (var i: i32 = 0; i < 4; i += 1) {
        m = -(c as i32);
        var t: c_uint = 0;
        if (m != 0) {
            t = 0 as c_uint;
        } else {
            t = 3 as c_uint;
        }
        s = s * (5 as c_uint) + t;
    }
    var b: bool = (m != -1) || c;
    return s + ((b as i32) as c_uint);
}
