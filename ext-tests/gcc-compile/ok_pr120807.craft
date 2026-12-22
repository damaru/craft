// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr120807.c
// tags: portable c99 gcc-ext
// c-note: __UINT8_TYPE__/__UINT32_TYPE__ typedefs become c_uchar/c_uint.
// c-note: The constant 2197175160UL is built in a c_ulonglong local and
// c-note: cast to c_uint (E313); the opgd/oped globals are read/written
// c-note: inside unsafe and ^= is sequenced explicitly.
struct reg64_t {
    dword: [2]c_uint,
    byte: [8]c_uchar
}
var TestF20F_opgd: reg64_t = reg64_t { dword: [0, 0], byte: [0, ..] };
var TestF20F_oped: reg64_t = reg64_t { dword: [0, 0], byte: [0, ..] };
fn TestF20F() -> void {
    var kval_wide: c_ulonglong = 2197175160;
    var kval: c_uint = kval_wide as c_uint;
    unsafe {
        var b0: c_uchar = TestF20F_oped.byte[0];
        TestF20F_opgd.dword[0] = TestF20F_opgd.dword[0] ^ (b0 as c_uint);
    }
    for (var i: i32 = 0; i < 8; i += 1) {
        unsafe {
            if ((TestF20F_opgd.dword[0] & 1) != 0) {
                TestF20F_opgd.dword[0] = (TestF20F_opgd.dword[0] >> 1) ^ kval;
            } else {
                TestF20F_opgd.dword[0] = TestF20F_opgd.dword[0] >> 1;
            }
        }
    }
}
