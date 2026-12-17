// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/struct-ini-1.c
// tags: portable c89 needs-libc
struct S { f1: c_char, f2: [2]i32 }
const object: S = S { f1: 'X' as c_char, f2: [8, 9] };
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    if (object.f1 != ('X' as c_char) || object.f2[0] != 8 || object.f2[1] != 9) {
        abort();
    }
    exit(0);
    return 0;
}
