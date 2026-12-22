// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr82838.c
// tags: portable c89
struct S {
    a: c_ushort,
    b: c_ushort,
    c: c_ushort
}
var f: [10]S = [S { a: 0, b: 0, c: 0 }, ..];
fn foo(e: i32) -> void {
    var x: ptr S = null;
    unsafe {
        var v1: S = x[e as usize];
        var v2: S = x[e as usize];
        f[e as usize].b = v1.a;
        f[e as usize].c = v2.b;
    }
}
