// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20041018-1.c
// tags: portable c89
fn foo(y: i32, z: i32, t: ptr ptr c_uchar, c: ptr ptr i32, b: ptr i32) -> void {
    var a: [2]c_uchar = [0, 0];
    for (var j: i32 = 0; j < z; j += 1) {
        for (var i: i32 = 0; i < y; i += 1) {
            for (var k: i32 = 0; k < 3; k += 1) {
                unsafe {
                    c[0 as usize][k as usize] += 3 * b[k as usize];
                }
            }
            a[0 as usize] = (a[0 as usize] + 3) as c_uchar;
        }
    }
    for (var i2: i32 = 0; i2 < 3; i2 += 1) {
        unsafe {
            var tv: i32 = t[0 as usize][i2 as usize] as i32;
            var cv: i32 = c[0 as usize][i2 as usize];
            var av: i32 = a[0 as usize] as i32;
            if (tv + cv / av <= 0) {
                t[0 as usize][i2 as usize] = 0;
            } else {
                t[0 as usize][i2 as usize] = (tv + cv / av) as c_uchar;
            }
        }
    }
}
