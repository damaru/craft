// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20031010-1.c
// tags: portable c89
// c-note: inline on f1 is dropped; e - d (pointer subtraction)
// c-note: is sequenced through usize casts in unsafe.
fn f1(a: ptr i32, b: ptr i32) -> ptr i32 {
    var av: i32 = 0;
    var bv: i32 = 0;
    unsafe {
        av = *a;
        bv = *b;
    }
    if (bv < av) {
        return b;
    }
    return a;
}
fn f2(d: ptr c_char, e: ptr c_char, f: i32) -> i32 {
    var diff: usize = 0;
    unsafe {
        diff = (e as usize) - (d as usize);
    }
    var g: i32 = diff as i32;
    var fp: ptr i32 = f1((&f) as ptr i32, (&g) as ptr i32);
    var rv: i32 = 0;
    unsafe {
        rv = *fp;
    }
    return rv;
}
