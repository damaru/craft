// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/string-opt-5.c
// tags: portable c89 needs-libc
// c-note: every side-effecting argument (x++, ++x, x--, x += 4,
// c-note: y++, ++y and comma expressions) is sequenced into
// c-note: statements before the call, as in C. bar/foo become
// c-note: const c_char arrays taken as pointers in main; the
// c-note: globals x/y/buf are var globals accessed inside unsafe.
// c-note: sizeof dst/buf fold to 64. String and expected memcmp
// c-note: literals (with embedded NULs) become const c_char arrays.
extern "C" {
    fn abort() -> void;
    fn strlen(s: ptr const c_char) -> usize;
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
    fn strchr(s: ptr const c_char, c: c_int) -> ptr c_char;
    fn strrchr(s: ptr const c_char, c: c_int) -> ptr c_char;
    fn strncpy(d: ptr c_char, s: ptr const c_char, n: usize) -> ptr c_char;
    fn memset(d: ptr void, c: c_int, n: usize) -> ptr void;
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
}
const bar_arr: [9]c_char = ['h' as c_char, 'i' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, 0];
const foo_arr: [12]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, 0];
const lo_world: [9]c_char = ['l' as c_char, 'o' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, 0];
const ello_world: [11]c_char = ['e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, 0];
const ello_sp: [6]c_char = ['e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, ' ' as c_char, 0];
const foo_short: [4]c_char = ['f' as c_char, 'o' as c_char, 'o' as c_char, 0];
const hello_arr: [6]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, 0];
const exp_oo: [12]c_char = [' ' as c_char, 'o' as c_char, 'o' as c_char, 0, 0, 0, 0, 0, 0, 0, 0, ' ' as c_char];
const exp_hello: [9]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, 0, 0, 0, ' ' as c_char];
const exp_bang: [3]c_char = ['!' as c_char, '!' as c_char, '!' as c_char];
const exp_bangdash: [11]c_char = ['!' as c_char, '!' as c_char, '!' as c_char, '-' as c_char, '-' as c_char, '-' as c_char, '-' as c_char, '-' as c_char, '-' as c_char, '-' as c_char, '-' as c_char];
const exp_dash0: [7]c_char = ['-' as c_char, '-' as c_char, '-' as c_char, 0, 0, 0, 0];
const exp_minus0: [11]c_char = ['-' as c_char, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0];
var x_g: i32 = 6;
var y_g: i32 = 1;
var buf_g: [64]c_char = [0, ..];
fn main() -> i32 {
    var dst: [64]c_char = [0, ..];
    unsafe {
        var bp: ptr c_char = (&bar_arr[0]) as ptr c_char;
        var fp: ptr const c_char = (&foo_arr[0]) as ptr const c_char;
        var fpc: ptr c_char = fp as ptr c_char;
        var dp: ptr c_char = (&dst[0]) as ptr c_char;
        var bufp: ptr c_char = (&buf_g[0]) as ptr c_char;
        var xv: i32 = 0;
        var yv: i32 = 0;
        if (strlen(bp) != (8 as usize)) { abort(); }
        x_g = x_g + 1;
        if (strlen(bp + ((x_g & 2) as usize)) != (6 as usize)) { abort(); }
        if (x_g != 7) { abort(); }
        x_g = x_g + 1;
        if (strlen(fp + 6) != (5 as usize)) { abort(); }
        if (x_g != 8) { abort(); }
        x_g = x_g + 1;
        if (strlen(fp + ((x_g & 1) as usize)) != (10 as usize)) { abort(); }
        if (x_g != 9) { abort(); }
        x_g = x_g - 6;
        if (strcmp(fp + (x_g as usize), (&lo_world[0]) as ptr const c_char) != (0 as c_int)) { abort(); }
        if (x_g != 3) { abort(); }
        if (strcmp(fp, bp) >= (0 as c_int)) { abort(); }
        xv = x_g; x_g = x_g + 1;
        if (strcmp(fp, bp + ((xv & 1) as usize)) >= (0 as c_int)) { abort(); }
        if (x_g != 4) { abort(); }
        xv = x_g; x_g = x_g + 1;
        if (strchr(fp + ((xv & 7) as usize), 'l' as c_int) != fpc + 9) { abort(); }
        if (x_g != 5) { abort(); }
        if (strchr(bp, 'o' as c_int) != bp + 4) { abort(); }
        if (strchr(bp, (0 as c_int)) != bp + 8) { abort(); }
        if (strrchr(bp, 'x' as c_int) != null) { abort(); }
        if (strrchr(bp, 'o' as c_int) != bp + 4) { abort(); }
        xv = x_g; x_g = x_g + 1; y_g = y_g - 1; yv = y_g;
        if (strcmp(fp + ((xv & 1) as usize), ((&ello_world[0]) as ptr const c_char) + ((yv & 1) as usize)) != (0 as c_int)) { abort(); }
        if (x_g != 6 || y_g != 0) { abort(); }
        dp[5] = ' ' as c_char;
        dp[6] = 0 as c_char;
        x_g = 5;
        y_g = 1;
        xv = x_g; x_g = x_g + 1;
        if (strncpy(dp + 1, fp + ((xv & 3) as usize), (4 as usize)) != dp + 1 || x_g != 6 || strcmp(dp + 1, (&ello_sp[0]) as ptr const c_char) != (0 as c_int)) { abort(); }
        memset(dp as ptr void, ' ' as c_int, (64 as usize));
        x_g = x_g + 1; yv = y_g; y_g = y_g + 1;
        if (strncpy(dp + ((x_g & 1) as usize), ((&foo_short[0]) as ptr const c_char) + ((yv & 3) as usize), (10 as usize)) != dp + 1 || x_g != 7 || y_g != 2 || memcmp(dp as ptr const void, (&exp_oo[0]) as ptr const c_char as ptr const void, (12 as usize)) != (0 as c_int)) { abort(); }
        memset(dp as ptr void, ' ' as c_int, (64 as usize));
        if (strncpy(dp, (&hello_arr[0]) as ptr const c_char, (8 as usize)) != dp || memcmp(dp as ptr const void, (&exp_hello[0]) as ptr const c_char as ptr const void, (9 as usize)) != (0 as c_int)) { abort(); }
        x_g = 33;
        memset(bufp as ptr void, ' ' as c_int, (64 as usize));
        xv = x_g; x_g = x_g + 1; y_g = y_g + 1;
        if (memset(bufp as ptr void, xv as c_int, (y_g as usize)) != bufp as ptr void || x_g != 34 || y_g != 3 || memcmp(bufp as ptr const void, (&exp_bang[0]) as ptr const c_char as ptr const void, (3 as usize)) != (0 as c_int)) { abort(); }
        yv = y_g; y_g = y_g + 1;
        if (memset((bufp + (yv as usize)) as ptr void, '-' as c_int, (8 as usize)) != (bufp + 3) as ptr void || y_g != 4 || memcmp(bufp as ptr const void, (&exp_bangdash[0]) as ptr const c_char as ptr const void, (11 as usize)) != (0 as c_int)) { abort(); }
        x_g = 10;
        x_g = x_g + 1; yv = y_g; y_g = y_g + 1;
        if (memset((bufp + (x_g as usize)) as ptr void, (0 as c_int), (yv as usize)) != (bufp + 11) as ptr void || x_g != 11 || y_g != 5 || memcmp((bufp + 8) as ptr const void, (&exp_dash0[0]) as ptr const c_char as ptr const void, (7 as usize)) != (0 as c_int)) { abort(); }
        x_g = x_g + 4;
        if (memset((bufp + (x_g as usize)) as ptr void, (0 as c_int), (6 as usize)) != (bufp + 15) as ptr void || x_g != 15 || memcmp((bufp + 10) as ptr const void, (&exp_minus0[0]) as ptr const c_char as ptr const void, (11 as usize)) != (0 as c_int)) { abort(); }
    }
    return 0;
}
