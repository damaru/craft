// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/970923-1.c
// tags: portable c89 needs-libc
// c-note: K&R parameters normalized to typed params (signed and
// c-note: unsigned int kept distinct).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn ts(a: i32) -> i32 {
    if (a < 1000 && a > 2000) {
        return 1;
    } else {
        return 0;
    }
}
fn tu(a: c_uint) -> i32 {
    if (a < (1000 as c_uint) && a > (2000 as c_uint)) {
        return 1;
    } else {
        return 0;
    }
}
fn main() -> i32 {
    if (ts(0) != 0 || tu((0 as c_uint)) != 0) {
        abort();
    }
    exit(0);
    return 0;
}
