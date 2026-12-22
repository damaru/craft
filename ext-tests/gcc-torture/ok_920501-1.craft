// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920501-1.c
// tags: portable c89 needs-libc
// c-note: implicit-int x/main and the implicit int parameter of x are
// c-note: normalized to i32; var global array s accesses are in unsafe;
// c-note: the untyped_assembly dg directive names a header requirement
// c-note: only, the body has no asm.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var s: [2]i32 = [0, 0];
fn x(a: i32) -> i32 {
    unsafe {
        if (s[0] == 0) {
            s[1 + s[1]] = s[1];
            return 1;
        }
    }
    return 0;
}
fn main() -> i32 {
    unsafe {
        s[0] = 0;
        s[1] = 0;
    }
    if (x(0) != 1) {
        abort();
    }
    exit(0);
    return 0;
}
