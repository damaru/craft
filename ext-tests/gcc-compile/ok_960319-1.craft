// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/960319-1.c
// tags: portable c89 gcc-ext
// c-note: dg -std=gnu89 option dropped. g and h are implicit
// c-note: declarations in C and become extern declarations. The shift
// c-note: by 65, the uninitialised-domain part of this compile test, is
// c-note: kept as written on a c_longlong value.
extern "C" {
    fn g() -> i32;
    fn h() -> i32;
}
fn f() -> void {
    var a: [2]c_longlong = [0, 0];
    var i: i32 = 0;
    if (g() != 0) {
        if (h() != 0) {
        }
    }
    a[0] = a[0] | ((i as c_longlong) << 65);
}
