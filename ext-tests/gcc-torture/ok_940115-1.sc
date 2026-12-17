// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/940115-1.c
// tags: portable c89 needs-libc
// c-note: (char *)0 and (char *)1 are integer-to-pointer casts inside
// c-note: unsafe; the pointer ordering comparison cp < end is inside
// c-note: unsafe. The bool result is returned as i32 0/1.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(cp: ptr c_char, end: ptr c_char) -> i32 {
    unsafe {
        if (cp < end) {
            return 1;
        }
    }
    return 0;
}
fn main() -> i32 {
    var p0: ptr c_char = null;
    var p1: ptr c_char = null;
    unsafe {
        p0 = (0 as usize) as ptr c_char;
        p1 = (1 as usize) as ptr c_char;
    }
    if (f(p0, p1) == 0) {
        abort();
    }
    exit(0);
    return 0;
}
