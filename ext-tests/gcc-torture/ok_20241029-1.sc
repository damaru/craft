// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20241029-1.c
// tags: portable c89 needs-libc gcc-ext
// review: fixed wrapped the puts() foreign call in unsafe (E400)
// c-note: __attribute__((noinline)) dropped; __builtin_puts becomes
// c-note: puts with a c_char array for the literal; ++*self is sequenced
// c-note: in unsafe; the __builtin_unreachable() arm for *self == 7 is
// c-note: dropped because the break at *self == 6 precedes it; the null
// c-note: x argument is written null.
extern "C" {
    fn puts(s: ptr const c_char) -> c_int;
}
fn foo(self: ptr i32, x: ptr i32) -> void {
    var s: [5]c_char = ['f' as c_char, 'o' as c_char, 'o' as c_char, '\n' as c_char, 0];
    unsafe { puts((&s[0]) as ptr const c_char); }
    if (x != null) {
        while (true) {
            unsafe {
                *self = *self + 1;
                if (*self == 6) {
                    break;
                }
            }
        }
    }
}
fn main() -> i32 {
    var y: i32 = 0;
    foo((&y) as ptr i32, null);
    return 0;
}
