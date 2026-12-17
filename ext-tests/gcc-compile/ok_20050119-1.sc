// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20050119-1.c
// tags: portable c89
// c-note: the nested wchar function (which captured col) is inlined
// c-note: at its single call site; its tab branch (do-while padding
// c-note: with spaces until col % 8 == 0) becomes the equivalent
// c-note: while loop. *a is re-read each iteration, as in C.
extern "C" {
    fn write_char(c: c_char) -> void;
    fn len(a: ptr c_char) -> i32;
}
fn f(a: ptr c_char) -> void {
    var col: i32 = 0;
    var i: i32 = 0;
    while (i < len(a)) {
        unsafe {
            var ch: c_char = *a;
            if (ch as i32 == 9) {
                while (true) {
                    write_char(' ' as c_char);
                    col += 1;
                    if (col % 8 == 0) {
                        break;
                    }
                }
            } else {
                write_char(ch);
                col += 1;
            }
        }
        i += 1;
    }
}
