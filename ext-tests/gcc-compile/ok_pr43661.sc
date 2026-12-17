// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr43661.c
// tags: portable c89 gcc-ext
// c-note: the GNU omitted-middle-operand form 0 ?: alt is sequenced
// c-note: explicitly (0 selects alt), as is the outer 0 ? x : 1.
fn func(x: i32) -> i32 {
    var sc: c_schar = (x ^ x) as c_schar;
    var prod_ge: bool = (1 * (sc as i32)) >= 0;
    var alt: i32 = 0;
    if (prod_ge) {
        alt = 1;
    }
    var mid: c_ushort = alt as c_ushort;
    var c0: bool = false;
    var res: i32 = 1;
    if (c0) {
        res = mid as i32;
    }
    return res;
}
