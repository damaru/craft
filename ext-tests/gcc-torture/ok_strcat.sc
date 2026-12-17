// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strcat.c
// tags: portable c89 needs-libc gcc-ext needs-cpp
// c-note: builtins harness test translated standalone (main_test as a
// c-note: plain fn, no main invented). The RESET_DST_WITH macro is a
// c-note: helper fn; __builtin_strcat becomes strcat (incidental).
// c-note: The !__i386__/__x86_64__ inside_main = 0 is dropped (x86
// c-note: target) but inside_main = 1 is kept; the __OPTIMIZE_SIZE__
// c-note: block is kept. Literal memcmp sources become const c_char
// c-note: arrays; ++d2 is sequenced before the strcat call; all
// c-note: pointer arithmetic/comparisons are in unsafe.
extern "C" {
    fn abort() -> void;
    fn strcat(d: ptr c_char, s: ptr const c_char) -> ptr c_char;
    fn strcpy(d: ptr c_char, s: ptr const c_char) -> ptr c_char;
    fn memset(d: ptr void, c: c_int, n: usize) -> ptr void;
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
}
const ehello: [12]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, 0];
const eexp1: [15]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, 0, 'X' as c_char, 'X' as c_char, 'X' as c_char];
const eexp2: [20]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, ' ' as c_char, '1' as c_char, '1' as c_char, '1' as c_char, '1' as c_char, 0, 'X' as c_char, 'X' as c_char, 'X' as c_char];
const eexp3: [20]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, ' ' as c_char, '2' as c_char, '2' as c_char, '2' as c_char, '2' as c_char, 0, 'X' as c_char, 'X' as c_char, 'X' as c_char];
const eexp4: [20]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, ' ' as c_char, '3' as c_char, '3' as c_char, '3' as c_char, '3' as c_char, 0, 'X' as c_char, 'X' as c_char, 'X' as c_char];
const eexp5: [30]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, ':' as c_char, ' ' as c_char, 't' as c_char, 'h' as c_char, 'i' as c_char, 's' as c_char, ' ' as c_char, 'i' as c_char, 's' as c_char, ' ' as c_char, 'a' as c_char, ' ' as c_char, 't' as c_char, 'e' as c_char, 's' as c_char, 't' as c_char, '.' as c_char, 0, 'X' as c_char];
var inside_main: i32 = 0;
fn reset_dst(dp: ptr c_char) -> void {
    unsafe {
        memset(dp as ptr void, 'X' as c_int, 64 as usize);
        strcpy(dp, (&ehello[0]) as ptr const c_char);
    }
}
fn main_test() -> void {
    var dst: [64]c_char = [0, ..];
    var dp: ptr c_char = null;
    var d2: ptr c_char = null;
    unsafe {
        dp = (&dst[0]) as ptr c_char;
    }
    reset_dst(dp);
    unsafe {
        var r: ptr c_char = strcat(dp, "");
        if (r != dp || memcmp((&dst[0]) as ptr const void, (&eexp1[0]) as ptr const void, 15 as usize) != 0) {
            abort();
        }
    }
    reset_dst(dp);
    unsafe {
        var r2: ptr c_char = strcat(dp, (&ehello[0]) as ptr const c_char + 11);
        if (r2 != dp || memcmp((&dst[0]) as ptr const void, (&eexp1[0]) as ptr const void, 15 as usize) != 0) {
            abort();
        }
    }
    reset_dst(dp);
    unsafe {
        d2 = dp;
        d2 = d2 + 1;
        var r3: ptr c_char = strcat(d2, (&ehello[0]) as ptr const c_char + 11);
        if (r3 != dp + 1 || d2 != dp + 1 || memcmp((&dst[0]) as ptr const void, (&eexp1[0]) as ptr const void, 15 as usize) != 0) {
            abort();
        }
    }
    reset_dst(dp);
    unsafe {
        d2 = dp;
        d2 = d2 + 1;
        var r4: ptr c_char = strcat(d2 + 5, (&ehello[0]) as ptr const c_char + 11);
        if (r4 != dp + 6 || d2 != dp + 1 || memcmp((&dst[0]) as ptr const void, (&eexp1[0]) as ptr const void, 15 as usize) != 0) {
            abort();
        }
    }
    reset_dst(dp);
    unsafe {
        d2 = dp;
        d2 = d2 + 1;
        var r5: ptr c_char = strcat(d2 + 5, (&ehello[0]) as ptr const c_char + 11);
        if (r5 != dp + 6 || d2 != dp + 1 || memcmp((&dst[0]) as ptr const void, (&eexp1[0]) as ptr const void, 15 as usize) != 0) {
            abort();
        }
    }
    reset_dst(dp);
    unsafe {
        var r6: ptr c_char = strcat(dp, " 1111");
        if (r6 != dp || memcmp((&dst[0]) as ptr const void, (&eexp2[0]) as ptr const void, 20 as usize) != 0) {
            abort();
        }
    }
    reset_dst(dp);
    unsafe {
        var r7: ptr c_char = strcat(dp + 5, " 2222");
        if (r7 != dp + 5 || memcmp((&dst[0]) as ptr const void, (&eexp3[0]) as ptr const void, 20 as usize) != 0) {
            abort();
        }
    }
    reset_dst(dp);
    unsafe {
        d2 = dp;
        d2 = d2 + 1;
        var r8: ptr c_char = strcat(d2 + 5, " 3333");
        if (r8 != dp + 6 || d2 != dp + 1 || memcmp((&dst[0]) as ptr const void, (&eexp4[0]) as ptr const void, 20 as usize) != 0) {
            abort();
        }
    }
    reset_dst(dp);
    unsafe {
        var t: ptr c_char = strcat(dp, ": this ");
        t = strcat(t, "");
        t = strcat(t, "is ");
        t = strcat(t, "a ");
        t = strcat(t, "test");
        t = strcat(t, ".");
        if (memcmp((&dst[0]) as ptr const void, (&eexp5[0]) as ptr const void, 30 as usize) != 0) {
            abort();
        }
    }
    unsafe {
        inside_main = 1;
    }
    reset_dst(dp);
    unsafe {
        var r9: ptr c_char = strcat(dp, "");
        if (r9 != dp || memcmp((&dst[0]) as ptr const void, (&eexp1[0]) as ptr const void, 15 as usize) != 0) {
            abort();
        }
    }
}
