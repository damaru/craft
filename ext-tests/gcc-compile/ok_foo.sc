// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/foo.c
// tags: portable c89
// c-note: K&R definition normalized; the parameters are var
// c-note: because the body steps them. The copy-and-step in the
// c-note: loop condition (*s1++ = *s2++) is sequenced explicitly
// c-note: (copy, then step both pointers), and the final
// c-note: pointer-minus-one is inside unsafe.

fn main(var s1: ptr i32, var s2: ptr i32) -> ptr i32 {
    while (true) {
        var ch: i32 = 0;
        unsafe {
            ch = *s2;
            *s1 = ch;
            s1 = s1 + 1;
            s2 = s2 + 1;
        }
        if (ch == 0) {
            break;
        }
    }
    unsafe {
        return s1 - 1;
    }
}
