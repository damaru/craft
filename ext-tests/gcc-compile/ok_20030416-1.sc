// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030416-1.c
// tags: portable c89
extern "C" {
    fn bar() -> void;
}
fn foo(var x: i32) -> void {
    if (x > 3) {
    } else {
        bar();
    }
    x = 9;
}
fn main() -> i32 {
    var j: i32 = 0;
    foo(j);
    return j;
}
