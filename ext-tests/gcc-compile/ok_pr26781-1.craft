// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr26781-1.c
// tags: portable c89 gcc-ext
// c-note: uninitialized p/p2 are null-initialized. The string literal
// c-note: is a named str const indexed at [0] (raw_ptr of a literal
// c-note: needs a place, E306); the __const cast is dropped.
const lit: str = "\"\\";
fn zconfdump() -> void {
    var p: ptr c_char = null;
    var p2: ptr c_char = null;
    p2 = p;
    while (p2 != null) {
        var __a0: c_char = 0 as c_char;
        unsafe {
            __a0 = (lit[0]) as c_char;
        }
        if (__a0 != (0 as c_char)) {
            return;
        }
    }
}
