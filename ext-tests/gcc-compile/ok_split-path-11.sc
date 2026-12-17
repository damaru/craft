// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/split-path-11.c
// tags: portable c99
// c-note: the ULL hex constants exceed the i32 literal range
// c-note: (E313), so the masks and the 2567483615 constant are
// c-note: composed from 16-bit chunks in c_ulonglong. Pointer
// c-note: indexing and shifts are inside unsafe.
fn foo(m: ptr c_ulonglong) -> void {
    var hi_mask: c_ulonglong = ((((65535 as c_ulonglong) * (65536 as c_ulonglong)) + (65535 as c_ulonglong)) << (32 as c_ulonglong)) | ((32768 as c_ulonglong) * (65536 as c_ulonglong));
    var lo_mask: c_ulonglong = (2147483647 as c_ulonglong);
    var mt_const: c_ulonglong = (((39176 as c_ulonglong) * (65536 as c_ulonglong)) + (45279 as c_ulonglong));
    for (var k: c_ulonglong = 0; k < (227 as c_ulonglong); k = k + (1 as c_ulonglong)) {
        var y: c_ulonglong = 0;
        unsafe {
            var idx: usize = (k as usize);
            y = ((m[idx] & hi_mask) | (m[idx + 1] & lo_mask));
            var addend: c_ulonglong = 0;
            if ((y & (1 as c_ulonglong)) != (0 as c_ulonglong)) {
                addend = mt_const;
            }
            m[idx] = ((m[idx + 397] ^ (y >> (1 as c_ulonglong))) ^ addend);
        }
    }
}