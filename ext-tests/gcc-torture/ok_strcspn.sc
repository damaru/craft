// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strcspn.c
// tags: portable c89 needs-libc gcc-ext
// c-note: GCC builtins harness test translated standalone
// c-note: (main_test as a plain fn, no main invented). The
// c-note: __builtin_strcspn call becomes the plain extern
// c-note: strcspn already used. String literals become const
// c_char arrays; ++d2 side effects are sequenced before the
// c-note: calls, with pointer arithmetic inside unsafe.
extern "C" {
    fn abort() -> void;
    fn strcspn(s1: ptr const c_char, s2: ptr const c_char) -> usize;
    fn strcpy(d: ptr c_char, s: ptr const c_char) -> ptr c_char;
}
const helloworld: [12]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, 0];
const hello: [6]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, 0];
const z_arr: [2]c_char = ['z' as c_char, 0];
const empty: [1]c_char = [0];
fn main_test() -> void {
    var dst: [64]c_char = [0, ..];
    var d2: ptr c_char = null;
    unsafe {
        var s1p: ptr const c_char = (&helloworld[0]) as ptr const c_char;
        var dp: ptr c_char = (&dst[0]) as ptr c_char;
        var ep: ptr const c_char = (&empty[0]) as ptr const c_char;
        if (strcspn(s1p, (&hello[0]) as ptr const c_char) != (0 as usize)) { abort(); }
        if (strcspn(s1p, (&z_arr[0]) as ptr const c_char) != (11 as usize)) { abort(); }
        if (strcspn(s1p + 4, (&z_arr[0]) as ptr const c_char) != (7 as usize)) { abort(); }
        if (strcspn(s1p, (&helloworld[0]) as ptr const c_char) != (0 as usize)) { abort(); }
        if (strcspn(s1p, ep) != (11 as usize)) { abort(); }
        strcpy(dp, s1p);
        if (strcspn(dp, ep) != (11 as usize)) { abort(); }
        strcpy(dp, s1p); d2 = dp; d2 = d2 + 1;
        if (strcspn(d2, ep) != (10 as usize) || d2 != dp + 1) { abort(); }
        strcpy(dp, s1p); d2 = dp; d2 = d2 + 1;
        if (strcspn(d2 + 5, ep) != (5 as usize) || d2 != dp + 1) { abort(); }
        if (strcspn(ep, s1p) != (0 as usize)) { abort(); }
        strcpy(dp, s1p);
        if (strcspn(ep, dp) != (0 as usize)) { abort(); }
        strcpy(dp, s1p); d2 = dp; d2 = d2 + 1;
        if (strcspn(ep, d2) != (0 as usize) || d2 != dp + 1) { abort(); }
        strcpy(dp, s1p); d2 = dp; d2 = d2 + 1;
        if (strcspn(ep, d2 + 5) != (0 as usize) || d2 != dp + 1) { abort(); }
        if (strcspn(s1p, (&z_arr[0]) as ptr const c_char) != (11 as usize)) { abort(); }
    }
}
