// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20050122-2.c
// tags: portable c89 gcc-ext
// c-note: the nested h (with __label__ lab and goto into g) is
// c-note: lifted to file scope returning a flag: 1 means n == 2,
// c-note: which g turns into the original goto lab. The goto stays
// c-note: inside unsafe. noreturn on foo is dropped.
var n: i32 = 0;
extern "C" {
    fn foo() -> void;
}
fn h() -> i32 {
    unsafe {
        if (n == 2) {
            return 1;
        }
    }
    return 0;
}
fn g() -> void {
    var f1: () -> void = foo;
    var f2: () -> i32 = h;
    unsafe {
        var r: i32 = f2();
        if (r != 0) {
            goto lab;
        }
        if (n != 0) {
            f1();
        }
        n = 1;
    lab:
        n += 1;
    }
}
