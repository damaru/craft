// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/rmsc.c
// tags: portable c89
// c-note: K&R typed parameters; cc3/cc4 have the implicit int
// c-note: return type, so their unsigned results convert to i32.
fn cc1(x: i32, y: i32) -> i32 {
    var z: i32 = x - y;
    if (x >= y) {
        return z + 1;
    } else {
        return z + 0;
    }
}
fn cc2(x: i32, y: i32) -> i32 {
    var z: i32 = x - y;
    if (z >= 0) {
        return z + 1;
    } else {
        return z + 0;
    }
}
fn cc3(x: c_uint, y: c_uint) -> i32 {
    var z: c_uint = x - y;
    if (x >= y) {
        return (z + (1 as c_uint)) as i32;
    } else {
        return (z + (0 as c_uint)) as i32;
    }
}
fn cc4(x: c_uint, y: c_uint) -> i32 {
    var z: c_uint = x - y;
    if (z >= (0 as c_uint)) {
        return (z + (1 as c_uint)) as i32;
    } else {
        return (z + (0 as c_uint)) as i32;
    }
}
