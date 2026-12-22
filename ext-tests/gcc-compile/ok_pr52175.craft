// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr52175.c
// tags: portable c89
// c-note: the bodiless bad prototype becomes an extern "C"
// c-note: declaration. The chained dst = src = (...) assignment and
// c-note: the *dst = *src / src += 2 loop body are sequenced by hand
// c-note: inside unsafe; src is a var parameter (it is stepped).
extern "C" {
    fn bad() -> void;
}
fn foo(var src: ptr c_char, last: ptr ptr c_char) -> ptr c_char {
    var dst: ptr c_char = null;
    unsafe {
        if (src != null) {
            dst = src;
        } else {
            dst = *last;
        }
        src = dst;
        if (*src == (0 as c_char)) {
            return null;
        }
        while (src[0 as usize] != (0 as c_char)) {
            if (src[1 as usize] == (0 as c_char)) {
                bad();
                break;
            }
            *dst = *src;
            dst = dst + 1;
            src = src + 2;
        }
        *last = src;
        *dst = 0 as c_char;
        return *last;
    }
}
