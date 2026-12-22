// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr49768.c
// tags: portable c89 needs-libc
// c-note: the anonymous bit-field struct is rewritten with a plain
// c-note: c_uint field: the unnamed 1-bit field is dropped and s is a
// c-note: plain field (the test only stores and reads the value 1).
// c-note: the static local becomes a file-scope var; reads are unsafe.
struct Ss { s: c_uint }
var gs: Ss = Ss { s: 1 as c_uint };
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var sv: c_uint = 0 as c_uint;
    unsafe {
        sv = gs.s;
    }
    if (sv != (1 as c_uint)) {
        abort();
    }
    return 0;
}
