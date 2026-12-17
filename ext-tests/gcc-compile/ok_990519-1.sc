// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/990519-1.c
// tags: portable c89
// c-note: the 1-bit fields become plain i32 fields; this file only
// c-note: reads them, so nonzero tests spell the C && on the fields
// c-note: (assignment truncation to one bit is not exercised here).
struct ParamOptions {
    names: i32,
    types: i32
}
fn p_param(o: ptr ParamOptions) -> i32 {
    var t: i32 = 0;
    var nm: i32 = 0;
    unsafe {
        t = (*o).types;
        nm = (*o).names;
    }
    if ((t != 0) && (nm != 0)) {
        return 1;
    }
    return 0;
}
