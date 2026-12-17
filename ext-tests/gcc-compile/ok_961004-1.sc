// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/961004-1.c
// tags: portable c89
// c-note: K&R parameter declarations are normalised to typed SafeC
// c-note: parameters. i, j and k are var parameters because the body
// c-note: steps them. while (--i) and j >>= 1 / k >>= 1 used as values
// c-note: are sequenced explicitly inside the loop. Mixed-type arms
// c-note: convert the unsigned operand to c_longlong as C promotes it.
fn f1(o1: ptr c_longlong, o2: ptr c_longlong, o3: ptr c_longlong, var i: i32, var j: i32, var k: i32) -> void {
    while (true) {
        i = i - 1;
        if (i == 0) {
            break;
        }
        j = j >> 1;
        k = k >> 1;
        unsafe {
            o1[i] = o2[j] + o3[k];
        }
    }
}
fn f2(o1: ptr c_longlong, o2: ptr c_longlong, o3: ptr c_longlong, var i: i32, var j: i32, var k: i32) -> void {
    while (true) {
        i = i - 1;
        if (i == 0) {
            break;
        }
        j = j >> 1;
        k = k >> 1;
        unsafe {
            o1[i] = o2[j] - o3[k];
        }
    }
}
fn f3(o1: ptr c_longlong, o2: ptr c_uint, o3: ptr c_longlong, var i: i32, var j: i32, var k: i32) -> void {
    while (true) {
        i = i - 1;
        if (i == 0) {
            break;
        }
        j = j >> 1;
        k = k >> 1;
        unsafe {
            o1[i] = (o2[j] as c_longlong) + o3[k];
        }
    }
}
fn f4(o1: ptr c_longlong, o2: ptr c_longlong, o3: ptr c_uint, var i: i32, var j: i32, var k: i32) -> void {
    while (true) {
        i = i - 1;
        if (i == 0) {
            break;
        }
        j = j >> 1;
        k = k >> 1;
        unsafe {
            o1[i] = o2[j] - (o3[k] as c_longlong);
        }
    }
}
