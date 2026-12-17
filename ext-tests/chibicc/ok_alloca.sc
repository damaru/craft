// source: refs/chibicc/test/alloca.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// run: OK
// c-note: ASSERT(x, y) from test.h is expanded by hand to chk(x, y) calls;
// c-note: chk carries the abort-on-mismatch if. alloca has no SafeC
// c-note: equivalent, so each alloca becomes a local c_char array whose
// c-note: address is used, and the C helper named fn is renamed fnret
// c-note: (fn is a reserved word). String literal memcpy sources become
// c-note: local c_char arrays. Pointer differences are usize differences.
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
use st = cinclude("string.h");
extern "C" {
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
}
fn chk(e: i64, a: i64) -> void {
    if (a != e) {
        libc.abort();
    }
}
fn fnret(x: i32, p: ptr c_char, y: i32) -> ptr c_char {
    return p;
}
fn main() -> i32 {
    var a1: [16]c_char = [0, ..];
    var a2: [16]c_char = [0, ..];
    var a3: [3]c_char = [0, ..];
    var a4: [16]c_char = [0, ..];
    var p1: ptr c_char = (&a1[0]) as ptr c_char;
    var p2: ptr c_char = (&a2[0]) as ptr c_char;
    var p3: ptr c_char = (&a3[0]) as ptr c_char;
    var p4: ptr c_char = fnret(1, (&a4[0]) as ptr c_char, 3);
    chk(16, {
        var d: i64 = 0;
        unsafe {
            d = ((p1 as usize) - (p2 as usize)) as i64;
        }
        d
    });
    chk(16, {
        var d: i64 = 0;
        unsafe {
            d = ((p2 as usize) - (p3 as usize)) as i64;
        }
        d
    });
    chk(16, {
        var d: i64 = 0;
        unsafe {
            d = ((p3 as usize) - (p4 as usize)) as i64;
        }
        d
    });
    var s1: [16]c_char = ['0' as c_char, '1' as c_char, '2' as c_char, '3' as c_char, '4' as c_char, '5' as c_char, '6' as c_char, '7' as c_char, '8' as c_char, '9' as c_char, 'a' as c_char, 'b' as c_char, 'c' as c_char, 'd' as c_char, 'e' as c_char, 'f' as c_char];
    var s2: [16]c_char = ['g' as c_char, 'h' as c_char, 'i' as c_char, 'j' as c_char, 'k' as c_char, 'l' as c_char, 'm' as c_char, 'n' as c_char, 'o' as c_char, 'p' as c_char, 'q' as c_char, 'r' as c_char, 's' as c_char, 't' as c_char, 'u' as c_char, 'v' as c_char];
    var s3: [3]c_char = ['w' as c_char, 'x' as c_char, 'y' as c_char];
    unsafe {
        var m1: ptr void = st.memcpy(p1 as ptr void, (&s1[0]) as ptr const void, 16 as usize);
        var m2: ptr void = st.memcpy(p2 as ptr void, (&s2[0]) as ptr const void, 16 as usize);
        var m3: ptr void = st.memcpy(p3 as ptr void, (&s3[0]) as ptr const void, 3 as usize);
    }
    chk(0, {
        var t: c_int = 0;
        unsafe {
            t = memcmp(p1 as ptr const void, (&s1[0]) as ptr const void, 16 as usize);
        }
        t as i64
    });
    chk(0, {
        var t: c_int = 0;
        unsafe {
            t = memcmp(p2 as ptr const void, (&s2[0]) as ptr const void, 16 as usize);
        }
        t as i64
    });
    chk(0, {
        var t: c_int = 0;
        unsafe {
            t = memcmp(p3 as ptr const void, (&s3[0]) as ptr const void, 3 as usize);
        }
        t as i64
    });
    var r: c_int = io.printf("OK\n");
    return 0;
}