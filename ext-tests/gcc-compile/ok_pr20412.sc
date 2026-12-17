// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr20412.c
// tags: portable c89
// c-note: The bar1/bar2/bar3 prototypes become extern "C" fns. The
// c-note: ternary results and the stop assignment inside the if
// c-note: condition are sequenced explicitly (bool as i32).
extern "C" {
    fn bar1() -> i32;
    fn bar2() -> i32;
    fn bar3() -> i32;
}
fn foo() -> i32 {
    var a: i32 = 0;
    var b: i32 = 0;
    var g: i32 = 0;
    var len: i32 = 10;
    var stop: i32 = 0;
    for (var i: i32 = 0; i < len; i += 1) {
        var ra: i32 = bar1();
        if (ra != 0) {
            a = 0;
        } else {
            a = 1;
        }
        var rb: i32 = bar2();
        if (rb != 0) {
            b = 0;
        } else {
            b = 1;
        }
        var rg: i32 = bar3();
        if (rg != 0) {
            g = 0;
        } else {
            g = 1;
        }
        stop = (((a + b) % 2) != g) as i32;
        if (stop != 0) {
            break;
        }
    }
    return stop;
}
