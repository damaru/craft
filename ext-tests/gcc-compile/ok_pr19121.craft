// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr19121.c
// tags: portable c89 needs-libc gcc-ext
// c-note: The dg -fpermissive option is dropped. strchr is declared
// c-note: extern "C" (it is not in the cinclude set); the ternary char
// c-note: result is sequenced. Array decay of Itokenbuf is spelled
// c-note: (&(*my_perl).Itokenbuf[0]) inside unsafe; static inline is a
// c-note: plain fn.
struct PerlInterpreter {
    Itokenbuf: [256]c_char
}
extern "C" {
    fn strchr(s: ptr const c_char, c: c_int) -> ptr c_char;
}
fn S_missingterm(var s: ptr c_char) -> void {
    var tmpbuf: [1]c_char = [0];
    var q: c_char = 0;
    if (s == null) {
        s = (&tmpbuf[0]) as ptr c_char;
    }
    var found: ptr c_char = strchr(s, '"' as c_int);
    if (found != null) {
        q = '\'' as c_char;
    } else {
        q = '"' as c_char;
    }
}
fn S_scan_heredoc(my_perl: ptr PerlInterpreter, var s: ptr c_char, i: i32) -> void {
    var term: c_char = 0;
    var bufp: ptr c_char = null;
    unsafe {
        term = (*my_perl).Itokenbuf[0];
        bufp = (&(*my_perl).Itokenbuf[0]) as ptr c_char;
    }
    if (i != 0) {
        unsafe {
            *s = term;
        }
        S_missingterm(bufp);
    } else {
        S_missingterm(bufp);
    }
}
