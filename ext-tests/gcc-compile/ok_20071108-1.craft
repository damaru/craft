// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20071108-1.c
// tags: portable c99 gcc-ext
// c-note: the VLA int newcentroid[3][dim] is concretised away: its only
// c-note: uses are the __builtin_memcpy from c and reading row 2, so a
// c-note: is formed by stepping c by 2*dim elements inside unsafe and
// c-note: the __builtin_memcpy (a copy into dead local storage)
// c-note: is dropped.
fn f(dim: i32, b: ptr i32, c: ptr i32) -> i32 {
    var a: ptr i32 = null;
    var dist: i32 = 0;
    unsafe {
        a = c + ((2 * dim) as usize);
    }
    for (var i: i32 = 0; i < dim; i += 1) {
        var av: i32 = 0;
        var bv: i32 = 0;
        unsafe {
            av = a[i as usize];
            bv = b[i as usize];
        }
        dist += (av - bv) * (av - bv);
    }
    return dist;
}
