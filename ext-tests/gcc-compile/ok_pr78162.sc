// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr78162.c
// tags: portable c89
// c-note: The negative row offset b[-1][a] has no SafeC indexing
// c-note: form, so it is spelled as pointer arithmetic from &b[0][0]
// c-note: stepped back two elements, all inside unsafe. b is a
// c-note: [1][2]i32 global with a fully spelled initializer.
var a: i32 = 0;
var b: [1][2]i32 = [[0, 0]];
fn fn1() -> void {
    unsafe {
        a = 0;
        while (a < 2) {
            var p: ptr i32 = ((&b[0][0]) as ptr i32);
            p = (p - 2);
            p[a as usize] = 0;
            a = (a + 1);
        }
    }
}
