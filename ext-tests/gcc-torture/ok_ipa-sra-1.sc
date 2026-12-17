// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ipa-sra-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline)) is dropped. cow->red becomes an unsafe
// c-note: (*cow).red read with an explicit float-to-int cast. main keeps its
// c-note: argc/argv signature.
struct bovid { red: f32, green: i32, blue: ptr void }
fn ox(fail: i32, cow: ptr bovid) -> i32 {
    var r: i32 = 0;
    if (fail != 0) {
        unsafe {
            r = ((*cow).red) as i32;
        }
    }
    return r;
}
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    var failv: i32 = 0;
    if (argc > 2000) {
        failv = 1;
    }
    var r: i32 = ox(failv, null);
    return r;
}
