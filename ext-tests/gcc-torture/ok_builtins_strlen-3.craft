// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strlen-3.c
// tags: portable c99 needs-libc needs-cpp
// c-note: builtins harness test translated standalone (main_test as a plain
// c-note: fn, no main invented). The const char arrays keep their values as
// c-note: c_char arrays (larger zero-padded to 20); inside_main/x/l1 are
// c-note: var globals accessed inside unsafe. x++ arguments are sequenced
// c-note: explicitly. The __OPTIMIZE__ block is kept unconditionally.

extern "C" {
    fn abort() -> void;
    fn strlen(s: ptr const c_char) -> usize;
}
const barA: [14]c_char = ['H' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, ',' as c_char, ' ' as c_char, 'W' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, '!' as c_char, 0];
const bazA: [14]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, ',' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, '?' as c_char, 0];
const helloA: [14]c_char = ['H' as c_char, 'E' as c_char, 'L' as c_char, 'L' as c_char, 'O' as c_char, ',' as c_char, ' ' as c_char, 'W' as c_char, 'O' as c_char, 'R' as c_char, 'L' as c_char, 'D' as c_char, '!' as c_char, 0];
const helloL: [14]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, ',' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, '!' as c_char, 0];
const larger: [20]c_char = ['s' as c_char, 'h' as c_char, 'o' as c_char, 'r' as c_char, 't' as c_char, ' ' as c_char, 's' as c_char, 't' as c_char, 'r' as c_char, 'i' as c_char, 'n' as c_char, 'g' as c_char, 0, ..];
var inside_main: i32 = 0;
var l1: i32 = 1;
var x: i32 = 6;
fn main_test() -> void {
    unsafe {
        var arg: ptr const c_char = null;
        var xi: i32 = 0;
        var off: usize = 0 as usize;
        inside_main = 1;
        if (strlen((&barA[0]) as ptr const c_char) != (13 as usize)) {
            abort();
        }
        arg = (&barA[0]) as ptr const c_char + 3;
        if (strlen(arg) != (10 as usize)) {
            abort();
        }
        if (strlen((&barA[6]) as ptr const c_char) != (7 as usize)) {
            abort();
        }
        xi = x;
        x = x + 1;
        off = (xi & 7) as usize;
        arg = (&barA[0]) as ptr const c_char + off;
        if (strlen(arg) != (7 as usize)) {
            abort();
        }
        if (x != 7) {
            abort();
        }
        arg = (&barA[0]) as ptr const c_char;
        var li: i32 = 0;
        while li < 4 {
            if (li == l1 - 1) {
                arg = (&helloA[0]) as ptr const c_char;
            } else if (li == l1) {
                arg = (&barA[0]) as ptr const c_char;
            } else if (li == l1 + 1) {
                arg = (&helloL[0]) as ptr const c_char;
            } else {
                arg = (&bazA[0]) as ptr const c_char;
            }
            li += 1;
        }
        if (strlen(arg) != (13 as usize)) {
            abort();
        }
        if (strlen((&larger[0]) as ptr const c_char) != (12 as usize)) {
            abort();
        }
        if (strlen((&larger[10]) as ptr const c_char) != (2 as usize)) {
            abort();
        }
        inside_main = 0;
        xi = x;
        x = x + 1;
        off = (xi & 7) as usize;
        arg = (&larger[0]) as ptr const c_char + off;
        if (strlen(arg) != (5 as usize)) {
            abort();
        }
        if (x != 8) {
            abort();
        }
        inside_main = 1;
    }
}
