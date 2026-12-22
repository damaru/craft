// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr78622.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: __builtin_snprintf/__builtin_printf become plain extern calls;
// c-note: __attribute__ dropped; the __SCHAR_MAX__/__CHAR_BIT__/
// c-note: __SIZEOF_INT__ guard is resolved by hand (false here); format
// c-note: literals become c_char arrays; sizeof buf becomes 5 as usize.
extern "C" {
    fn abort() -> void;
    fn snprintf(s: ptr c_char, n: usize, fmt: ptr const c_char, ...) -> c_int;
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(x: i32) -> i32 {
    if (x < (4096 + 8) || x >= (4096 + 256 + 8)) {
        return -1;
    }
    var buf: [5]c_char = [0, ..];
    var fmt: [5]c_char = ['%' as c_char, 'h' as c_char, 'h' as c_char, 'd' as c_char, 0 as c_char];
    var n: i32 = snprintf((&buf[0]) as ptr c_char, 5 as usize, (&fmt[0]) as ptr const c_char, x + 1) as i32;
    var pfmt: [14]c_char = ['"' as c_char, '%' as c_char, 'h' as c_char, 'h' as c_char, 'd' as c_char, '"' as c_char, ' ' as c_char, '=' as c_char, '>' as c_char, ' ' as c_char, '%' as c_char, 'i' as c_char, '\n' as c_char, 0 as c_char];
    var dummy: i32 = printf((&pfmt[0]) as ptr const c_char, x + 1, n) as i32;
    var sink: i32 = dummy;
    if (sink == 0) {
        sink = 0;
    }
    return n;
}
fn main() -> i32 {
    if (foo(4095 + 9) != 1 || foo(4095 + 32) != 2 || foo(4095 + 127) != 3 || foo(4095 + 128) != 4 || foo(4095 + 240) != 3 || foo(4095 + 248) != 2 || foo(4095 + 255) != 2 || foo(4095 + 256) != 1) {
        abort();
    }
    return 0;
}
