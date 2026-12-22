// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040319-1.c
// tags: portable c89 needs-libc
// c-note: the ternary absolute value becomes an if expression; the dead
// c-note: re-test inside it is kept as in C.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn blah(zzz: i32) -> i32 {
    var fv: i32 = 0;
    if (zzz >= 0) {
        return 1;
    }
    fv = if (zzz >= 0) { zzz } else { -zzz };
    return fv;
}
fn main() -> i32 {
    if (blah(0 - 1) != 1) {
        abort();
    } else {
        exit(0);
    }
    return 0;
}
