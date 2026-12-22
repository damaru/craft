// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20110902.c
// tags: portable c89 gcc-ext
// c-note: __builtin_constant_p and the GNU statement expression are
// c-note: dropped: the function always computes the boolean and (in
// c-note: the non-constant branch) increments a count. That static
// c-note: count becomes a file-scope var array, updated in unsafe.
// c-note: ~0u is written as 0 - 1 in c_uint.
var cnt_arr: [2]c_uint = [0, 0];
fn f(n: c_uint, size: c_uint) -> i32 {
    var r: i32 = 0;
    if (size != (0 as c_uint)) {
        var maxv: c_uint = (0 as c_uint) - (1 as c_uint);
        if (n > (maxv / size)) {
            r = 1;
        }
    }
    unsafe {
        cnt_arr[r as usize] = cnt_arr[r as usize] + (1 as c_uint);
    }
    return r;
}
fn g(size: c_uint) -> i32 {
    return f(size / (4096 as c_uint), 4 as c_uint);
}
