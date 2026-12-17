// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr26781-2.c
// tags: portable c89
// c-note: __SIZE_TYPE__ is usize. The string literal is a named str
// c-note: const indexed at [i] (raw_ptr of a literal needs a place,
// c-note: E306). for(;;) is while(true).
const lit: str = "\"\\";
fn zconfdump(i: usize) -> void {
    while (true) {
        var __a0: c_char = 0 as c_char;
        unsafe {
            __a0 = (lit[i]) as c_char;
        }
        if (__a0 != (0 as c_char)) {
            return;
        }
    }
}
