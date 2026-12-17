// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr70222-1.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: #if __CHAR_BIT__==8 && __SIZEOF_INT__==4 &&
// c-note: __SIZEOF_LONG_LONG__==8 resolved to the true branch;
// c-note: __attribute__((noinline, noclone)) dropped; logical
// c-note: values are materialised as 0/1; the unsigned comparison
// c-note: and -1ULL shift are spelled with explicit casts.
extern "C" {
    fn abort() -> void;
}
var a: i32 = 1;
var b: c_uint = 2;
var c: i32 = 0;
var d: i32 = 0;
fn foo() -> void {
    unsafe {
        var n1: i32 = if (c >= c) { 1 } else { 0 };
        var n2: i32 = 0 - n1;
        var lhs: i32 = if (((n2 as c_uint)) < b) { 1 } else { 0 };
        var divv: i32 = a / a;
        var shamt: i32 = divv * 15;
        var allu: c_ulonglong = (~(0 as c_ulonglong));
        var shr: c_ulonglong = allu >> (shamt as c_uint);
        var rhs: i32 = shr as i32;
        var e1: i32 = if (lhs > rhs) { 1 } else { 0 };
        d = 0 - e1;
    }
}
fn bar(x: i32) -> void {
    if (x != (0 - 1)) {
        abort();
    }
}
fn main() -> i32 {
    unsafe {
        foo();
        bar(d);
        return 0;
    }
}
