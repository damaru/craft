// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/921016-1.c
// tags: portable c89 needs-libc
// c-note: The 11-bit signed bit-field becomes a plain i32 field with
// c-note: an explicit mask/sign-extend on assignment: 1081 truncates
// c-note: to -967, as the C bit-field assignment did.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

struct l_s { m: i32 }
fn main() -> i32 {
    var j: i32 = 1081;
    var l: l_s = l_s { m: 0 };
    var v: i32 = j & 2047;
    if (v >= 1024) { v -= 2048; }
    l.m = v;
    if (v == j) { abort(); }
    exit(0);
    return 0;
}
