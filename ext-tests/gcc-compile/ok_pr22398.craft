// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr22398.c
// tags: portable c89 needs-cpp
// c-note: the #if guards resolve to the LP64 branch (ULONG_MAX is
// c-note: 2^64-1), so NUM is 0xf000000000000000, spelled as a shift
// c-note: of c_ulonglong locals (E313/E601 on the literal). The
// c-note: __builtin_exit main in the false branch is dropped by the
// c-note: preprocessor resolution.
fn func1(rw: ptr void) -> i32 {
    var num: c_ulong = ((15 as c_ulonglong) << (60 as c_ulonglong)) as c_ulong;
    var res: i32 = 0;
    unsafe {
        if ((rw != null) && ((rw as c_ulong) >= num)) {
            res = 1;
        }
    }
    return res;
}
fn func2(rw: ptr void) -> void {
    var num: c_ulong = ((15 as c_ulonglong) << (60 as c_ulonglong)) as c_ulong;
    unsafe {
        while ((rw != null) && ((rw as c_ulong) >= num)) {
        }
    }
}
