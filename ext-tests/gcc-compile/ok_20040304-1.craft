// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040304-1.c
// tags: portable c89
// c-note: do-while rewritten as while(true) with the tok==20 test at
// c-note: (local renamed from token: prelude-name collision E201).
// c-note: the bottom; the continue in C jumps to that same test, so
// c-note: the rest_args!=0 case is folded into the guard condition.
extern "C" {
    fn macarg(p: ptr c_char, a: i32) -> i32;
}
fn cpplib_macroExpand(pfile: ptr c_char) -> void {
    var nargs: i32 = 0;
    var rest_args: i32 = 0;
    var tok: i32 = -1;
    rest_args = 0;
    while (true) {
        if (rest_args == 0) {
            if (nargs == 0) {
                rest_args = 1;
                tok = macarg(pfile, rest_args);
            }
        }
        if (tok != 20) {
            break;
        }
    }
}
