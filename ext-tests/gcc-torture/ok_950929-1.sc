// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/950929-1.c
// tags: portable c89 needs-libc
// c-note: f has an empty body and falls off the end in C; its result is
// c-note: unused, so it returns 0. Uninitialised chars become 0 and
// c-note: pointer dereferences are inside unsafe; &= is sequenced.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(p: ptr c_char) -> i32 {
    return 0;
}
fn main() -> i32 {
    var c: c_char = 0;
    var c2: c_char = 0;
    var i: i32 = 0;
    var pc: ptr c_char = null;
    var pc2: ptr c_char = null;
    var pi: ptr i32 = null;
    unsafe {
        pc = (&c) as ptr c_char;
        pc2 = (&c2) as ptr c_char;
        pi = (&i) as ptr i32;
        *pc2 = 1;
        *pi = 1;
        *pc2 = ((*pc2 as i32) & *pi) as c_char;
    }
    f(pc2);
    unsafe {
        *pc2 = 1;
        *pc2 = ((*pc2 as i32) & *pi) as c_char;
        if (*pc2 != (1 as c_char)) {
            abort();
        }
    }
    exit(0);
    return 0;
}
