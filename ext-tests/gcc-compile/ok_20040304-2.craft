// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040304-2.c
// tags: portable c89
// c-note: typedefs spelled with c_* types. DWORD_MASK 0xffffffffULL
// c-note: composed from 16-bit chunks (E313 on the plain literal).
// c-note: Nested ternaries sequenced as if/else chains; *srca_mask
// c-note: read into a temp inside unsafe (extern global made a var).
// c-note: implicit-int foo() normalized to -> void.
var srca_mask: ptr c_ulonglong = null;
var assert_thrown: ptr i32 = null;
const LOW_BYTE_MASK: c_ulonglong = 255 as c_ulonglong;
const HIGH_BYTE_MASK: c_ulonglong = 65280 as c_ulonglong;
const WORD_MASK: c_ulonglong = 65535 as c_ulonglong;
const DWORD_MASK: c_ulonglong = (65535 as c_ulonglong) * (65536 as c_ulonglong) + (65535 as c_ulonglong);
fn foo() -> void {
    var tempA: c_ulonglong = 0;
    var tempB: c_ulonglong = 0;
    var m: c_ulonglong = 0;
    unsafe {
        m = *srca_mask;
    }
    if ((m == LOW_BYTE_MASK) || (m == HIGH_BYTE_MASK)) {
        tempA = ((tempA as c_schar) as c_ulonglong);
    } else if (m == WORD_MASK) {
        tempA = ((tempA as c_short) as c_ulonglong);
    } else if (m == DWORD_MASK) {
        tempA = ((tempA as i32) as c_ulonglong);
    }
    if ((m == LOW_BYTE_MASK) || (m == HIGH_BYTE_MASK)) {
        tempB = ((tempB as c_schar) as c_ulonglong);
    } else if (m == WORD_MASK) {
        tempB = ((tempB as c_short) as c_ulonglong);
    } else if (m == DWORD_MASK) {
        tempB = ((tempB as i32) as c_ulonglong);
    }
    if ((tempA as i32) > (tempB as i32)) {
        unsafe {
            *assert_thrown = 1;
        }
    }
}
