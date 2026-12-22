// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/loop-7.c
// tags: portable c89 needs-libc
// c-note: 1UL is c_ulong; the shift amount is cast to u32 and the
// c-note: shifted value is cast back to c_uint for comparison with n.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn foo(n: c_uint) -> void {
    var j: i32 = -1;
    for (var i: i32 = 0; i < 10 && j < 0; i += 1) {
        if ((((1 as c_ulong) << (i as u32)) as c_uint) == n) {
            j = i;
        }
    }
    if (j < 0) {
        abort();
    }
}
fn main() -> i32 {
    foo(64);
    exit(0);
    return 0;
}
