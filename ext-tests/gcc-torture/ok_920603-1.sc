// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920603-1.c
// tags: portable c89 needs-libc
// c-note: Implicit-int f parameter normalized to i32. (unsigned short)c
// c-note: is spelled ((c as i32) & 65535) as c_ushort; 0xffff is 65535.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn f(got: i32) -> void {
    if (got != 65535) { abort(); }
}
fn main() -> i32 {
    var c: c_schar = 0 - 1;
    var u: c_ushort = ((c as i32) & 65535) as c_ushort;
    f(u as i32);
    exit(0);
    return 0;
}
