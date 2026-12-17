// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr19515.c
// tags: portable c89 needs-libc
// c-note: the anonymous union typedef is named aun; its a2 field read
// c-note: is inside unsafe (union field read).
extern "C" {
    fn abort() -> void;
}
union aun { a2: [8]c_char }
fn main() -> i32 {
    var av: aun = aun { a2: [0, ..] };
    var v: c_char = 0;
    unsafe { v = av.a2[2]; }
    if (v != 0) { abort(); }
    return 0;
}
