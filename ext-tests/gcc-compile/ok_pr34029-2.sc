// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr34029-2.c
// tags: portable c89 gcc-ext needs-libc
// c-note: __builtin_strchr is rewritten as a hand-declared strchr (not in
// c-note: c99.sc). The char arrays s and t are named str consts reached via
// c-note: raw_ptr inside unsafe. The (long) pointer casts are spelled as
// c_long casts of the pointers inside unsafe. The '.' argument is passed
// c-note: as the c_int code of the character.
const s_str: str = "ab.cd.efghijk";
const t_str: str = "abcde";
extern "C" {
    fn strchr(s: ptr const c_char, c: c_int) -> ptr c_char;
}
fn foo(x: ptr const c_char) -> c_long {
    var a: ptr c_char = null;
    var tp: ptr const c_char = null;
    unsafe {
        tp = raw_ptr(t_str) as ptr const c_char;
        a = strchr(raw_ptr(s_str) as ptr const c_char, '.' as c_int);
    }
    var res: c_long = 0;
    unsafe {
        res = (a as c_long) + (1 - (tp as c_long));
    }
    return res;
}
