// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000706-1.c
// tags: portable c89 needs-libc
// c-note: struct baz keeps its tag; foo's by-value parameter x is copied
// c-note: into local lx so bar receives the address of the local copy;
// c-note: main's (char **)0 becomes a null ptr ptr c_char local; pointer
// c-note: field tests in bar are inside unsafe.
struct baz { a: i32, b: i32, c: i32, d: i32, e: i32 }
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn bar(x: ptr baz, f: i32, g: i32, h: i32, i: i32, j: i32) -> void {
    unsafe {
        if ((*x).a != 1 || (*x).b != 2 || (*x).c != 3 || (*x).d != 4 || (*x).e != 5 || f != 6 || g != 7 || h != 8 || i != 9 || j != 10) {
            abort();
        }
    }
}
fn foo(x: baz, y: ptr ptr c_char) -> void {
    var lx: baz = x;
    bar((&lx) as ptr baz, 6, 7, 8, 9, 10);
}
fn main() -> i32 {
    var x: baz = baz { a: 0, b: 0, c: 0, d: 0, e: 0 };
    x.a = 1;
    x.b = 2;
    x.c = 3;
    x.d = 4;
    x.e = 5;
    var y: ptr ptr c_char = null;
    foo(x, y);
    exit(0);
    return 0;
}
