// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20191108-1.c
// tags: portable c89
// c-note: union writes and reads are inside unsafe; the result is
// c-note: sequenced through a temporary.
union cu {
    a: f64,
    b: [2]i32
}
fn d(e: i32) -> f64 {
    var f: cu = cu { a: 0.0 };
    var r: f64 = 0.0;
    unsafe {
        f.b[0] = 15728640;
        if (e != 0) {
            r = -f.a;
        } else {
            r = f.a;
        }
    }
    return r;
}
