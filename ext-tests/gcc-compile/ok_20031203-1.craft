// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20031203-1.c
// tags: portable c89
// c-note: the for-loop increment ++p is sequenced at the end of
// c-note: the body (the backslash branch steps p an extra time,
// c-note: as in C); the dereference tests are sequenced through
// c-note: unsafe temps; the two identical else branches are kept.
extern "C" {
    fn make_file_symbol_completion_list(s: ptr c_char) -> void;
}
fn location_completer(text: ptr c_char) -> void {
    var p: ptr c_char = text;
    var symbol_start: ptr c_char = text;
    while (true) {
        var pc: c_char = 0;
        unsafe {
            pc = *p;
        }
        if (pc == (0 as c_char)) {
            break;
        }
        var p1: c_char = 0;
        unsafe {
            p1 = *(p + 1);
        }
        if ((pc == ('\\' as c_char)) && (p1 == ('\'' as c_char))) {
            unsafe {
                p = p + 1;
            }
        } else if (pc == (':' as c_char)) {
            unsafe {
                symbol_start = p + 1;
            }
        } else {
            unsafe {
                symbol_start = p + 1;
            }
        }
        make_file_symbol_completion_list(symbol_start);
        unsafe {
            p = p + 1;
        }
    }
}
