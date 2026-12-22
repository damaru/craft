// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr106537-3.c
// tags: portable c89 needs-cpp gcc-ext
// c-note: __INT32_TYPE__ is int and __INTPTR_TYPE__ is long, so
// c-note: __u32 becomes i32 and the intptr cast becomes isize.
// c-note: Distinct-pointer-type comparisons are rewritten as
// c-note: usize address comparisons (the +1 steps one i32). The
// c-note: unused ret local is omitted.
struct xdp_md {
    data: ptr c_char,
    data_meta: ptr c_char
}
fn xdp_context(xdp: ptr xdp_md) -> i32 {
    var data_v: ptr void = null;
    var metadata: ptr i32 = null;
    var data_i: usize = 0;
    var meta1_i: usize = 0;
    unsafe {
        var dp: ptr c_char = (*xdp).data;
        var mp: ptr c_char = (*xdp).data_meta;
        data_v = (dp as isize) as ptr void;
        metadata = (mp as isize) as ptr i32;
        data_i = data_v as usize;
        meta1_i = (metadata + 1) as usize;
    }
    if (meta1_i > data_i) {
        return 1;
    }
    if (meta1_i >= data_i) {
        return 2;
    }
    if (meta1_i < data_i) {
        return 3;
    }
    if (meta1_i <= data_i) {
        return 4;
    }
    if (meta1_i == data_i) {
        return 5;
    }
    if (meta1_i != data_i) {
        return 5;
    }
    return 1;
}
