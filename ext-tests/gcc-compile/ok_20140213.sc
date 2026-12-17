// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20140213.c
// tags: portable c89
// c-note: baz is an extern "C" declaration. Indexing through x and y
// c-note: is sequenced through locals inside unsafe; the baz call in
// c-note: the index expression is hoisted before the indexing.
extern "C" {
    fn baz(a: i32, b: c_ushort) -> i32;
}
fn foo(x: ptr c_uchar, y: i32) -> c_ushort {
    var r: c_ushort = 0;
    for (var i: i32 = 0; i < y; i += 1) {
        var xv: c_uchar = 0;
        unsafe {
            xv = x[i as usize];
        }
        r = ((r as i32) + (xv as i32)) as c_ushort;
    }
    return r;
}
fn bar(x: ptr c_uchar, y: ptr c_uchar) -> void {
    var key: c_ushort = foo(x, 65536);
    var br: i32 = baz(0, (0 as c_ushort));
    for (var i: i32 = 0; i < 524288; i += 1) {
        var idx: i32 = baz(i, key);
        var xv: c_uchar = 0;
        unsafe {
            xv = x[idx as usize];
            y[i as usize] = xv;
        }
    }
}
