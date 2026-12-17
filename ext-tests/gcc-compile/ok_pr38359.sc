// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr38359.c
// tags: portable c89
// c-note: _Bool parameters are bool. 0xffffff7e is composed from
// c-note: 16-bit chunks (E313). signed alone is i32.
fn _ov_64_seek_lap(x1: bool, x2: bool, x3: bool) -> c_uint {
    var ltmp_3978_7__PHI_TEMPORARY: c_uint = 0;
    var ltmp_4011_7: i32 = 0;
    if ((!x1) || (!x2)) {
        while (true) {
        }
    }
    if (x3) {
        var big: c_ulonglong = 65535;
        big = (big * 65536) + 65406;
        ltmp_3978_7__PHI_TEMPORARY = big as c_uint;
    } else {
        ltmp_3978_7__PHI_TEMPORARY = 1;
    }
    ltmp_4011_7 = 0 - 1;
    return (ltmp_4011_7 >> (ltmp_3978_7__PHI_TEMPORARY as i32)) as c_uint;
}
