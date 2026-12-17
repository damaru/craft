// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr38505.c
// tags: portable c89 gcc-ext
// c-note: the extern array d[] is defined here with 20 unsigned
// c-note: short elements, exactly what the sizeof(s.b) copy reads.
// c-note: __builtin_memcpy is
// c-note: rewritten as element loops: g into s.a is exactly the
// c-note: sizeof(g) bytes at &s, and d into s.b is sizeof(s.b).
// c-note: Reads of the var global d are inside unsafe.
struct S {
    a: [50]c_ushort,
    b: [20]c_ushort,
}
var d: [20]c_ushort = [0, ..];
extern "C" {
    fn bar(s: ptr S) -> void;
    fn baz(g: ptr c_ushort) -> void;
}
fn foo() -> void {
    var s: S = S {};
    var g: [50]c_ushort = [0, ..];
    baz((&g[0]) as ptr c_ushort);
    var i: i32 = 0;
    while (i < 50) {
        s.a[i as usize] = g[i as usize];
        i += 1;
    }
    var j: i32 = 0;
    while (j < 20) {
        unsafe { s.b[j as usize] = d[j as usize]; }
        j += 1;
    }
    bar((&s) as ptr S);
}
