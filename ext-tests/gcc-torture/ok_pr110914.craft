// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr110914.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_memcpy into the byte is rewritten as a conditional
// c-note: first-byte read in unsafe; __builtin_strlen of the 6 character
// c-note: main string is concretized to the lengths 1 and 0; noipa dropped.
extern "C" {
    fn abort() -> void;
}
fn foo(s: ptr const c_char, l: c_ulong) -> i32 {
    var r: c_uchar = 0;
    if (l != (0 as c_ulong)) {
        var sp: ptr const c_char = s;
        unsafe {
            r = (*sp) as c_uchar;
        }
    }
    return r as i32;
}
fn main() -> i32 {
    var arr: [7]c_char = ['1' as c_char, '2' as c_char, '3' as c_char, '4' as c_char, '5' as c_char, '6' as c_char, 0];
    var p: ptr const c_char = (&arr[0]) as ptr const c_char;
    var a: i32 = foo(p, 1 as c_ulong);
    var b: i32 = foo(p, 0 as c_ulong);
    if (a != 49) {
        abort();
    }
    if (b != 0) {
        abort();
    }
    return 0;
}
