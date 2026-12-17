// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr93402.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noipa dropped; the 64-bit arithmetic is done in u64
// c-note: locals (the ULL literals are typed u64 locals, since a
// c-note: literal with an as u64 suffix is range-checked as i32
// c-note: first and fails E313) and converted to c_ulonglong.
extern "C" {
    fn abort() -> void;
}
struct S { a: c_uint, b: c_ulonglong }
fn foo(x: c_ulonglong) -> S {
    var av: u64 = 11111111111;
    var bv: u64 = 111111111111;
    var res: u64 = (x as u64) * av;
    res += bv;
    return S { a: 0 as c_uint, b: res as c_ulonglong };
}
fn main() -> i32 {
    var a: S = foo(1 as c_ulonglong);
    var exp: u64 = 122222222222;
    if (a.a != (0 as c_uint) || a.b != (exp as c_ulonglong)) {
        abort();
    }
    return 0;
}
