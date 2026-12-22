// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/trunctfdf.c
// tags: portable c89
// c-note: long double maps to f64 (no wider float type). Pointer
// c-note: subtraction is spelled with usize casts inside unsafe;
// c-note: the stepped pointer parameters are var.
fn copy(var first: ptr f64, var last: ptr f64, var result: ptr f64) -> ptr f64 {
    var n: i32 = 0;
    unsafe {
        n = (((last as usize) - (first as usize)) / sizeof(f64)) as i32;
    }
    while (n > 0) {
        unsafe {
            *result = *first;
            first = first + 1;
            result = result + 1;
        }
        n -= 1;
    }
    return result;
}
