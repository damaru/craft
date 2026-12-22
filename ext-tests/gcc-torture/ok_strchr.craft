// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strchr.c
// tags: portable c89 needs-libc gcc-ext
// c-note: builtins harness test translated standalone (main_test as a
// c-note: plain fn, no main invented). __builtin_strchr and
// c-note: __builtin_index become strchr and index (incidental).
// c-note: The const char* foo becomes a const c_char array; pointer
// c-note: arithmetic and comparisons are inside unsafe.
extern "C" {
    fn abort() -> void;
    fn strchr(s: ptr const c_char, c: c_int) -> ptr c_char;
    fn index(s: ptr const c_char, c: c_int) -> ptr c_char;
}
const ehello: [12]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, 0];
const ehellos: [6]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, 0];
fn main_test() -> void {
    var foo: ptr const c_char = null;
    unsafe {
        foo = (&ehello[0]) as ptr const c_char;
        if (strchr(foo, 'x' as c_int) != null) {
            abort();
        }
        if ((strchr(foo, 'o' as c_int) as ptr const c_char) != foo + 4) {
            abort();
        }
        if ((strchr(foo + 5, 'o' as c_int) as ptr const c_char) != foo + 7) {
            abort();
        }
        if ((strchr(foo, 0 as c_int) as ptr const c_char) != foo + 11) {
            abort();
        }
        if (index((&ehellos[0]) as ptr const c_char, 'z' as c_int) != null) {
            abort();
        }
        if ((strchr(foo, 'o' as c_int) as ptr const c_char) != foo + 4) {
            abort();
        }
        if ((index(foo, 'o' as c_int) as ptr const c_char) != foo + 4) {
            abort();
        }
    }
}
