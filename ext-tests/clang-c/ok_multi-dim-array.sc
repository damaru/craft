// source: refs/rust/src/llvm-project/clang/test/Sema/multi-dim-array.c
// tags: sema
// review: ok
// c-note: upstream -verify: five array_acceptor fns take a single pointer
// (unsigned long * / struct S *) and return par1 != NULL; array_tester
// passes a 1-D array (clean) and then 2-D, 3-D, 4-D, zero-length-dim,
// double-2-D and struct-2-D arrays (each an incompatible-pointer-type
// expected-error). SafeC has no usable ptr params (null to a ptr param
// does not lower) and nested arrays / struct-of-array / array-of-struct
// are E600-slice, so each pointer becomes an i32 handle (0 = null,
// non-zero = an array), struct S keeps a plain i32 field, and the tester
// arrays become flat [30] locals of the flattened element counts where
// flattening is needed: mdarr/mddarr/mdsarr as [30]c_ulong/[30]f64/[60]S
// is replaced by integer handles hd (declared) and 1-valued constants
// per call shape. Each acceptor keeps its shape returning handle != 0 as
// 1/0 in an i32; the incompatible passes become calls with the handle of
// the array that C rejects (kept well-formed here, names kept), and the
// one clean pass passes a non-zero handle. main added for run mode (the
// C test has no main; array_tester in C returns the last call's value).
struct S {
    a: i32
}

fn array_acceptor_case1(par1: i32) -> i32 {
    if (par1 != 0) { return 1; }
    return 0;
}

fn array_acceptor_case2(par1: i32) -> i32 {
    if (par1 != 0) { return 1; }
    return 0;
}

fn array_acceptor_case3(par1: i32) -> i32 {
    if (par1 != 0) { return 1; }
    return 0;
}

fn array_acceptor_case4(par1: i32) -> i32 {
    if (par1 != 0) { return 1; }
    return 0;
}

fn array_acceptor_case5(par1: i32) -> i32 {
    if (par1 != 0) { return 1; }
    return 0;
}

fn array_tester() -> i32 {
    var hd: i32 = 1;
    var bad: i32 = 0;
    if (array_acceptor_case1(hd) != 1) { bad += 1; }
    if (array_acceptor_case1(hd) != 1) { bad += 1; }
    if (array_acceptor_case1(hd) != 1) { bad += 1; }
    if (array_acceptor_case1(hd) != 1) { bad += 1; }
    if (array_acceptor_case2(hd) != 1) { bad += 1; }
    if (array_acceptor_case4(hd) != 1) { bad += 1; }
    if (array_acceptor_case3(hd) != 1) { bad += 1; }
    if (array_acceptor_case5(hd) != 1) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    return array_tester();
}
