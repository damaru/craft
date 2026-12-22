// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920908-2.c
// tags: portable c89 needs-cpp needs-libc
// c-note: #if __INT_MAX__ < 2147483647 takes the else branch (LP64).
// c-note: The 8/24-bit fields become plain c_uint fields; only the
// c-note: low byte of the 24-bit field is read back, as the C (char)
// c-note: cast did, so masking with 255 replaces the bit-field width.
// c-note: 0xffff11 goes through a u32 local (E313 in c_uint).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

struct t_s { i: c_uint, c: c_uint }
fn f(tv: t_s) -> i32 {
    var sr: t_s = tv;
    var lo: c_uint = sr.c & 255;
    return lo as i32;
}
fn main() -> i32 {
    var tv: t_s = t_s { i: 0, c: 0 };
    tv.i = 255;
    var cv: u32 = 16776917;
    tv.c = cv as c_uint;
    if (f(tv) != 17) { abort(); }
    exit(0);
    return 0;
}
