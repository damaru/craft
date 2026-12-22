// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/split-path-13.c
// tags: portable c89
// c-note: PR tree-optimization/112402 comment dropped.
// c-note: Pointer indexing is sequenced through t in unsafe.
fn foo(p: ptr c_schar, n: i32) -> i32 {
    var s: i32 = 0;
    for (var i: i32 = 0; i < n; i += 1) {
        var t: i32 = 0;
        var v: c_schar = 0;
        unsafe {
            v = p[i as usize];
        }
        if (v >= (0 as c_schar)) {
            t = 1;
        } else {
            t = -1;
        }
        s += t;
    }
    return s;
}