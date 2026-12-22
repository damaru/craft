// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr44555.c
// tags: portable c89 needs-libc
// c-note: test is renamed ctest (test is reserved); &a->b is the
// c-note: address of the first field (offset 0), so it is null exactly
// c-note: when a is null, spelled (&(*ap).b) inside unsafe.
struct A { b: [100]c_char }
extern "C" {
    fn abort() -> void;
}
fn ctest(a: ptr A) -> i32 {
    var ap: ptr A = a;
    unsafe {
        var addr: ptr [100]c_char = (&(*ap).b) as ptr [100]c_char;
        if (addr != null) {
            return 1;
        }
    }
    return 0;
}
fn main() -> i32 {
    if (ctest(null) != 0) {
        abort();
    }
    return 0;
}
