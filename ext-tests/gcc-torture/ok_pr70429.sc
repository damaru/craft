// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr70429.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline, noclone)) dropped; the 64-bit
// c-note: constant is held in a u64 local (a literal with that
// c-note: value is rejected in narrower contexts); __CHAR_BIT__
// c-note: becomes the literal 8 and sizeof arguments name types.
extern "C" {
    fn abort() -> void;
}
fn foo(a: i32) -> i32 {
    var v: u64 = 0x14ff6e2207db5d1f;
    var s1: u64 = v >> (a as c_uint);
    var s2: u64 = s1 >> (4 as c_uint);
    return (s2 as i32);
}
fn main() -> i32 {
    var sz1: i32 = (sizeof(i32) as i32);
    var sz2: i32 = (sizeof(c_longlong) as i32);
    if (sz1 != 4 || sz2 != 8 || 8 != 8) {
        return 0;
    }
    if (foo(1) != 0x3edae8 || foo(2) != (0 - 132158092)) {
        abort();
    }
    return 0;
}
