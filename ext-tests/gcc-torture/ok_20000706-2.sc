// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000706-2.c
// tags: portable c89 needs-libc
// c-note: struct baz keeps its tag; foo copies its by-value x into lx so
// c-note: bar receives &lx; foo's char * parameters become ptr c_char and
// c-note: main passes null ptr locals for the C (char *)0 arguments; bar's
// c-note: pointer field tests are inside unsafe.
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
fn foo(z: ptr c_char, x: baz, y: ptr c_char) -> void {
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
    var z: ptr c_char = null;
    foo(z, x, z);
    exit(0);
    return 0;
}
