// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr32920.c
// tags: portable c89
// c-note: char buf[10] is zero-initialised ([0, ..]); the ternary becomes
// c-note: an if expression and sizeof(buf) is spelled as sizeof of the
// c-note: array type. The global a is read and written inside unsafe.
var a: i32 = 0;
fn foo() -> void {
    var buf: [10]c_char = [0, ..];
    unsafe {
        a = if ((a as usize) < sizeof([10]c_char)) { a } else { sizeof([10]c_char) as i32 };
    }
}
