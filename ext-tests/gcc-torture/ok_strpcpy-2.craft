// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strpcpy-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: GCC builtins harness test translated standalone
// c-note: (main_test as a plain fn, no main invented; C test is
// c-note: renamed tst). The __builtin_stpcpy/__builtin_memcpy
// c-note: calls become the plain extern stpcpy/memcpy. The
// c-note: (char *) casts of buf1/buf3 and pointer arithmetic are
// c-note: inside unsafe; buf2's global (char *)(buf1 + 32)
// c-note: initializer becomes a var global assigned in main_test
// c-note: (pointer casts cannot appear in item initializers).
extern "C" {
    fn abort() -> void;
    fn stpcpy(d: ptr c_char, s: ptr const c_char) -> ptr c_char;
    fn memcpy(d: ptr void, s: ptr const void, n: usize) -> ptr void;
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
}
const abcdefghijklmnop: [17]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 'd' as c_char, 'e' as c_char, 'f' as c_char, 'g' as c_char, 'h' as c_char, 'i' as c_char, 'j' as c_char, 'k' as c_char, 'l' as c_char, 'm' as c_char, 'n' as c_char, 'o' as c_char, 'p' as c_char, 0];
const ABCDEFG: [8]c_char = ['A' as c_char, 'B' as c_char, 'C' as c_char, 'D' as c_char, 'E' as c_char, 'F' as c_char, 'G' as c_char, 0];
const exp1: [17]c_char = ['A' as c_char, 'B' as c_char, 'C' as c_char, 'D' as c_char, 'E' as c_char, 'F' as c_char, 'G' as c_char, 0, 'i' as c_char, 'j' as c_char, 'k' as c_char, 'l' as c_char, 'm' as c_char, 'n' as c_char, 'o' as c_char, 'p' as c_char, 0];
const x_arr: [2]c_char = ['x' as c_char, 0];
const exp2: [17]c_char = ['A' as c_char, 'B' as c_char, 'C' as c_char, 'D' as c_char, 'x' as c_char, 0, 'G' as c_char, 0, 'i' as c_char, 'j' as c_char, 'k' as c_char, 'l' as c_char, 'm' as c_char, 'n' as c_char, 'o' as c_char, 'p' as c_char, 0];
const rst20: [20]c_char = ['R' as c_char, 'S' as c_char, 'T' as c_char, 'U' as c_char, 'V' as c_char, 'W' as c_char, 'X' as c_char, 'Y' as c_char, 'Z' as c_char, '0' as c_char, '1' as c_char, '2' as c_char, '3' as c_char, '4' as c_char, '5' as c_char, '6' as c_char, '7' as c_char, '8' as c_char, '9' as c_char, 0];
const rst_lower: [10]c_char = ['r' as c_char, 's' as c_char, 't' as c_char, 'u' as c_char, 'v' as c_char, 'w' as c_char, 'x' as c_char, 'y' as c_char, 'z' as c_char, 0];
var inside_main: i32 = 0;
var buf1_g: [64]c_long = [0, ..];
var buf2_g: ptr c_char = null;
var buf5_g: [20]c_long = [0, ..];
var buf7_g: [20]c_char = [0, ..];
fn tst(buf3: ptr c_long, buf4: ptr c_char, buf6: ptr c_char, n: i32) -> void {
    var i: i32 = 4;
    unsafe {
        var b1p: ptr c_char = ((&buf1_g[0]) as ptr c_long) as ptr c_char;
        var b3p: ptr c_char = buf3 as ptr c_char;
        if (stpcpy(b3p, (&abcdefghijklmnop[0]) as ptr const c_char) != b1p + 16 || memcmp(b1p as ptr const void, (&abcdefghijklmnop[0]) as ptr const c_char as ptr const void, (17 as usize)) != (0 as c_int)) { abort(); }
        if (stpcpy(b3p, (&ABCDEFG[0]) as ptr const c_char) != b1p + 7 || memcmp(b1p as ptr const void, (&exp1[0]) as ptr const c_char as ptr const void, (17 as usize)) != (0 as c_int)) { abort(); }
        var iv: i32 = i;
        i = i + 1;
        if (stpcpy(b3p + iv, (&x_arr[0]) as ptr const c_char) != b1p + 5 || memcmp(b1p as ptr const void, (&exp2[0]) as ptr const c_char as ptr const void, (17 as usize)) != (0 as c_int)) { abort(); }
    }
}
fn main_test() -> void {
    unsafe {
        inside_main = 0;
        buf2_g = (((&buf1_g[0]) as ptr c_long) + 32) as ptr c_char;
        memcpy((&buf5_g[0]) as ptr c_long as ptr void, (&rst20[0]) as ptr const c_char as ptr const void, (20 as usize));
        memcpy((&buf7_g[0]) as ptr c_char as ptr void, (&rst20[0]) as ptr const c_char as ptr const void, (20 as usize));
        tst((&buf1_g[0]) as ptr c_long, buf2_g, (&rst_lower[0]) as ptr c_char, 0);
    }
}
