// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr34127.c
// tags: portable c89
// c-note: --*pfmt decrements the char pointed to, sequenced through an
// c-note: i32 temp. fmt is a var parameter (its address is taken and cast
// c-note: to ptr ptr c_char inside unsafe), matching the C (char **) cast.
fn whichtable(pfmt: ptr ptr c_char) -> void {
    unsafe {
        var pc: ptr c_char = *pfmt;
        var cv: i32 = (*pc as i32) - 1;
        *pc = cv as c_char;
    }
}
fn prepare_s(var fmt: ptr const c_char) -> void {
    var pp: ptr ptr c_char = null;
    unsafe {
        pp = (&fmt) as ptr ptr c_char;
    }
    whichtable(pp);
}
