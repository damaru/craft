// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr44038.c
// tags: portable c89
// c-note: static s1 initialised by casting the string literal "" to
// c-note: struct Ustr* is represented by a one-byte zero buffer cast to
// c-note: Ustr* inside unsafe in tst; ustr_len reads s1->data through a
// c-note: pointer taken inside unsafe.
extern "C" {
    fn ustr_xi__embed_val_get(s: ptr c_char) -> c_int;
}
struct Ustr {
    data: [1]c_char
}
var empty_buf: [1]c_char = [0];
var s1: ptr Ustr = null;
fn ustr_len(s1: ptr Ustr) -> i32 {
    var d: ptr c_char = null;
    unsafe {
        d = (&(*s1).data[0 as usize]) as ptr c_char;
    }
    return ustr_xi__embed_val_get(d) as i32;
}
fn tst(cstr: ptr c_char) -> i32 {
    var sp: ptr Ustr = null;
    unsafe {
        s1 = (&empty_buf[0 as usize]) as ptr Ustr;
        sp = s1;
    }
    return ustr_len(sp);
}
