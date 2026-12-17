// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr44852.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the empty asm ("") is dropped; ++*s++ is sequenced as
// c-note: increment the pointed-to char, then advance s (C value
// c-note: semantics); work goes through sp, a copy of the
// c-note: pointer parameter s.
// c-note: __builtin_strcmp becomes cinclude string.h strcmp.
use cs = cinclude("string.h");
extern "C" {
    fn abort() -> void;
}
fn sf(s: ptr c_char, s0: ptr c_char) -> ptr c_char {
    var sp: ptr c_char = s;
    unsafe {
        while (true) {
            sp = sp - 1;
            if (*sp != ('9' as c_char)) {
                break;
            }
            if (sp == s0) {
                *sp = '0' as c_char;
                break;
            }
        }
        *sp = (*sp + 1) as c_char;
        sp = sp + 1;
    }
    return sp;
}
fn main() -> i32 {
    var s: [7]c_char = ['9' as c_char, '9' as c_char, '9' as c_char, '9' as c_char, '9' as c_char, '9' as c_char, 0];
    var exp: [7]c_char = ['1' as c_char, '9' as c_char, '9' as c_char, '9' as c_char, '9' as c_char, '9' as c_char, 0];
    var x: ptr c_char = null;
    var want: ptr c_char = null;
    unsafe {
        x = sf(((&s[0]) as ptr c_char) + 2, (&s[0]) as ptr c_char);
        want = (&s[1]) as ptr c_char;
        if (x != want || cs.strcmp((&s[0]) as ptr const c_char, (&exp[0]) as ptr const c_char) != 0) {
            abort();
        }
    }
    return 0;
}
