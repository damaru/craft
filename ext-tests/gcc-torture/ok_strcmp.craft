// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strcmp.c
// tags: portable c89 needs-libc gcc-ext
// c-note: builtins harness test translated standalone (main_test as a
// c-note: plain fn, no main invented). __builtin_strcmp becomes
// c-note: strcmp (incidental). The globals x and bar are var globals
// c-note: accessed inside unsafe; --x and ++x are sequenced before
// c-note: the pointer arithmetic, as in C; pointer comparisons and
// c-note: arithmetic are inside unsafe.
extern "C" {
    fn abort() -> void;
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
}
const ehello: [12]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, 0];
const ehworld: [9]c_char = ['h' as c_char, 'i' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, 0];
var gx: i32 = 7;
var gbar: ptr c_char = null;
fn main_test() -> void {
    var foo: ptr const c_char = null;
    var bar: ptr const c_char = null;
    var xv: i32 = 0;
    unsafe {
        foo = (&ehello[0]) as ptr const c_char;
        gbar = (&ehworld[0]) as ptr c_char;
        bar = gbar as ptr const c_char;
        if (strcmp(foo, "hello") <= (0 as c_int)) {
            abort();
        }
        if (strcmp(foo + 2, "llo") <= (0 as c_int)) {
            abort();
        }
        if (strcmp(foo, foo) != (0 as c_int)) {
            abort();
        }
        if (strcmp(foo, "hello world ") >= (0 as c_int)) {
            abort();
        }
        if (strcmp(foo + 10, "dx") >= (0 as c_int)) {
            abort();
        }
        if (strcmp(foo + 10, "dx") >= (0 as c_int)) {
            abort();
        }
        if (strcmp(bar, "") <= (0 as c_int)) {
            abort();
        }
        if (strcmp("", bar) >= (0 as c_int)) {
            abort();
        }
        if (strcmp(bar + 8, "") != (0 as c_int)) {
            abort();
        }
        if (strcmp("", bar + 8) != (0 as c_int)) {
            abort();
        }
        gx = gx - 1;
        xv = gx;
        if (strcmp(bar + xv, "") <= (0 as c_int) || xv != 6) {
            abort();
        }
        gx = gx + 1;
        xv = gx;
        if (strcmp("", bar + xv) >= (0 as c_int) || xv != 7) {
            abort();
        }
        if (strcmp(foo, "hello") <= (0 as c_int)) {
            abort();
        }
    }
}
