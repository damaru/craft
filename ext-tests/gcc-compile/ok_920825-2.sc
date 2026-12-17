// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920825-2.c
// tags: portable c89
// c-note: all a[j]=1 stores are pointer indexing inside unsafe; the
// c-note: int 1 is converted to double with as.
fn f(a: ptr f64, m: i32) -> void {
    for (var j: i32 = 0; j < m; j += 1) {
        unsafe {
            a[j] = 1.0;
        }
    }
}
fn g(a: ptr f64) -> void {
    for (var j: i32 = 0; j < 4; j += 1) {
        unsafe {
            a[j] = 1.0;
        }
    }
}
