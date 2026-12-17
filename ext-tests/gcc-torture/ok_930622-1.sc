// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930622-1.c
// tags: portable c89 needs-libc
// c-note: K&R g()/h(x) normalized to typed params; the file-scope var
// c-note: globals a and b are read and written inside unsafe in f/main.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var a: i32 = 1;
var b: i32 = 0;
fn g() -> i32 {
    return 0;
}
fn h(x: i32) -> void {
}
fn f() -> i32 {
    unsafe {
        if (g() == 0 - 1) {
            return 0;
        }
        a = g();
        if (b >= 1) {
            h(a);
        }
        return 0;
    }
}
fn main() -> i32 {
    unsafe {
        f();
        if (a != 0) {
            abort();
        }
    }
    exit(0);
    return 0;
}
