// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/921104-1.c
// tags: portable c89 needs-libc
// c-note: (unsigned long)~0 is ULONG_MAX, spelled 0 - 1 in c_ulong.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var val: c_ulong = 1;
    var mx: c_ulong = 0 - 1;
    if (val > mx) { abort(); }
    exit(0);
    return 0;
}
