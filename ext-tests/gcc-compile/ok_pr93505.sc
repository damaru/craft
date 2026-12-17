// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr93505.c
// tags: portable c89 gcc-ext
// c-note: __builtin_bswap64 is rewritten as explicit byte
// c-note: swapping with shifts and masks. The value is -a
// c-note: computed in c_ulonglong from the global (read in
// c-note: unsafe). The variable shifts keep the C forms; a
// c-note: count >= 32 would be UB at run time in C as well.
var a: c_uint = 0 as c_uint;
fn foo(var x: c_uint) -> c_uint {
    var av: c_ulonglong = 0 as c_ulonglong;
    unsafe {
        av = (0 as c_ulonglong) - (a as c_ulonglong);
    }
    var sw: c_ulonglong = 0 as c_ulonglong;
    sw = sw | (((av & (255 as c_ulonglong)) << (56 as c_ulonglong)));
    sw = sw | ((((av >> (8 as c_ulonglong)) & (255 as c_ulonglong)) << (48 as c_ulonglong)));
    sw = sw | ((((av >> (16 as c_ulonglong)) & (255 as c_ulonglong)) << (40 as c_ulonglong)));
    sw = sw | ((((av >> (24 as c_ulonglong)) & (255 as c_ulonglong)) << (32 as c_ulonglong)));
    sw = sw | ((((av >> (32 as c_ulonglong)) & (255 as c_ulonglong)) << (24 as c_ulonglong)));
    sw = sw | ((((av >> (40 as c_ulonglong)) & (255 as c_ulonglong)) << (16 as c_ulonglong)));
    sw = sw | ((((av >> (48 as c_ulonglong)) & (255 as c_ulonglong)) << (8 as c_ulonglong)));
    sw = sw | (((av >> (56 as c_ulonglong)) & (255 as c_ulonglong)));
    var y: c_uint = ((32 as c_ulonglong) - sw) as c_uint;
    var amt: c_uint = (((0 as c_uint) - y) & (31 as c_uint));
    x = ((x << y) | (x >> amt));
    x = x >> (31 as c_uint);
    return x;
}
