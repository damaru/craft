// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/980612-1.c
// tags: portable c89 needs-libc
// c-note: global struct fd f is renamed gf (the local pointer f in main
// c-note: would shadow it); field accesses through the returned pointer
// c-note: and taking &gf are in unsafe; bitwise ops are explicitly
// c-note: typed as c_uchar.
struct fd {
    a: c_uchar,
    b: c_uchar,
}
var gf: fd = fd { a: 5, b: 0 };
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn g() -> ptr fd {
    unsafe {
        return (&gf) as ptr fd;
    }
}
fn h() -> i32 {
    return -1;
}
fn main() -> i32 {
    var f: ptr fd = g();
    unsafe {
        (*f).b = h() as c_uchar;
        if ((((*f).a & (0x7f as c_uchar)) & (~(0x10 as c_uchar))) <= (2 as c_uchar)) {
            abort();
        }
    }
    exit(0);
    return 0;
}
