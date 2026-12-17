// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr93494.c
// tags: portable c89 needs-libc gcc-ext
// c-note: register is dropped; __builtin_add_overflow(y, 0, &a)
// c-note: with result type unsigned short is rewritten as the
// c-note: c_ulonglong sum, an overflow test against 65535 composed
// c-note: via u64, and truncation into the global a inside unsafe.
extern "C" {
    fn abort() -> void;
}
var a: c_ushort = 0 as c_ushort;
fn main() -> i32 {
    var y: c_ulonglong = 0 as c_ulonglong;
    var sum: c_ulonglong = y + (0 as c_ulonglong);
    var x: i32 = if (sum > ((65535 as u64) as c_ulonglong)) { 1 } else { 0 };
    var av: c_ushort = 0 as c_ushort;
    unsafe {
        a = sum as c_ushort;
        av = a;
    }
    if (x != 0 || av != (0 as c_ushort)) {
        abort();
    }
    return 0;
}
