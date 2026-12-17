// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strrchr.c
// tags: portable c89 needs-libc gcc-ext
// c-note: GCC builtins harness test translated standalone
// c-note: (main_test as a plain fn, no main invented). The
// c-note: __builtin_strrchr/__builtin_rindex calls become the
// c-note: plain extern strrchr/rindex already used. The foo/bar
// c-note: strings become const c_char arrays with var pointer
// c-note: globals bar_g/x_g accessed inside unsafe; x++ is
// c-note: sequenced before the strrchr call.
extern "C" {
    fn abort() -> void;
    fn strrchr(s: ptr const c_char, c: c_int) -> ptr c_char;
    fn rindex(s: ptr const c_char, c: c_int) -> ptr c_char;
}
const helloworld: [12]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, 0];
const hiworld: [9]c_char = ['h' as c_char, 'i' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, 0];
const hello: [6]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, 0];
var bar_g: ptr c_char = null;
var x_g: i32 = 7;
fn main_test() -> void {
    unsafe {
        var foo: ptr const c_char = (&helloworld[0]) as ptr const c_char;
        var fooc: ptr c_char = foo as ptr c_char;
        bar_g = (&hiworld[0]) as ptr c_char;
        if (strrchr(foo, 'x' as c_int) != null) { abort(); }
        if (strrchr(foo, 'o' as c_int) != fooc + 7) { abort(); }
        if (strrchr(foo, 'e' as c_int) != fooc + 1) { abort(); }
        if (strrchr(foo + 3, 'e' as c_int) != null) { abort(); }
        if (strrchr(foo, (0 as c_char) as c_int) != fooc + 11) { abort(); }
        if (strrchr(bar_g, (0 as c_char) as c_int) != bar_g + 8) { abort(); }
        if (strrchr(bar_g + 4, (0 as c_char) as c_int) != bar_g + 8) { abort(); }
        var xv: i32 = x_g;
        x_g = x_g + 1;
        if (strrchr(bar_g + ((xv & 3) as usize), (0 as c_char) as c_int) != bar_g + 8) { abort(); }
        if (x_g != 8) { abort(); }
        if (rindex((&hello[0]) as ptr const c_char, 'z' as c_int) != null) { abort(); }
        if (strrchr(foo, 'o' as c_int) != fooc + 7) { abort(); }
        if (rindex(foo, 'o' as c_int) != fooc + 7) { abort(); }
    }
}
