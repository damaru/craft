// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr36817.c
// tags: portable c89
// c-note: *p++ is sequenced as the zero store then p = p + 1 inside
// c-note: unsafe. The second loop counter is renamed i2 (a second
// c-note: for(var i) in one block is a redeclaration). p is null as in C
// c-note: (compile-only test).
fn xxx() -> void {
    var p: ptr c_uint = null;
    for (var i: c_uint = 0; i < 4; i += 1) {
        unsafe {
            *p = 0;
            p = p + 1;
        }
    }
    for (var i2: c_uint = 0; i2 < 4; i2 += 1) {
        unsafe {
            *p = 0;
            p = p + 1;
        }
    }
}
