// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strncpy.c
// tags: portable c89 needs-libc gcc-ext needs-cpp
// c-note: GCC builtins harness test translated standalone
// c-note: (main_test as a plain fn, no main invented). The
// c-note: __builtin_strncpy call becomes the plain extern
// c-note: strncpy already used. RESET_DST is expanded by hand
// c-note: (memset dst to X over sizeof dst = 64). String and
// c-note: expected literals become const c_char arrays (embedded
// c-note: NULs spelled out); i is a var global and ++dst2/++src2
// c-note: and the i++ ternary operand are sequenced before the
// c-note: calls, inside unsafe.
extern "C" {
    fn abort() -> void;
    fn strncpy(d: ptr c_char, s: ptr const c_char, n: usize) -> ptr c_char;
    fn memset(d: ptr void, c: c_int, n: usize) -> ptr void;
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
}
const helloworld: [12]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, 0];
const xfoo: [5]c_char = ['x' as c_char, 'f' as c_char, 'o' as c_char, 'o' as c_char, 0];
const bar_arr: [4]c_char = ['b' as c_char, 'a' as c_char, 'r' as c_char, 0];
const exp_hellXXX: [8]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'X' as c_char, 'X' as c_char, 'X' as c_char, 0];
const exp_worXXX: [7]c_char = [' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'X' as c_char, 'X' as c_char, 'X' as c_char];
const exp_XXX: [3]c_char = ['X' as c_char, 'X' as c_char, 'X' as c_char];
const exp_hw: [15]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, 0, 'X' as c_char, 'X' as c_char, 'X' as c_char];
const exp_bar: [7]c_char = ['b' as c_char, 'a' as c_char, 'r' as c_char, 0, 'X' as c_char, 'X' as c_char, 'X' as c_char];
var i_g: i32 = 0;
fn main_test() -> void {
    var dst: [64]c_char = [0, ..];
    var dst2: ptr c_char = null;
    var src2: ptr const c_char = null;
    unsafe {
        var srcp: ptr const c_char = (&helloworld[0]) as ptr const c_char;
        var dp: ptr c_char = (&dst[0]) as ptr c_char;
        memset(dp as ptr void, 'X' as c_int, (64 as usize));
        if (strncpy(dp, srcp, (4 as usize)) != dp || memcmp(dp as ptr const void, (&exp_hellXXX[0]) as ptr const c_char as ptr const void, (7 as usize)) != (0 as c_int)) { abort(); }
        memset(dp as ptr void, 'X' as c_int, (64 as usize));
        if (strncpy(dp + 16, srcp, (4 as usize)) != dp + 16 || memcmp((dp + 16) as ptr const void, (&exp_hellXXX[0]) as ptr const c_char as ptr const void, (7 as usize)) != (0 as c_int)) { abort(); }
        memset(dp as ptr void, 'X' as c_int, (64 as usize));
        if (strncpy(dp + 32, srcp + 5, (4 as usize)) != dp + 32 || memcmp((dp + 32) as ptr const void, (&exp_worXXX[0]) as ptr const c_char as ptr const void, (7 as usize)) != (0 as c_int)) { abort(); }
        memset(dp as ptr void, 'X' as c_int, (64 as usize));
        dst2 = dp; dst2 = dst2 + 1;
        if (strncpy(dst2, srcp + 5, (4 as usize)) != dp + 1 || memcmp(dst2 as ptr const void, (&exp_worXXX[0]) as ptr const c_char as ptr const void, (7 as usize)) != (0 as c_int) || dst2 != dp + 1) { abort(); }
        memset(dp as ptr void, 'X' as c_int, (64 as usize));
        if (strncpy(dp, srcp, (0 as usize)) != dp || memcmp(dp as ptr const void, (&exp_XXX[0]) as ptr const c_char as ptr const void, (3 as usize)) != (0 as c_int)) { abort(); }
        memset(dp as ptr void, 'X' as c_int, (64 as usize));
        dst2 = dp; src2 = srcp; dst2 = dst2 + 1; src2 = src2 + 1;
        if (strncpy(dst2, src2, (0 as usize)) != dp + 1 || memcmp(dst2 as ptr const void, (&exp_XXX[0]) as ptr const c_char as ptr const void, (3 as usize)) != (0 as c_int) || dst2 != dp + 1 || src2 != srcp + 1) { abort(); }
        memset(dp as ptr void, 'X' as c_int, (64 as usize));
        dst2 = dp; src2 = srcp; dst2 = dst2 + 1; src2 = src2 + 1;
        if (strncpy(dst2 + 5, src2 + 5, (0 as usize)) != dp + 6 || memcmp((dst2 + 5) as ptr const void, (&exp_XXX[0]) as ptr const c_char as ptr const void, (3 as usize)) != (0 as c_int) || dst2 != dp + 1 || src2 != srcp + 1) { abort(); }
        memset(dp as ptr void, 'X' as c_int, (64 as usize));
        if (strncpy(dp, srcp, (12 as usize)) != dp || memcmp(dp as ptr const void, (&exp_hw[0]) as ptr const c_char as ptr const void, (15 as usize)) != (0 as c_int)) { abort(); }
        memset(dp as ptr void, 'X' as c_int, (64 as usize));
        if (strncpy(dp, srcp, (4 as usize)) != dp || memcmp(dp as ptr const void, (&exp_hellXXX[0]) as ptr const c_char as ptr const void, (7 as usize)) != (0 as c_int)) { abort(); }
        memset(dp as ptr void, 'X' as c_int, (64 as usize));
        var iv: i32 = i_g;
        i_g = i_g + 1;
        var tsrc: ptr const c_char = (&bar_arr[0]) as ptr const c_char;
        if (iv != 0) {
            tsrc = ((&xfoo[0]) as ptr const c_char) + 1;
        }
        if (strncpy(dp, tsrc, (4 as usize)) != dp || memcmp(dp as ptr const void, (&exp_bar[0]) as ptr const c_char as ptr const void, (7 as usize)) != (0 as c_int) || i_g != 1) { abort(); }
    }
}
