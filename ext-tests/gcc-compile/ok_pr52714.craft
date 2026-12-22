// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr52714.c
// tags: portable c89 gcc-ext
// c-note: __builtin_alloca(5 * sizeof(unsigned char*)) becomes a
// c-note: local [5] element array whose address is the stack pointer
// c-note: (alloca lifetime covered by the function body). The switch
// c-note: on *p++ is sequenced (read, then step) inside unsafe; the
// c-note: single case 0 has no default in C.
fn __re_compile_fastmap(var p: ptr c_uchar) -> i32 {
    var stackbuf: [5]ptr c_uchar = [null, null, null, null, null];
    var stack: ptr ptr c_uchar = (&stackbuf[0]) as ptr ptr c_uchar;
    var size: c_uint = 0;
    var avail: c_uint = 0;
    if (stack == null) {
        return -2;
    }
    size = 5;
    avail = 0;
    while (true) {
        var ch: c_uchar = 0;
        unsafe {
            ch = *p;
            p = p + 1;
        }
        match (ch) {
            0 => {
                if (avail == size) {
                    return -2;
                }
                unsafe {
                    stack[avail as usize] = p;
                }
                avail += 1;
            }
            default => {
            }
        }
    }
    return 0;
}
