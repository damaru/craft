// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20001226-1.c
// tags: portable c89 needs-cpp
// c-note: the C/C4/.../C4096 macro DAG (4096 comparisons, with duplicates)
// c-note: is written as nested loops over y (outer) and x (inner) with the
// c-note: same gt/lt return constants; large hex constants are composed
// c-note: from 16-bit chunks to stay in literal range.
fn foo(x: ptr i32, y: ptr i32) -> c_uint {
    for (var j: usize = 0; j < 64; j += 1) {
        for (var i: usize = 0; i < 64; i += 1) {
            var xv: i32 = 0;
            var yv: i32 = 0;
            unsafe {
                xv = x[i];
                yv = y[j];
            }
            if (xv > yv) {
                return (0x12345678 as u32) as c_uint;
            }
            if (xv < yv) {
                return (((0xF012 as u32) << 16) | (0x3456 as u32)) as c_uint;
            }
        }
    }
    return (0x01234567 as u32) as c_uint;
}