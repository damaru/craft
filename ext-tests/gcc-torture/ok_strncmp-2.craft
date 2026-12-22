// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strncmp-2.c
// tags: portable c89 needs-libc gcc-ext needs-cpp
// c-note: GCC builtins harness test translated standalone
// c-note: (main_test as a plain fn, no main invented). The
// c-note: __OPTIMIZE__/x86 guard around the body is resolved by
// c-note: keeping the body (the -O0 case the comment describes).
// c-note: String literals become const c_char arrays. Every
// c-note: ++s2 and ++n side effect is sequenced (s2 = s2 + 1,
// c-note: n = n + 1) before the strncmp call, and s1 + (x & 3) is
// c-note: pointer arithmetic inside the unsafe block.
extern "C" {
    fn abort() -> void;
    fn strncmp(a: ptr const c_char, b: ptr const c_char, n: usize) -> c_int;
}
const helloworld: [12]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, 0];
const ello: [5]c_char = ['e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, 0];
const zllo: [5]c_char = ['z' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, 0];
const allo: [5]c_char = ['a' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, 0];
fn main_test() -> void {
    var s2: ptr const c_char = null;
    var n: i32 = 6;
    var x: i32 = 0;
    unsafe {
        var s1p: ptr const c_char = (&helloworld[0]) as ptr const c_char;
        s2 = s1p; s2 = s2 + 1;
        if (strncmp(s2, (&ello[0]) as ptr const c_char, (3 as usize)) != (0 as c_int) || s2 != s1p + 1) { abort(); }
        s2 = s1p; s2 = s2 + 1;
        if (strncmp((&ello[0]) as ptr const c_char, s2, (3 as usize)) != (0 as c_int) || s2 != s1p + 1) { abort(); }
        s2 = s1p; s2 = s2 + 1;
        if (strncmp(s2, (&ello[0]) as ptr const c_char, (4 as usize)) != (0 as c_int) || s2 != s1p + 1) { abort(); }
        s2 = s1p; s2 = s2 + 1;
        if (strncmp((&ello[0]) as ptr const c_char, s2, (4 as usize)) != (0 as c_int) || s2 != s1p + 1) { abort(); }
        s2 = s1p; s2 = s2 + 1;
        if (strncmp(s2, (&ello[0]) as ptr const c_char, (5 as usize)) <= (0 as c_int) || s2 != s1p + 1) { abort(); }
        s2 = s1p; s2 = s2 + 1;
        if (strncmp((&ello[0]) as ptr const c_char, s2, (5 as usize)) >= (0 as c_int) || s2 != s1p + 1) { abort(); }
        s2 = s1p; s2 = s2 + 1;
        if (strncmp(s2, (&ello[0]) as ptr const c_char, (6 as usize)) <= (0 as c_int) || s2 != s1p + 1) { abort(); }
        s2 = s1p; s2 = s2 + 1;
        if (strncmp((&ello[0]) as ptr const c_char, s2, (6 as usize)) >= (0 as c_int) || s2 != s1p + 1) { abort(); }
        s2 = s1p; s2 = s2 + 1;
        if (strncmp(s2, (&zllo[0]) as ptr const c_char, (3 as usize)) >= (0 as c_int) || s2 != s1p + 1) { abort(); }
        s2 = s1p; s2 = s2 + 1;
        if (strncmp((&zllo[0]) as ptr const c_char, s2, (3 as usize)) <= (0 as c_int) || s2 != s1p + 1) { abort(); }
        s2 = s1p; s2 = s2 + 1;
        if (strncmp(s2, (&zllo[0]) as ptr const c_char, (4 as usize)) >= (0 as c_int) || s2 != s1p + 1) { abort(); }
        s2 = s1p; s2 = s2 + 1;
        if (strncmp((&zllo[0]) as ptr const c_char, s2, (4 as usize)) <= (0 as c_int) || s2 != s1p + 1) { abort(); }
        s2 = s1p; s2 = s2 + 1;
        if (strncmp(s2, (&zllo[0]) as ptr const c_char, (5 as usize)) >= (0 as c_int) || s2 != s1p + 1) { abort(); }
        s2 = s1p; s2 = s2 + 1;
        if (strncmp((&zllo[0]) as ptr const c_char, s2, (5 as usize)) <= (0 as c_int) || s2 != s1p + 1) { abort(); }
        s2 = s1p; s2 = s2 + 1;
        if (strncmp(s2, (&zllo[0]) as ptr const c_char, (6 as usize)) >= (0 as c_int) || s2 != s1p + 1) { abort(); }
        s2 = s1p; s2 = s2 + 1;
        if (strncmp((&zllo[0]) as ptr const c_char, s2, (6 as usize)) <= (0 as c_int) || s2 != s1p + 1) { abort(); }
        s2 = s1p; s2 = s2 + 1;
        if (strncmp(s2, (&allo[0]) as ptr const c_char, (3 as usize)) <= (0 as c_int) || s2 != s1p + 1) { abort(); }
        s2 = s1p; s2 = s2 + 1;
        if (strncmp((&allo[0]) as ptr const c_char, s2, (3 as usize)) >= (0 as c_int) || s2 != s1p + 1) { abort(); }
        s2 = s1p; s2 = s2 + 1;
        if (strncmp(s2, (&allo[0]) as ptr const c_char, (4 as usize)) <= (0 as c_int) || s2 != s1p + 1) { abort(); }
        s2 = s1p; s2 = s2 + 1;
        if (strncmp((&allo[0]) as ptr const c_char, s2, (4 as usize)) >= (0 as c_int) || s2 != s1p + 1) { abort(); }
        s2 = s1p; s2 = s2 + 1;
        if (strncmp(s2, (&allo[0]) as ptr const c_char, (5 as usize)) <= (0 as c_int) || s2 != s1p + 1) { abort(); }
        s2 = s1p; s2 = s2 + 1;
        if (strncmp((&allo[0]) as ptr const c_char, s2, (5 as usize)) >= (0 as c_int) || s2 != s1p + 1) { abort(); }
        s2 = s1p; s2 = s2 + 1;
        if (strncmp(s2, (&allo[0]) as ptr const c_char, (6 as usize)) <= (0 as c_int) || s2 != s1p + 1) { abort(); }
        s2 = s1p; s2 = s2 + 1;
        if (strncmp((&allo[0]) as ptr const c_char, s2, (6 as usize)) >= (0 as c_int) || s2 != s1p + 1) { abort(); }
        s2 = s1p; n = 2; x = 1; s2 = s2 + 1; n = n + 1;
        if (strncmp(s2, s1p + ((x & 3) as usize), (n as usize)) != (0 as c_int) || s2 != s1p + 1 || n != 3) { abort(); }
        s2 = s1p; n = 2; x = 1; s2 = s2 + 1; n = n + 1;
        if (strncmp(s1p + ((x & 3) as usize), s2, (n as usize)) != (0 as c_int) || s2 != s1p + 1 || n != 3) { abort(); }
        s2 = s1p; n = 3; x = 1; s2 = s2 + 1; n = n + 1;
        if (strncmp(s2, s1p + ((x & 3) as usize), (n as usize)) != (0 as c_int) || s2 != s1p + 1 || n != 4) { abort(); }
        s2 = s1p; n = 3; x = 1; s2 = s2 + 1; n = n + 1;
        if (strncmp(s1p + ((x & 3) as usize), s2, (n as usize)) != (0 as c_int) || s2 != s1p + 1 || n != 4) { abort(); }
        s2 = s1p; n = 4; x = 1; s2 = s2 + 1; n = n + 1;
        if (strncmp(s2, s1p + ((x & 3) as usize), (n as usize)) != (0 as c_int) || s2 != s1p + 1 || n != 5) { abort(); }
        s2 = s1p; n = 4; x = 1; s2 = s2 + 1; n = n + 1;
        if (strncmp(s1p + ((x & 3) as usize), s2, (n as usize)) != (0 as c_int) || s2 != s1p + 1 || n != 5) { abort(); }
        s2 = s1p; n = 5; x = 1; s2 = s2 + 1; n = n + 1;
        if (strncmp(s2, s1p + ((x & 3) as usize), (n as usize)) != (0 as c_int) || s2 != s1p + 1 || n != 6) { abort(); }
        s2 = s1p; n = 5; x = 1; s2 = s2 + 1; n = n + 1;
        if (strncmp(s1p + ((x & 3) as usize), s2, (n as usize)) != (0 as c_int) || s2 != s1p + 1 || n != 6) { abort(); }
        s2 = s1p; n = 2; s2 = s2 + 1; n = n + 1;
        if (strncmp(s2, (&zllo[0]) as ptr const c_char, (n as usize)) >= (0 as c_int) || s2 != s1p + 1 || n != 3) { abort(); }
        s2 = s1p; n = 2; s2 = s2 + 1; n = n + 1;
        if (strncmp((&zllo[0]) as ptr const c_char, s2, (n as usize)) <= (0 as c_int) || s2 != s1p + 1 || n != 3) { abort(); }
        s2 = s1p; n = 3; s2 = s2 + 1; n = n + 1;
        if (strncmp(s2, (&zllo[0]) as ptr const c_char, (n as usize)) >= (0 as c_int) || s2 != s1p + 1 || n != 4) { abort(); }
        s2 = s1p; n = 3; s2 = s2 + 1; n = n + 1;
        if (strncmp((&zllo[0]) as ptr const c_char, s2, (n as usize)) <= (0 as c_int) || s2 != s1p + 1 || n != 4) { abort(); }
        s2 = s1p; n = 4; s2 = s2 + 1; n = n + 1;
        if (strncmp(s2, (&zllo[0]) as ptr const c_char, (n as usize)) >= (0 as c_int) || s2 != s1p + 1 || n != 5) { abort(); }
        s2 = s1p; n = 4; s2 = s2 + 1; n = n + 1;
        if (strncmp((&zllo[0]) as ptr const c_char, s2, (n as usize)) <= (0 as c_int) || s2 != s1p + 1 || n != 5) { abort(); }
        s2 = s1p; n = 5; s2 = s2 + 1; n = n + 1;
        if (strncmp(s2, (&zllo[0]) as ptr const c_char, (n as usize)) >= (0 as c_int) || s2 != s1p + 1 || n != 6) { abort(); }
        s2 = s1p; n = 5; s2 = s2 + 1; n = n + 1;
        if (strncmp((&zllo[0]) as ptr const c_char, s2, (n as usize)) <= (0 as c_int) || s2 != s1p + 1 || n != 6) { abort(); }
        s2 = s1p; n = 2; s2 = s2 + 1; n = n + 1;
        if (strncmp(s2, (&allo[0]) as ptr const c_char, (n as usize)) <= (0 as c_int) || s2 != s1p + 1 || n != 3) { abort(); }
        s2 = s1p; n = 2; s2 = s2 + 1; n = n + 1;
        if (strncmp((&allo[0]) as ptr const c_char, s2, (n as usize)) >= (0 as c_int) || s2 != s1p + 1 || n != 3) { abort(); }
        s2 = s1p; n = 3; s2 = s2 + 1; n = n + 1;
        if (strncmp(s2, (&allo[0]) as ptr const c_char, (n as usize)) <= (0 as c_int) || s2 != s1p + 1 || n != 4) { abort(); }
        s2 = s1p; n = 3; s2 = s2 + 1; n = n + 1;
        if (strncmp((&allo[0]) as ptr const c_char, s2, (n as usize)) >= (0 as c_int) || s2 != s1p + 1 || n != 4) { abort(); }
        s2 = s1p; n = 4; s2 = s2 + 1; n = n + 1;
        if (strncmp(s2, (&allo[0]) as ptr const c_char, (n as usize)) <= (0 as c_int) || s2 != s1p + 1 || n != 5) { abort(); }
        s2 = s1p; n = 4; s2 = s2 + 1; n = n + 1;
        if (strncmp((&allo[0]) as ptr const c_char, s2, (n as usize)) >= (0 as c_int) || s2 != s1p + 1 || n != 5) { abort(); }
        s2 = s1p; n = 5; s2 = s2 + 1; n = n + 1;
        if (strncmp(s2, (&allo[0]) as ptr const c_char, (n as usize)) <= (0 as c_int) || s2 != s1p + 1 || n != 6) { abort(); }
        s2 = s1p; n = 5; s2 = s2 + 1; n = n + 1;
        if (strncmp((&allo[0]) as ptr const c_char, s2, (n as usize)) >= (0 as c_int) || s2 != s1p + 1 || n != 6) { abort(); }
    }
}
