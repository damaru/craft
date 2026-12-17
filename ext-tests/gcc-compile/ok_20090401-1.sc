// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20090401-1.c
// tags: portable c99 needs-cpp
// c-note: the lit_from_int macro becomes a plain fn; its parameter in
// c-note: is renamed inp (in is reserved in SafeC). Pointer indexing
// c-note: is sequenced through locals inside unsafe.
fn lit_from_int(inp: i32) -> i32 {
    var r: i32 = 0;
    if (inp < 0) {
        r = (((0 - inp) << 1) | 1);
    } else {
        r = inp << 1;
    }
    return r;
}
fn init_clause(literals: ptr i32, size: i32, lits: ptr i32) -> void {
    for (var i: i32 = 0; i < size; i += 1) {
        var v: i32 = 0;
        unsafe {
            v = literals[i as usize];
        }
        var lv: i32 = lit_from_int(v);
        unsafe {
            lits[i as usize] = lv;
        }
    }
}
