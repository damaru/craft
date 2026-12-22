// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr37664.c
// tags: portable c89
// c-note: 0x8899A862 is composed from 16-bit chunks (E313) and
// c-note: 0x8E is 142; 4294967295U is (0-1) in a wider type. v is
// c-note: a var global read inside unsafe.
var v: i32 = 0;
fn foo() -> i32 {
    var au: c_ulonglong = 34969;
    au = (au * 65536) + 43042;
    var au32: c_uint = au as c_uint;
    var a: i32 = au32 as i32;
    var b: i32 = 142 * a;
    var cval: i32 = b % b;
    var maxu: c_uint = (0 as c_ulonglong - 1) as c_uint;
    var vv: i32 = 0;
    unsafe { vv = v; }
    var shifted: c_uint = maxu >> (cval as c_uint);
    if ((vv as c_uint) > shifted) {
        return vv;
    }
    return 0;
}
