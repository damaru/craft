// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr41679.c
// tags: portable c89 gcc-ext
// c-note: dg -g line dropped. test is a reserved name and the function
// c-note: is renamed test_fn. extern data a/b become var globals read
// c-note: and written in unsafe. foo is declaration-only extern "C".
// c-note: The assignment-in-condition while is sequenced explicitly.
var a: i32 = 0;
var b: c_char = 0;
extern "C" {
    fn foo() -> i32;
}
fn test_fn() -> void {
    var c: i32 = 0;
    var bc: c_char = 0;
    if (foo() != 0) {
        bc = '~' as c_char;
    }
    unsafe {
        b = bc;
    }
    while (true) {
        c = foo();
        if (c == 0) {
            break;
        }
        if (c == ('7' as i32)) {
            unsafe {
                a = 0;
            }
        }
    }
}
