// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr104196.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __INT_MAX__ spells the concrete 2147483647; the global
// c-note: a becomes a_g, read in unsafe each iteration.
var a_g: i32 = 6;
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    while (true) {
        var av: i32 = 0;
        unsafe {
            av = a_g;
        }
        var bv: i32 = if ((av < 0) && (0 < (0 - 2147483647) - av)) { 0 } else { av };
        if (bv != 4096 - 2147483647) {
            if (av < 6) {
                abort();
            }
            break;
        }
    }
    return 0;
}
