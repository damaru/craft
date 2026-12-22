// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr49238.c
// tags: portable c89
// c-note: a = -12 in unsigned long long is 0-12 in c_ulonglong.
// c-note: The C bitwise | on the two comparisons evaluates both
// c-note: bar() calls; kept by sequencing them into i32 temporaries.
extern "C" {
    fn bar() -> i32;
}
fn foo(var a: c_ulonglong, b: i32) -> void {
    if (b != 0) {
        var neg: c_ulonglong = (0 as c_ulonglong) - (12 as c_ulonglong);
        var ten: c_ulonglong = 10 as c_ulonglong;
        for (a = neg; a >= ten; a = (bar() as c_ulonglong)) {
            break;
        }
    } else {
        return;
    }
    var i: i32 = 0;
    for (i = 0; i < 10; i += 10) {
        var c1: bool = i == bar();
        var bv: c_ulonglong = bar() as c_ulonglong;
        var c2: bool = bv >= a;
        var ct: i32 = (c1 as i32) | (c2 as i32);
        if (ct != 0) {
            bar();
        }
    }
}
