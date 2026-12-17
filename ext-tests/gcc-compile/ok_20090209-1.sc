// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20090209-1.c
// tags: portable c89
// c-note: char comparisons with literals are spelled with as c_char
// c-note: casts. The do-while inside the if (c != '_') branch is
// c-note: rewritten as while (true) with a break when c == '_'.
// c-note: di->subs[id] is read inside unsafe into a local. Locals
// c-note: declared in the C branches stay in their blocks (zeroed).
// c-note: The missing return on the else path is added as return null.
struct d_info {
    subs: ptr ptr i32
}
fn d_substitution(di: ptr d_info, prefix: i32) -> ptr i32 {
    var ch: c_char = ('_' as c_char);
    if (ch == ('_' as c_char)) {
        var id: c_uint = 0;
        if (ch != ('_' as c_char)) {
            while (true) {
                var new_id: c_uint = 0;
                if (new_id < id) {
                    return null;
                }
                id = new_id;
                if (ch == ('_' as c_char)) {
                    break;
                }
            }
        }
        var res: ptr i32 = null;
        unsafe {
            res = (*di).subs[id as usize];
        }
        return res;
    } else {
        var verbose: i32 = 0;
        var code: i32 = 0;
        var simple_len: i32 = 0;
        code = 0;
        simple_len = 0;
        verbose = 0;
        if ((code == 0) && (prefix != 0)) {
            var peek: c_char = ('A' as c_char);
            if ((peek == ('C' as c_char)) || (peek == ('D' as c_char))) {
                verbose = 1;
            }
        }
        if (verbose != 0) {
            code = simple_len;
        }
    }
    return null;
}
