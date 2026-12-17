// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020807-1.c
// tags: portable c89 gcc-ext
// c-note: __attribute__((noinline)) is dropped; the VLA char arr[x] is
// c-note: concretised to [1]c_char (its length is never used); the goto
// c-note: lab loop is rewritten as a while(true) loop; test is renamed
// c-note: testfn because test is a reserved identifier.
var x: i32 = 0;
fn foo() -> i32 {
    return 0;
}
fn bar() -> void {
}
fn baz() -> void {
    var arr: [1]c_char = [0];
    while (true) {
        if (foo() == (0 - 1)) {
            bar();
        } else {
            break;
        }
    }
}
fn testfn() -> void {
    baz();
}
