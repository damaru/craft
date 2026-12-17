// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/bitfld-4.c
// tags: portable c89 needs-libc
// c-note: 12/20-bit signed fields become plain i32 fields (values fit); the
// c-note: comparisons to -123U/-456U convert the promoted int to c_uint.

extern "C" {
    fn abort() -> void;
}
struct s_s { a: i32, b: i32 }
const x: s_s = s_s { a: -123, b: -456 };
fn main() -> i32 {
    var au: c_uint = x.a as c_uint;
    var bu: c_uint = x.b as c_uint;
    if (au != (0 as c_uint) - (123 as c_uint)) {
        abort();
    }
    if (bu != (0 as c_uint) - (456 as c_uint)) {
        abort();
    }
    return 0;
}
