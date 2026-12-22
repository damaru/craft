// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030120-1.c
// tags: portable c89 needs-libc
// c-note: mutable C parameters w are declared var; int conditions use
// c-note: explicit != 0 comparisons.
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn test1(var w: c_ushort) -> c_ushort {
    if ((w & 0xff00) == 0) {
        if (w == 0) {
            w = 2;
        }
    }
    return w;
}
fn test2(var w: c_ulong) -> c_ulong {
    if ((w & 0xffff0000) == 0) {
        if (w == 0) {
            w = 2;
        }
    }
    return w;
}
fn test3(a: c_ushort) -> i32 {
    if ((a & 1) != 0) {
        return 1;
    } else if (a != 0) {
        return 1;
    } else {
        return 0;
    }
}
fn main() -> i32 {
    if (test1(1) != 1) {
        abort();
    }
    if (test2(1) != 1) {
        abort();
    }
    if (test3(2) != 1) {
        abort();
    }
    exit(0);
    return 0;
}
