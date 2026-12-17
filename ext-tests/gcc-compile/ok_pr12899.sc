// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr12899.c
// tags: portable c89
// c-note: do s++ while (*s) becomes step-then-test inside the
// c-note: infinite loop; s[1]/*s reads are inside unsafe.
fn bb_getopt_ulflags(var s: ptr c_char) -> void {
    while (true) {
        var c1: c_char = 0;
        unsafe {
            c1 = s[1];
        }
        if (c1 != (0 as c_char)) {
            while (true) {
                unsafe {
                    s = s + 1;
                }
                var c2: c_char = 0;
                unsafe {
                    c2 = *s;
                }
                if (c2 == (0 as c_char)) {
                    break;
                }
            }
        }
    }
}
