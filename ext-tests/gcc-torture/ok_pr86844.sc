// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr86844.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noipa dropped; (char *) casts of the int array/object are
// c-note: ptr c_char casts and all byte reads/writes through them are
// c-note: inside unsafe; the sizeof(int) != 4 early return is dropped
// c-note: (int is 4 bytes in this configuration).
extern "C" {
    fn abort() -> void;
}
fn foo(p: ptr i32) -> void {
    var ip: ptr i32 = p;
    var cp: ptr c_char = null;
    unsafe {
        cp = ip as ptr c_char;
        *ip = 0;
        cp[3] = 1 as c_char;
        cp[1] = 2 as c_char;
        cp[2] = cp[6];
    }
}
fn main() -> i32 {
    var a: [2]i32 = [0 - 1, 0];
    var ap: ptr c_char = null;
    unsafe {
        ap = (&a[0]) as ptr c_char;
        ap[6] = 3 as c_char;
    }
    foo((&a[0]) as ptr i32);
    unsafe {
        if (ap[0] != (0 as c_char) || ap[1] != (2 as c_char)
            || ap[2] != (3 as c_char) || ap[3] != (1 as c_char)) {
            abort();
        }
    }
    return 0;
}
