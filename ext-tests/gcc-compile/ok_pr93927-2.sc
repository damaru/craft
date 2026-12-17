// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr93927-2.c
// tags: portable c89 gcc-ext
// c-note: the C declarator gives strchr a __SIZE_TYPE__
// c-note: return; it is normalised to the standard char *
// c-note: return. !!p becomes p != null. The "0"/"1" literals
// c-note: become named c_char arrays.
const zero_str: [2]c_char = ['0' as c_char, 0 as c_char];
const one_str: [2]c_char = ['1' as c_char, 0 as c_char];
extern "C" {
    fn strchr(s: ptr c_char, c: i32) -> ptr c_char;
}
fn foo(x: ptr c_char) -> ptr c_char {
    if (strchr(x, 0) != null) {
        return (&zero_str[0]) as ptr c_char;
    }
    return (&one_str[0]) as ptr c_char;
}
