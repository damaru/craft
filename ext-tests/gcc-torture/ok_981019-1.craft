// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/981019-1.c
// tags: portable c89 needs-libc
// c-note: the function-local static x in f3 becomes a file-scope var
// c-note: f3_x accessed in unsafe; !x on int is an if expression;
// c-note: parameters fname/nparts are var because ff assigns them.
var f3_x: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn f1() -> void {
    abort();
}
fn f2() -> i32 {
    abort();
    return 0;
}
fn f3() -> i32 {
    unsafe {
        if (f3_x == 0) {
            f3_x = 1;
        } else {
            f3_x = 0;
        }
        return f3_x;
    }
}
fn ff(var fname: i32, part: i32, var nparts: i32) -> void {
    if (fname != 0) {
        if (nparts != 0) {
            f1();
        }
    } else {
        fname = 2;
    }
    while (f3() != 0) {
        if (nparts != 0 && f2() != 0) {
            f1();
            nparts = part;
            if (f3() != 0) {
                f1();
            }
            f1();
            break;
        }
    }
    if (nparts != 0) {
        f1();
    }
    return;
}
fn main() -> i32 {
    ff(0, 1, 0);
    return 0;
}
