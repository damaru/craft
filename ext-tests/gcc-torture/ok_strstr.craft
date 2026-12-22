// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strstr.c
// tags: portable c89 needs-libc gcc-ext
// c-note: builtins harness test translated standalone (main_test as a
// c-note: plain fn, no main invented). The single __builtin_strstr call
// c-note: is incidental and is rewritten to the extern strstr. The
// c-note: string literal becomes a named str const; pointer arithmetic
// c-note: and comparisons are inside unsafe.
const foo_lit: str = "hello world";
extern "C" {
    fn abort() -> void;
    fn strstr(s1: ptr const c_char, s2: ptr const c_char) -> ptr c_char;
}
fn main_test() -> void {
    var foo: ptr c_char = null;
    var earr: [1]c_char = [0 as c_char];
    unsafe {
        foo = raw_ptr(foo_lit) as ptr c_char;
        if (strstr(foo, (&earr[0]) as ptr const c_char) != foo) {
            abort();
        }
        if (strstr(foo + 4, (&earr[0]) as ptr const c_char) != foo + 4) {
            abort();
        }
        var harr: [2]c_char = ['h' as c_char, 0 as c_char];
        var warr: [2]c_char = ['w' as c_char, 0 as c_char];
        var oarr: [2]c_char = ['o' as c_char, 0 as c_char];
        var world: [6]c_char = ['w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, 0 as c_char];
        if (strstr(foo, (&harr[0]) as ptr const c_char) != foo) {
            abort();
        }
        if (strstr(foo, (&warr[0]) as ptr const c_char) != foo + 6) {
            abort();
        }
        if (strstr(foo + 6, (&oarr[0]) as ptr const c_char) != foo + 7) {
            abort();
        }
        if (strstr(foo + 1, (&world[0]) as ptr const c_char) != foo + 6) {
            abort();
        }
        if (strstr(foo + 1, (&world[0]) as ptr const c_char) != foo + 6) {
            abort();
        }
    }
}
