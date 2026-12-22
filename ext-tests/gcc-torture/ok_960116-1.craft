// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/960116-1.c
// tags: portable c89 needs-libc
// c-note: p's parameter is renamed pp (it would shadow fn p). The
// c-note: (int *)0xffffffff value is composed from smaller literals
// c-note: (large literals are rejected for C types); the pointer to
// c-long and pointer-to-int casts are in unsafe. The pointer is
// c-note: never dereferenced: p() is false for the odd address, so
// c-note: the && short-circuit in f applies.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn p(pp: ptr i32) -> i32 {
    unsafe {
        if (((pp as c_long) & (1 as c_long)) == (0 as c_long)) {
            return 1;
        }
        return 0;
    }
}
fn f(q: ptr i32) -> i32 {
    if (p(q) != 0) {
        var v: i32 = 0;
        unsafe {
            v = *q;
        }
        if (v != 0) {
            return 1;
        }
    }
    return 0;
}
fn main() -> i32 {
    var q: ptr i32 = null;
    unsafe {
        q = (((65535 as c_ulong) * (65536 as c_ulong)) + (65535 as c_ulong)) as ptr i32;
    }
    if (f(q) != 0) {
        abort();
    }
    exit(0);
    return 0;
}
