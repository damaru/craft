// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/921021-1.c
// tags: portable c89
// c-note: h and g are given extern C declarations (h returns int,
// c-note: g returns void); f has implicit int return, spelled i32
// c-note: with a fall-off return 0 added.
extern "C" {
    fn h() -> i32;
    fn g() -> void;
}
fn f() -> i32 {
    var x: i32 = 1;
    while (x != 0) {
        x = h();
        if (x != 0) {
            g();
        }
    }
    return 0;
}
