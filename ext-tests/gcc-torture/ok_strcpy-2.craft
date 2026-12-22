// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/strcpy-2.c
// tags: portable c89 needs-libc gcc-ext needs-cpp
// c-note: __builtin_strcpy becomes strcpy and __builtin_abort
// c-note: becomes abort (incidental); the noinline attribute is
// c-note: dropped. sizeof(a) is concretized to 7, the length of
// c-note: "Hi!THE" including the terminator, for the b array and
// c-note: the comparison loop. STRING is inlined as the sa array.
extern "C" {
    fn abort() -> void;
    fn strcpy(d: ptr c_char, s: ptr const c_char) -> ptr c_char;
}
const sa: [7]c_char = ['H' as c_char, 'i' as c_char, '!' as c_char, 'T' as c_char, 'H' as c_char, 'E' as c_char, 0];
fn f(a: ptr c_char) -> void {
    unsafe {
        strcpy(a, (&sa[0]) as ptr const c_char);
    }
}
fn main() -> i32 {
    var b: [7]c_char = [0, ..];
    f((&b[0]) as ptr c_char);
    for (var i: i32 = 0; i < 7; i += 1) {
        if (sa[i as usize] != b[i as usize]) {
            abort();
        }
    }
    return 0;
}
