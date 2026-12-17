// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strncat.c
// tags: portable c89 needs-libc gcc-ext needs-cpp
// c-note: GCC builtins harness test translated standalone
// c-note: (main_test as a plain fn, no main invented). The
// c-note: __builtin_strncat call becomes the plain extern
// c-note: strncat already used. RESET_DST_WITH is expanded by
// c-note: hand (memset + strcpy before each case); string and
// c-note: expected literals become const c_char arrays (with
// c-note: embedded NULs spelled out); x is a var global and ++d2
// c-note: and ++x are sequenced before the calls, inside unsafe.
extern "C" {
    fn abort() -> void;
    fn strncat(d: ptr c_char, s: ptr const c_char, n: usize) -> ptr c_char;
    fn strcpy(d: ptr c_char, s: ptr const c_char) -> ptr c_char;
    fn memset(d: ptr void, c: c_int, n: usize) -> ptr void;
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
}
const helloworld: [12]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, 0];
const empty: [1]c_char = [0];
const foo_arr: [4]c_char = ['f' as c_char, 'o' as c_char, 'o' as c_char, 0];
const exp_hw: [15]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, 0, 'X' as c_char, 'X' as c_char, 'X' as c_char];
const exp_hwfoo: [18]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, 'f' as c_char, 'o' as c_char, 'o' as c_char, 0, 'X' as c_char, 'X' as c_char, 'X' as c_char];
const exp_hwhw: [26]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, 'h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, 0, 'X' as c_char, 'X' as c_char, 'X' as c_char];
const exp_hww: [21]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, 0, 'X' as c_char, 'X' as c_char, 'X' as c_char];
var x_g: i32 = 123;
fn main_test() -> void {
    var dst: [64]c_char = [0, ..];
    var d2: ptr c_char = null;
    unsafe {
        var s1p: ptr const c_char = (&helloworld[0]) as ptr const c_char;
        var dp: ptr c_char = (&dst[0]) as ptr c_char;
        var ep: ptr const c_char = (&empty[0]) as ptr const c_char;
        memset(dp as ptr void, 'X' as c_int, (64 as usize)); strcpy(dp, s1p);
        if (strncat(dp, ep, (100 as usize)) != dp || memcmp(dp as ptr const void, (&exp_hw[0]) as ptr const c_char as ptr const void, (15 as usize)) != (0 as c_int)) { abort(); }
        memset(dp as ptr void, 'X' as c_int, (64 as usize)); strcpy(dp, s1p);
        if (strncat(dp, ep, (100 as usize)) != dp || memcmp(dp as ptr const void, (&exp_hw[0]) as ptr const c_char as ptr const void, (15 as usize)) != (0 as c_int)) { abort(); }
        memset(dp as ptr void, 'X' as c_int, (64 as usize)); strcpy(dp, s1p); d2 = dp; d2 = d2 + 1;
        if (strncat(d2, ep, (100 as usize)) != dp + 1 || d2 != dp + 1 || memcmp(dp as ptr const void, (&exp_hw[0]) as ptr const c_char as ptr const void, (15 as usize)) != (0 as c_int)) { abort(); }
        memset(dp as ptr void, 'X' as c_int, (64 as usize)); strcpy(dp, s1p); d2 = dp; d2 = d2 + 1;
        if (strncat(d2 + 5, ep, (100 as usize)) != dp + 6 || d2 != dp + 1 || memcmp(dp as ptr const void, (&exp_hw[0]) as ptr const c_char as ptr const void, (15 as usize)) != (0 as c_int)) { abort(); }
        memset(dp as ptr void, 'X' as c_int, (64 as usize)); strcpy(dp, s1p); d2 = dp; d2 = d2 + 1;
        if (strncat(d2 + 5, s1p + 11, (100 as usize)) != dp + 6 || d2 != dp + 1 || memcmp(dp as ptr const void, (&exp_hw[0]) as ptr const c_char as ptr const void, (15 as usize)) != (0 as c_int)) { abort(); }
        memset(dp as ptr void, 'X' as c_int, (64 as usize)); strcpy(dp, s1p); d2 = dp; d2 = d2 + 1;
        if (strncat(d2 + 5, s1p, (0 as usize)) != dp + 6 || d2 != dp + 1 || memcmp(dp as ptr const void, (&exp_hw[0]) as ptr const c_char as ptr const void, (15 as usize)) != (0 as c_int)) { abort(); }
        memset(dp as ptr void, 'X' as c_int, (64 as usize)); strcpy(dp, s1p); d2 = dp; d2 = d2 + 1; x_g = x_g + 1;
        if (strncat(d2 + 5, ep, (x_g as usize)) != dp + 6 || d2 != dp + 1 || x_g != 124 || memcmp(dp as ptr const void, (&exp_hw[0]) as ptr const c_char as ptr const void, (15 as usize)) != (0 as c_int)) { abort(); }
        memset(dp as ptr void, 'X' as c_int, (64 as usize)); strcpy(dp, s1p);
        if (strncat(dp, (&foo_arr[0]) as ptr const c_char, (3 as usize)) != dp || memcmp(dp as ptr const void, (&exp_hwfoo[0]) as ptr const c_char as ptr const void, (18 as usize)) != (0 as c_int)) { abort(); }
        memset(dp as ptr void, 'X' as c_int, (64 as usize)); strcpy(dp, s1p);
        if (strncat(dp, (&foo_arr[0]) as ptr const c_char, (100 as usize)) != dp || memcmp(dp as ptr const void, (&exp_hwfoo[0]) as ptr const c_char as ptr const void, (18 as usize)) != (0 as c_int)) { abort(); }
        memset(dp as ptr void, 'X' as c_int, (64 as usize)); strcpy(dp, s1p);
        if (strncat(dp, s1p, (100 as usize)) != dp || memcmp(dp as ptr const void, (&exp_hwhw[0]) as ptr const c_char as ptr const void, (26 as usize)) != (0 as c_int)) { abort(); }
        memset(dp as ptr void, 'X' as c_int, (64 as usize)); strcpy(dp, s1p); d2 = dp; d2 = d2 + 1;
        if (strncat(d2, s1p, (100 as usize)) != dp + 1 || d2 != dp + 1 || memcmp(dp as ptr const void, (&exp_hwhw[0]) as ptr const c_char as ptr const void, (26 as usize)) != (0 as c_int)) { abort(); }
        memset(dp as ptr void, 'X' as c_int, (64 as usize)); strcpy(dp, s1p); d2 = dp; d2 = d2 + 1;
        if (strncat(d2 + 5, s1p, (100 as usize)) != dp + 6 || d2 != dp + 1 || memcmp(dp as ptr const void, (&exp_hwhw[0]) as ptr const c_char as ptr const void, (26 as usize)) != (0 as c_int)) { abort(); }
        memset(dp as ptr void, 'X' as c_int, (64 as usize)); strcpy(dp, s1p); d2 = dp; d2 = d2 + 1;
        if (strncat(d2 + 5, s1p + 5, (100 as usize)) != dp + 6 || d2 != dp + 1 || memcmp(dp as ptr const void, (&exp_hww[0]) as ptr const c_char as ptr const void, (21 as usize)) != (0 as c_int)) { abort(); }
        memset(dp as ptr void, 'X' as c_int, (64 as usize)); strcpy(dp, s1p);
        if (strncat(dp, ep, (100 as usize)) != dp || memcmp(dp as ptr const void, (&exp_hw[0]) as ptr const c_char as ptr const void, (15 as usize)) != (0 as c_int)) { abort(); }
    }
}
