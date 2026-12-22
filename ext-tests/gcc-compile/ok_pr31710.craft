// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr31710.c
// tags: portable c89
// c-note: (-0x7fff)-1 is -32768, spelled 0-32767-1 as c_short;
// c-note: field accesses are inside unsafe and -pin->i is spelled
// c-note: (0 as c_short) - iv.
type SHORT = c_short;
struct v {
    i: SHORT
}
fn f(pin: ptr v, pout: ptr v) -> void {
    var iv: SHORT = 0 as SHORT;
    unsafe {
        iv = (*pin).i;
    }
    if (iv == ((0 - 32767 - 1) as SHORT)) {
        unsafe {
            (*pout).i = (0 as SHORT) - iv;
        }
    }
}
