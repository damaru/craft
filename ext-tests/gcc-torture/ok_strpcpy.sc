// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strpcpy.c
// tags: portable c89 needs-libc gcc-ext needs-cpp
// c-note: GCC builtins harness test translated standalone
// c-note: (main_test as a plain fn, no main invented). The
// c-note: __builtin_stpcpy call becomes the plain extern stpcpy
// c-note: already used. The !__i386__ && !__x86_64__ guard setting
// c-note: inside_main = 0 is dropped (inside_main is a var global
// c-note: already 0; the later inside_main = 1 for the ignored-
// c-note: result call is kept). String literals become const
// c_char arrays (the "z\0""23\0" memcmp expectation spelled
// c_char by char); the (i++, p + 21) comma operand is sequenced
// c-note: inside unsafe. s2/s3/l1 globals are kept as var globals
// c-note: for s3, given its array address in main_test.
extern "C" {
    fn abort() -> void;
    fn stpcpy(d: ptr c_char, s: ptr const c_char) -> ptr c_char;
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
}
const s123: [4]c_char = ['1' as c_char, '2' as c_char, '3' as c_char, 0];
const abcde: [6]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 'd' as c_char, 'e' as c_char, 0];
const vwxyz: [6]c_char = ['v' as c_char, 'w' as c_char, 'x' as c_char, 'y' as c_char, 'z' as c_char, 0];
const empty: [1]c_char = [0];
const a0cde: [6]c_char = ['a' as c_char, 0, 'c' as c_char, 'd' as c_char, 'e' as c_char, 0];
const fghij: [6]c_char = ['f' as c_char, 'g' as c_char, 'h' as c_char, 'i' as c_char, 'j' as c_char, 0];
const a0cfghij: [9]c_char = ['a' as c_char, 0, 'c' as c_char, 'f' as c_char, 'g' as c_char, 'h' as c_char, 'i' as c_char, 'j' as c_char, 0];
const s23: [3]c_char = ['2' as c_char, '3' as c_char, 0];
const exp19: [5]c_char = ['z' as c_char, 0, '2' as c_char, '3' as c_char, 0];
const ABCD: [5]c_char = ['A' as c_char, 'B' as c_char, 'C' as c_char, 'D' as c_char, 0];
const EFG: [4]c_char = ['E' as c_char, 'F' as c_char, 'G' as c_char, 0];
const ABCDEFG: [8]c_char = ['A' as c_char, 'B' as c_char, 'C' as c_char, 'D' as c_char, 'E' as c_char, 'F' as c_char, 'G' as c_char, 0];
const FGH: [4]c_char = ['F' as c_char, 'G' as c_char, 'H' as c_char, 0];
const abcFGH: [7]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 'F' as c_char, 'G' as c_char, 'H' as c_char, 0];
const wxyz: [5]c_char = ['w' as c_char, 'x' as c_char, 'y' as c_char, 'z' as c_char, 0];
var inside_main: i32 = 0;
var p_g: [32]c_char = [0, ..];
var s3_g: ptr c_char = null;
fn main_test() -> void {
    var i: i32 = 8;
    unsafe {
        var bp: ptr c_char = (&p_g[0]) as ptr c_char;
        s3_g = (&FGH[0]) as ptr c_char;
        if (stpcpy(bp, (&abcde[0]) as ptr const c_char) != bp + 5 || memcmp(bp as ptr const void, (&abcde[0]) as ptr const c_char as ptr const void, (6 as usize)) != (0 as c_int)) { abort(); }
        if (stpcpy(bp + 16, (&vwxyz[1]) as ptr const c_char) != bp + 16 + 4 || memcmp((bp + 16) as ptr const void, (&wxyz[0]) as ptr const c_char as ptr const void, (5 as usize)) != (0 as c_int)) { abort(); }
        if (stpcpy(bp + 1, (&empty[0]) as ptr const c_char) != bp + 1 + 0 || memcmp(bp as ptr const void, (&a0cde[0]) as ptr const c_char as ptr const void, (6 as usize)) != (0 as c_int)) { abort(); }
        if (stpcpy(bp + 3, (&fghij[0]) as ptr const c_char) != bp + 3 + 5 || memcmp(bp as ptr const void, (&a0cfghij[0]) as ptr const c_char as ptr const void, (9 as usize)) != (0 as c_int)) { abort(); }
        var dstarg: ptr c_char = bp + 20 + 1;
        i = i + 1;
        if (stpcpy(dstarg, (&s23[0]) as ptr const c_char) != bp + 20 + 1 + 2 || i != 9 || memcmp((bp + 19) as ptr const void, (&exp19[0]) as ptr const c_char as ptr const void, (5 as usize)) != (0 as c_int)) { abort(); }
        if (stpcpy(stpcpy(bp, (&ABCD[0]) as ptr const c_char), (&EFG[0]) as ptr const c_char) != bp + 7 || memcmp(bp as ptr const void, (&ABCDEFG[0]) as ptr const c_char as ptr const void, (8 as usize)) != (0 as c_int)) { abort(); }
        if (stpcpy(bp, (&abcde[0]) as ptr const c_char) != bp + 5 || memcmp(bp as ptr const void, (&abcde[0]) as ptr const c_char as ptr const void, (6 as usize)) != (0 as c_int)) { abort(); }
        inside_main = 1;
        stpcpy(bp + 3, s3_g);
        if (memcmp(bp as ptr const void, (&abcFGH[0]) as ptr const c_char as ptr const void, (6 as usize)) != (0 as c_int)) { abort(); }
    }
}
