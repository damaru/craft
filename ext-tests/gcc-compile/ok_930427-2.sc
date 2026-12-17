// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930427-2.c
// tags: portable c89
// c-note: the K&R parameters are typed (v0..v3 are implicit int);
// c-note: the two ternary arguments are sequenced through temps
// c-note: (w->f is read inside unsafe). g is given an extern C
// c-note: declaration; f (implicit int) adds a return 0.
struct s {
    f: i32
}
extern "C" {
    fn g(a: i32, b: i32) -> i32;
}
fn f(w: ptr s, v0: i32, v1: i32, v2: i32, v3: i32) -> i32 {
    var arg1: i32 = 0;
    if (v0 != 0) {
        arg1 = 1;
    } else {
        unsafe {
            arg1 = (*w).f;
        }
    }
    var arg2: i32 = 0;
    if (v1 != 0) {
        arg2 = v3;
    } else {
        arg2 = v2;
    }
    g(arg1, arg2);
    return 0;
}
