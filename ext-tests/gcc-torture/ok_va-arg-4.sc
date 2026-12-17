// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/va-arg-4.c
// tags: portable c89 needs-libc needs-cpp
// c-note: va_list/va_start/va_arg have no SafeC equivalent, so f
// c-note: takes the three trailing int arguments concretely
// c-note: (42, 'x', 0 from the sole call); the static big becomes a
// c-note: const bigx global.
struct big { a: [32]c_char }
const bigx: big = big { a: ['a' as c_char, 'b' as c_char, 'c' as c_char, 0 as c_char, ..] };
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(x: big, s: ptr c_char, v0: i32, v1: i32, v2: i32) -> void {
    if (x.a[0] != ('a' as c_char) || x.a[1] != ('b' as c_char) || x.a[2] != ('c' as c_char)) {
        abort();
    }
    if (v0 != 42) {
        abort();
    }
    if (v1 != 'x' as i32) {
        abort();
    }
    if (v2 != 0) {
        abort();
    }
    return;
}
fn main() -> i32 {
    var empty: [1]c_char = [0 as c_char];
    f(bigx, (&empty[0]) as ptr c_char, 42, 'x' as i32, 0);
    exit(0);
    return 0;
}
