// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strncmp.c
// tags: portable c89 needs-libc gcc-ext
// c-note: GCC builtins harness test translated standalone
// c-note: (main_test as a plain fn, no main invented). The
// c-note: __builtin_strncmp call becomes the plain extern
// c-note: strncmp already used. String literals become const
// c_char arrays; ++s2/++s3 side effects and 10+s1 commuted
// c-note: pointer addition are sequenced inside unsafe.
extern "C" {
    fn abort() -> void;
    fn strncmp(a: ptr const c_char, b: ptr const c_char, n: usize) -> c_int;
}
const helloworld: [12]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, 0];
const hello: [6]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, 0];
const aaaaa: [6]c_char = ['a' as c_char, 'a' as c_char, 'a' as c_char, 'a' as c_char, 'a' as c_char, 0];
const a_one: [2]c_char = ['a' as c_char, 0];
const d_arr: [2]c_char = ['d' as c_char, 0];
const empty: [1]c_char = [0];
const ozz: [4]c_char = ['o' as c_char, 'z' as c_char, 'z' as c_char, 0];
const rzz: [4]c_char = ['r' as c_char, 'z' as c_char, 'z' as c_char, 0];
fn main_test() -> void {
    var s2: ptr const c_char = null;
    var s3: ptr const c_char = null;
    unsafe {
        var s1p: ptr const c_char = (&helloworld[0]) as ptr const c_char;
        var hp: ptr const c_char = (&hello[0]) as ptr const c_char;
        var ap: ptr const c_char = (&aaaaa[0]) as ptr const c_char;
        var dp: ptr const c_char = (&d_arr[0]) as ptr const c_char;
        var ep: ptr const c_char = (&empty[0]) as ptr const c_char;
        if (strncmp(s1p, (&helloworld[0]) as ptr const c_char, (12 as usize)) != (0 as c_int)) { abort(); }
        if (strncmp((&helloworld[0]) as ptr const c_char, s1p, (12 as usize)) != (0 as c_int)) { abort(); }
        if (strncmp(hp, hp, (6 as usize)) != (0 as c_int)) { abort(); }
        if (strncmp(hp, hp, (2 as usize)) != (0 as c_int)) { abort(); }
        if (strncmp(hp, hp, (100 as usize)) != (0 as c_int)) { abort(); }
        if (strncmp(s1p + 10, dp, (100 as usize)) != (0 as c_int)) { abort(); }
        if (strncmp(s1p + 10, dp, (100 as usize)) != (0 as c_int)) { abort(); }
        if (strncmp(dp, s1p + 10, (1 as usize)) != (0 as c_int)) { abort(); }
        if (strncmp(dp, s1p + 10, (1 as usize)) != (0 as c_int)) { abort(); }
        if (strncmp(hp, ap, (100 as usize)) <= (0 as c_int)) { abort(); }
        if (strncmp(ap, hp, (100 as usize)) >= (0 as c_int)) { abort(); }
        if (strncmp(hp, ap, (1 as usize)) <= (0 as c_int)) { abort(); }
        if (strncmp(ap, hp, (1 as usize)) >= (0 as c_int)) { abort(); }
        s2 = s1p; s3 = s1p + 4; s2 = s2 + 1; s3 = s3 + 1;
        if (strncmp(s2, s3, (0 as usize)) != (0 as c_int) || s2 != s1p + 1 || s3 != s1p + 5) { abort(); }
        s2 = s1p; s2 = s2 + 1;
        if (strncmp(s2, ep, (1 as usize)) <= (0 as c_int) || s2 != s1p + 1) { abort(); }
        s2 = s2 + 1;
        if (strncmp(ep, s2, (1 as usize)) >= (0 as c_int) || s2 != s1p + 2) { abort(); }
        s2 = s2 + 1;
        if (strncmp(s2, ep, (100 as usize)) <= (0 as c_int) || s2 != s1p + 3) { abort(); }
        s2 = s2 + 1;
        if (strncmp(ep, s2, (100 as usize)) >= (0 as c_int) || s2 != s1p + 4) { abort(); }
        s2 = s2 + 1;
        if (strncmp(s2 + 6, ep, (100 as usize)) != (0 as c_int) || s2 != s1p + 5) { abort(); }
        s2 = s2 + 1;
        if (strncmp(ep, s2 + 5, (100 as usize)) != (0 as c_int) || s2 != s1p + 6) { abort(); }
        s2 = s2 + 1;
        if (strncmp((&ozz[0]) as ptr const c_char, s2, (1 as usize)) != (0 as c_int) || s2 != s1p + 7) { abort(); }
        s2 = s2 + 1;
        if (strncmp(s2, (&rzz[0]) as ptr const c_char, (1 as usize)) != (0 as c_int) || s2 != s1p + 8) { abort(); }
        s2 = s1p; s3 = s1p + 4; s2 = s2 + 1; s3 = s3 + 1;
        if (strncmp(s2, s3 + 2, (1 as usize)) >= (0 as c_int) || s2 != s1p + 1 || s3 != s1p + 5) { abort(); }
        if (strncmp(hp, (&a_one[0]) as ptr const c_char, (100 as usize)) <= (0 as c_int)) { abort(); }
    }
}
