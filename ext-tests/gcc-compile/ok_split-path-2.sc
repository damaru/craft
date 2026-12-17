// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/split-path-2.c
// tags: portable c89
// c-note: pointer indexing is inside unsafe.
fn foo(p: ptr c_schar, n: i32) -> i32 {
    var s: i32 = 0;
    for (var i: i32 = 0; i < n; i += 1) {
        var v: c_schar = 0;
        unsafe {
            v = p[i as usize];
        }
        if (v >= (0 as c_schar)) {
            s += 1;
        } else {
            s -= 1;
        }
    }
    return s;
}