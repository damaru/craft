// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr27364.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_abort is rewritten as abort. The multiplication
// c-note: is done in u32 (same 32-bit wrap as c_uint here) because
// c-note: literals such as 3321928 are E313 in c_uint literal context.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(number: c_uint) -> i32 {
    if (number > (1294 as c_uint)) {
        return 0;
    }
    var v: u32 = (number as u32) * (3321928 as u32);
    v = v / (1000000 as u32);
    v += 1;
    var r: u32 = v / (16 as u32);
    return r as i32;
}
fn main() -> i32 {
    if (f(11) != 2) {
        abort();
    }
    exit(0);
    return 0;
}
