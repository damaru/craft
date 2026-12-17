// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/mul-sext.c
// tags: portable c99 needs-libc gcc-ext
// c-note: __INT64_TYPE__/__INT32_TYPE__ map to i64/i32; the noipa and
// c-note: noinline attributes are dropped. The 64-bit constants are held
// c-note: in u64 locals and cast (large literals are rejected in narrower
// c-note: contexts). __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
fn f(a: i64, b: i64) -> i64 {
    return ((a as i32) as i64) * ((b as i32) as i64);
}
fn main() -> i32 {
    var ua: u64 = 0x1145140000000001;
    var ub: u64 = 0x1919810000000001;
    var av: i64 = ua as i64;
    var bv: i64 = ub as i64;
    if (f(av, bv) != 1) {
        abort();
    }
    return 0;
}
