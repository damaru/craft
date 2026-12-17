// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/bitfld-5.c
// tags: portable c89 needs-libc gcc-ext
// c-note: bit-fields become plain c_ulonglong fields; the 40-bit field b is
// c-note: masked on the (s.b - 8) reduction in f, as C reduces that operation
// c-note: to the field width before the +8. The empty asm barriers and the
// c-note: noinline attributes are dropped.

extern "C" {
    fn abort() -> void;
}
struct s_s { a: c_ulonglong, b: c_ulonglong, c: c_ulonglong }
fn g(av: c_ulonglong, bv: c_ulonglong) -> void {
    if (av != bv) {
        abort();
    }
}
fn f(sv: s_s, bv: c_ulonglong) -> void {
    var m40: u64 = 1099511627775;
    var t: c_ulonglong = ((sv.b - (8 as c_ulonglong)) & (m40 as c_ulonglong)) + (8 as c_ulonglong);
    g(t, bv);
}
fn main() -> i32 {
    var ev: u64 = 1099511627778;
    var s: s_s = s_s { a: 1 as c_ulonglong, b: 10 as c_ulonglong, c: 3 as c_ulonglong };
    var t: s_s = s_s { a: 1 as c_ulonglong, b: 2 as c_ulonglong, c: 3 as c_ulonglong };
    f(s, 10 as c_ulonglong);
    f(t, ev as c_ulonglong);
    return 0;
}
