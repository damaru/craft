// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040124-1.c
// tags: portable c89
// c-note: uninitialized j zero-initialized. Negative case labels
// c-note: spelled by matching b + 20 (avoids spurious E303 warnings
// c-note: on negative patterns). Ternary argument sequenced.
extern "C" {
    fn f2(a: i32, b: i32) -> i32;
    fn f3(a: i32) -> i32;
}
fn f1(a: i32, b: i32) -> i32 {
    var i: i32 = 0;
    var j: i32 = 0;
    var k: i32 = 0;
    match (b + 20) {
        11 => {
            j = 4;
        }
        10 => {
            j = 10;
        }
        12 => {
            j = 15;
        }
        default => {
        }
    }
    var t: i32 = a;
    if (b == -9) {
        t = k;
    }
    var ft: i32 = f3(t);
    i = f2(ft, j);
    return 0;
}
