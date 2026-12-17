// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/bcopy.c
// tags: portable c89 needs-libc needs-cpp
// c-note: K&R definitions are normalised to typed parameters (bcopy1
// c-note: and bcopy2 step their count parameter, so it is a var).
// c-note: bcopy3 steps its char* parameter (var) and computes r as a
// c-note: pointer difference through usize casts inside unsafe; the
// c-note: long long casts and pointer steps are inside unsafe. The
// c-note: #if defined(STACK_SIZE) branch is resolved by hand to
// c-note: BYTES 16384, so the main arrays are [2048]c_longlong and
// c-note: the loop bound 67108864/BYTES is 4096. The implicit bcopy
// c-note: call in main is declared extern "C" (POSIX bcopy takes
// c-note: src, dst, len). main falls off the end; return 0 added.
extern "C" {
    fn bcopy(s: ptr const void, d: ptr void, n: usize) -> void;
}
fn bcopy1(s: ptr c_longlong, d: ptr c_longlong, var c: i32) -> void {
    c = c / 8;
    for (var i: i32 = 0; i < c; i += 1) {
        unsafe {
            d[i as usize] = s[i as usize];
        }
    }
}
fn bcopy2(s: ptr c_long, d: ptr c_long, var c: i32) -> void {
    c = c / 4;
    for (var i: i32 = 0; i < c; i += 1) {
        unsafe {
            d[i as usize] = s[i as usize];
        }
    }
}
fn bcopy3(var s: ptr c_char, d: ptr c_char, var c: i32) -> void {
    var z0: c_longlong = 0;
    var z1: c_longlong = 0;
    var r: i32 = 0;
    unsafe {
        r = ((d as usize) - (s as usize)) as i32;
    }
    c = c / 16;
    unsafe {
        z0 = *(s as ptr c_longlong);
        s = s + 8;
        z1 = *(s as ptr c_longlong);
        s = s + 8;
    }
    for (var i: i32 = 0; i < c; i += 1) {
        unsafe {
            *((s + (r as usize)) as ptr c_longlong) = z0;
            z0 = *(s as ptr c_longlong);
            s = s + 8;
            *((s + (r as usize)) as ptr c_longlong) = z1;
            z1 = *(s as ptr c_longlong);
            s = s + 8;
        }
    }
}
fn main() -> i32 {
    var s: [2048]c_longlong = [0, ..];
    var d: [2048]c_longlong = [0, ..];
    for (var i: i32 = 1; i < 4096; i += 1) {
        var sp: ptr const void = null;
        var dp: ptr void = null;
        unsafe {
            sp = (&s[0]) as ptr const void;
            dp = (&d[0]) as ptr void;
        }
        bcopy(sp, dp, 16384 as usize);
    }
    return 0;
}
