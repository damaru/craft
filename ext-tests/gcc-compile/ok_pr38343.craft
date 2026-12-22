// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr38343.c
// tags: portable c89 gcc-ext
// c-note: __builtin_stpcpy is rewritten as a manual copy loop from
// c-note: a named str const; its return value is discarded as in C.
// c-note: The "01000" initializer is spelled with integer codes.
// c-note: a is a var global written inside unsafe.
struct A {
    f: [6]c_char
}
var a: [1]A = [A { f: [49, 48, 48, 48, 48, 0] }];
const lit: str = "S0022";
fn foo() -> void {
    var i: usize = 0;
    while (true) {
        var cv: c_char = 0;
        unsafe {
            cv = lit[i] as c_char;
            a[0].f[i] = cv;
        }
        if (cv == (0 as c_char)) {
            break;
        }
        i += 1;
    }
}
