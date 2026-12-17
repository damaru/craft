// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/921207-1.c
// tags: portable c89 needs-libc
// c-note: ~0U is UINT_MAX, spelled 0 - 1 in c_uint.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn f() -> i32 {
    var b: c_uint = 0;
    var mx: c_uint = 0 - 1;
    if (b > mx) { b = mx; }
    return b as i32;
}
fn main() -> i32 {
    if (f() != 0) { abort(); }
    exit(0);
    return 0;
}
