// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020103-1.c
// tags: portable c89
// c-note: foo is an extern "C" declaration. Field reads through x are
// c-note: sequenced into temporaries inside unsafe; (1 << 16) / 8 is
// c-note: written as 65536 / 8 in i32.
struct A_s {
    a: i32,
    b: i32,
    c: i32,
    d: i32
}
extern "C" {
    fn foo() -> i32;
}
fn bar(x: ptr A_s) -> void {
    var e: i32 = foo();
    var xb: i32 = 0;
    var xa: i32 = 0;
    var xc: i32 = 0;
    var xd: i32 = 0;
    unsafe {
        xb = (*x).b;
        xa = (*x).a;
        xc = (*x).c;
        xd = (*x).d;
    }
    e = e / xb;
    if (e < 1) {
        e = 1;
    }
    var f: i32 = (xa + xc) / e;
    if (f < xd) {
        unsafe {
            (*x).d = xd - (65536 / 8);
        }
    }
}
