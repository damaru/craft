// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/alias-access-path-2.c
// tags: portable c99 needs-libc gcc-ext
// c-note: __builtin_abort becomes abort; the C99 for declaration becomes
// c-note: a SafeC for with var i.
extern "C" {
    fn abort() diverges;
}
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    var out: [3][1]c_uchar = [[71], [71], [71]];
    for (var i: i32 = 0; i < 3; i += 1) {
        if (out[i][0] == 0) {
            abort();
        }
    }
    return 0;
}
