// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr71436.c
// tags: portable c89 gcc-ext needs-cpp
// c-note: #pragma pack(1) becomes pragma(align(1)) on struct S0.
// c-note: The volatile qualifier on f0 has no check-mode effect and
// c-note: is dropped. foo and fn1 are extern C declarations because
// c-note: forward prototypes are rejected as definitions. The static
// c-note: globals b and c are plain var globals read and written
// c-note: inside unsafe, including taking &b[0] for foo.
// c-note: The for step fn1() is sequenced at the end of the loop body.
pragma(align(1))
struct S0 {
    f0: i32,
    f2: c_short
}
extern "C" {
    fn foo(p: ptr S0) -> void;
    fn fn1() -> void;
}
var a: i32 = 0;
var d: i32 = 0;
var b: [5]S0 = [S0 {}, ..];
var c: S0 = S0 {};
fn main() -> void {
    unsafe {
        var e: S0 = S0 {};
        while (d != 0) {
            a = 3;
            while (a >= 0) {
                e = c;
                b[a as usize] = e;
                a = a - 1;
            }
            fn1();
        }
        foo((&b[0]) as ptr S0);
    }
}
