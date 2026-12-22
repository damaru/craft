// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr47265.c
// tags: portable c89
// c-note: the while (n--) *dst++ = *src ? *src++ : ' ' loop is
// c-note: sequenced by hand inside unsafe; n, dst and src are var
// c-note: parameters because the body steps them.
struct S {
    a: [3]c_char,
    b: [3]c_char
}
fn bar(var dst: ptr c_char, var src: ptr const c_char, var n: c_uint) -> void {
    unsafe {
        while (n != (0 as c_uint)) {
            n = n - (1 as c_uint);
            var ch: c_char = *src;
            if (ch != (0 as c_char)) {
                *dst = *src;
                src = src + 1;
                dst = dst + 1;
            } else {
                *dst = ' ' as c_char;
                dst = dst + 1;
            }
        }
    }
}
fn foo(s: ptr S) -> void {
    var pa: ptr c_char = null;
    var pb: ptr const c_char = null;
    unsafe {
        pa = (&(*s).a[0]) as ptr c_char;
        pb = (&(*s).b[0]) as ptr const c_char;
    }
    bar(pa, pb, 3);
}
