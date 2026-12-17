// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strcpy.c
// tags: portable c89 needs-libc gcc-ext
// c-note: GCC builtins harness test translated standalone
// c-note: (main_test as a plain fn, no main invented). The two
// c-note: __builtin_strcpy/__builtin_memcpy calls become the plain
// c-note: extern strcpy/memcpy already used; memcmp is declared
// c-note: extern (not in c99.sc). String literals, including the
// c-note: embedded-NUL expected byte strings, become const
// c_char arrays; p is a var global accessed inside unsafe.
extern "C" {
    fn abort() -> void;
    fn strcpy(d: ptr c_char, s: ptr const c_char) -> ptr c_char;
    fn memcpy(d: ptr void, s: ptr const void, n: usize) -> ptr void;
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
}
const abcde: [6]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 'd' as c_char, 'e' as c_char, 0];
const vwxyz: [6]c_char = ['v' as c_char, 'w' as c_char, 'x' as c_char, 'y' as c_char, 'z' as c_char, 0];
const empty: [1]c_char = [0];
const a0cde: [6]c_char = ['a' as c_char, 0, 'c' as c_char, 'd' as c_char, 'e' as c_char, 0];
const fghij: [6]c_char = ['f' as c_char, 'g' as c_char, 'h' as c_char, 'i' as c_char, 'j' as c_char, 0];
const a0cfghij: [9]c_char = ['a' as c_char, 0, 'c' as c_char, 'f' as c_char, 'g' as c_char, 'h' as c_char, 'i' as c_char, 'j' as c_char, 0];
const ABCDE: [6]c_char = ['A' as c_char, 'B' as c_char, 'C' as c_char, 'D' as c_char, 'E' as c_char, 0];
const WXyz: [5]c_char = ['W' as c_char, 'X' as c_char, 'y' as c_char, 'z' as c_char, 0];
const A0CDE: [6]c_char = ['A' as c_char, 0, 'C' as c_char, 'D' as c_char, 'E' as c_char, 0];
const FGHI: [5]c_char = ['F' as c_char, 'G' as c_char, 'H' as c_char, 'I' as c_char, 0];
const A0CFGHIj: [9]c_char = ['A' as c_char, 0, 'C' as c_char, 'F' as c_char, 'G' as c_char, 'H' as c_char, 'I' as c_char, 'j' as c_char, 0];
var p_g: [32]c_char = [0, ..];
fn main_test() -> void {
    unsafe {
        var bp: ptr c_char = (&p_g[0]) as ptr c_char;
        if (strcpy(bp, (&abcde[0]) as ptr const c_char) != bp || memcmp(bp as ptr const void, (&abcde[0]) as ptr const c_char as ptr const void, (6 as usize)) != (0 as c_int)) {
            abort();
        }
        if (strcpy(bp + 16, (&vwxyz[1]) as ptr const c_char) != bp + 16 || memcmp((bp + 16) as ptr const void, (&WXyz[0]) as ptr const c_char as ptr const void, (5 as usize)) != (0 as c_int)) {
            abort();
        }
        if (strcpy(bp + 1, (&empty[0]) as ptr const c_char) != bp + 1 || memcmp(bp as ptr const void, (&a0cde[0]) as ptr const c_char as ptr const void, (6 as usize)) != (0 as c_int)) {
            abort();
        }
        if (strcpy(bp + 3, (&fghij[0]) as ptr const c_char) != bp + 3 || memcmp(bp as ptr const void, (&a0cfghij[0]) as ptr const c_char as ptr const void, (9 as usize)) != (0 as c_int)) {
            abort();
        }
        if (memcpy(bp as ptr void, (&ABCDE[0]) as ptr const c_char as ptr const void, (6 as usize)) != bp as ptr void || memcmp(bp as ptr const void, (&ABCDE[0]) as ptr const c_char as ptr const void, (6 as usize)) != (0 as c_int)) {
            abort();
        }
        if (memcpy((bp + 16) as ptr void, (&vwxyz[1]) as ptr const c_char as ptr const void, (2 as usize)) != (bp + 16) as ptr void || memcmp((bp + 16) as ptr const void, (&WXyz[0]) as ptr const c_char as ptr const void, (5 as usize)) != (0 as c_int)) {
            abort();
        }
        if (memcpy((bp + 1) as ptr void, (&empty[0]) as ptr const c_char as ptr const void, (1 as usize)) != (bp + 1) as ptr void || memcmp(bp as ptr const void, (&A0CDE[0]) as ptr const c_char as ptr const void, (6 as usize)) != (0 as c_int)) {
            abort();
        }
        if (memcpy((bp + 3) as ptr void, (&FGHI[0]) as ptr const c_char as ptr const void, (4 as usize)) != (bp + 3) as ptr void || memcmp(bp as ptr const void, (&A0CFGHIj[0]) as ptr const c_char as ptr const void, (9 as usize)) != (0 as c_int)) {
            abort();
        }
        if (strcpy(bp, (&abcde[0]) as ptr const c_char) != bp || memcmp(bp as ptr const void, (&abcde[0]) as ptr const c_char as ptr const void, (6 as usize)) != (0 as c_int)) {
            abort();
        }
        if (memcpy(bp as ptr void, (&ABCDE[0]) as ptr const c_char as ptr const void, (6 as usize)) != bp as ptr void || memcmp(bp as ptr const void, (&ABCDE[0]) as ptr const c_char as ptr const void, (6 as usize)) != (0 as c_int)) {
            abort();
        }
    }
}
