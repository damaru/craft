// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20011229-2.c
// tags: portable c89
// c-note: K&R empty parameter lists become (). The do-while becomes
// c-note: while (true) with the assignment sequenced and a break test.
// The uninitialised x is zero-initialised.
extern "C" {
    fn bar() -> i32;
    fn baz() -> void;
}
fn foo() -> void {
    var x: i32 = 0;
    while (true) {
        x = bar();
        if (x == 1) {
            baz();
        }
        if (x != 1) {
            break;
        }
    }
}
