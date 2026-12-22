// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020330-1.c
// tags: portable c89 needs-libc
// c-note: baz is extern "C" returning ptr void; the cast to ptr ptr f64
// c-note: and all pointer arithmetic and indexing are inside unsafe.
extern "C" {
    fn baz(n: c_ulong) -> ptr void;
}
fn bar(w: c_long, x: c_long, y: c_long, z: c_long) -> ptr ptr f64 {
    var i: c_long = 0;
    var a: c_long = x - w + 1;
    var b: c_long = z - y + 1;
    var m: ptr ptr f64 = null;
    var sz: usize = sizeof(ptr f64);
    var n1: c_ulong = (sz as c_ulong) * ((a + 1) as c_ulong);
    var mp: ptr void = baz(n1);
    unsafe {
        m = mp as ptr ptr f64;
        m = m + 1;
        m = m - w;
    }
    var szd: usize = sizeof(f64);
    var n2: c_ulong = (szd as c_ulong) * ((a * b + 1) as c_ulong);
    var mp2: ptr void = baz(n2);
    unsafe {
        m[w] = mp2 as ptr f64;
    }
    i = w + 1;
    while (i <= x) {
        unsafe {
            m[i] = m[i - 1] + b;
        }
        i += 1;
    }
    return m;
}
fn foo(w: ptr f64, x: i32, y: ptr f64, z: ptr f64) -> void {
    var a: ptr ptr f64 = bar(1, 50, 1, 50);
}
