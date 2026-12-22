// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/struct-ini-3.c
// tags: portable c89 needs-libc
// c-note: C bit-fields (widths 1,1,3,3,2,1,1) become plain c_uint
// c-note: fields; the initializer values fit their widths and the test
// c-note: only masks f3/f4 with ~7, so no layout assertion is lost.
struct Bits { f1: c_uint, f2: c_uint, f3: c_uint, f4: c_uint, f5: c_uint, f6: c_uint, f7: c_uint }
const result: Bits = Bits { f1: 1 as c_uint, f2: 1 as c_uint, f3: 7 as c_uint, f4: 7 as c_uint, f5: 3 as c_uint, f6: 1 as c_uint, f7: 1 as c_uint };
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    if (((result.f3 & ~(7 as c_uint)) != (0 as c_uint)) || ((result.f4 & ~(7 as c_uint)) != (0 as c_uint))) {
        abort();
    }
    exit(0);
    return 0;
}
