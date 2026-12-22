// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/bitfld-signed1-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the signed 1-bit field becomes a plain i32 field holding -1 (the
// c-note: only value stored); (a ^ 1UL) is spelled in c_ulong. The unused
// c-note: char c global is dropped; __builtin_abort becomes abort.

extern "C" {
    fn abort() -> void;
}
struct bs_s { a: i32 }
const b: bs_s = bs_s { a: -1 };
fn main() -> i32 {
    var v: c_ulong = (b.a as c_ulong) ^ (1 as c_ulong);
    if (v < (3 as c_ulong)) {
        abort();
    }
    return 0;
}
