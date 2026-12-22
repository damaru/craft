// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20041214-1.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: the computed-goto dispatch table is only ever indexed with
// c-note: the constant 2 (do_form_string), so the do_precision and
// c-note: do_form_integer arms are unreachable and the loop is written
// c-note: structured; __builtin_va_arg is concretised to the str_arg
// c-note: parameter (the sole call passes one const char *). Pointer
// c-note: reads and advances are inside unsafe.
extern "C" {
    fn abort() -> void;
    fn strcpy(d: ptr c_char, s: ptr const c_char) -> ptr c_char;
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
}
fn g(s: ptr c_char, format: ptr const c_char, sarg: ptr const c_char) -> i32 {
    var fmtp: ptr const c_char = null;
    var _spec: c_char = 0 as c_char;
    unsafe {
        fmtp = format;
        if (*fmtp == (0 as c_char)) {
            return 0;
        }
        while (true) {
            fmtp = fmtp + 1;
            _spec = *fmtp;
            strcpy(s, sarg);
            fmtp = fmtp + 1;
            if (*fmtp == (0 as c_char)) {
                break;
            }
        }
        return 0;
    }
}
fn f(s: ptr c_char, fmt: ptr const c_char, sarg: ptr const c_char) -> void {
    var _r: i32 = g(s, fmt, sarg);
}
fn main() -> i32 {
    var buf: [10]c_char = [0 as c_char, ..];
    var fmt: [3]c_char = ['%' as c_char, 's' as c_char, 0 as c_char];
    var sarr: [5]c_char = ['a' as c_char, 's' as c_char, 'd' as c_char, 'f' as c_char, 0 as c_char];
    f((&buf[0]) as ptr c_char, (&fmt[0]) as ptr const c_char, (&sarr[0]) as ptr const c_char);
    if (strcmp((&buf[0]) as ptr const c_char, (&sarr[0]) as ptr const c_char) != 0) {
        abort();
    }
    return 0;
}
