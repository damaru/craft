// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr39648.c
// tags: portable c89
// c-note: the assignment in the while condition is sequenced at the
// c-note: top of a while(true) body with a break on the null char.
// c-note: yyformat is zero initialised instead of uninitialised.
fn yysyntax_error(yyp: ptr c_char) -> void {
    var yyf: ptr const c_char = null;
    var yyformat: [5]c_char = [0, ..];
    unsafe {
        yyf = (&yyformat[0]) as ptr const c_char;
    }
    while (true) {
        var ch: c_char = 0;
        var ch2: c_char = 0;
        unsafe {
            *yyp = *yyf;
            ch = *yyp;
            ch2 = yyf[1];
        }
        if (ch == (0 as c_char)) {
            break;
        }
        if (ch2 == ('s' as c_char)) {
            unsafe {
                yyf = yyf + 2;
            }
        }
    }
}
