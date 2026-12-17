// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr34808.c
// tags: portable c89 needs-cpp
// c-note: the dg option lines are dropped. flags is a defined var global
// c-note: read inside unsafe. Field reads of home are sequenced through
// c-note: temps; the nested ternary is spelled with an if expression over
// c-note: the (flags ? 63 : 15) term cast through c_ulonglong.
struct r_s { code: i32, val: i32 }
type r_t = r_s;
var flags: i32 = 0;
extern "C" {
    fn bar() -> void;
    fn baz() -> void;
}
fn foo(home: ptr r_s) -> i32 {
    var n: i32 = 0;
    var regno: i32 = -1;
    var code0: i32 = 0;
    unsafe {
        code0 = (*home).code;
    }
    if (code0 == 0) {
        unsafe {
            regno = (*home).val;
        }
    }
    var code1: i32 = 0;
    unsafe {
        code1 = (*home).code;
    }
    if (code1 == 1) {
        bar();
    } else if (regno >= 0) {
        var fterm: c_ulonglong = 0;
        var flagv: i32 = 0;
        unsafe {
            flagv = flags;
        }
        fterm = if (flagv != 0) { 63 } else { 15 };
        var sub: c_ulonglong = (regno as c_ulonglong) - fterm;
        n = if (regno == 16) { 16 } else if (sub != 0) { regno - 128 } else { -1 };
    }
    baz();
    return n;
}
