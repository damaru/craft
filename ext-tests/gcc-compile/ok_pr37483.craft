// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr37483.c
// tags: portable c89
// c-note: value is uninitialized in C on the i!=0 path and zero here.
// c-note: 0xFFFFFFFF is composed from 16-bit chunks (E313).
fn foo(count: c_uint, i: i32) -> c_ulonglong {
    var value: c_ulonglong = 0;
    var mask: c_ulonglong = 65535;
    mask = (mask * 65536) + 65535;
    if (i == 0) {
        value = (value & mask) >> (count as i32);
    }
    return value;
}
