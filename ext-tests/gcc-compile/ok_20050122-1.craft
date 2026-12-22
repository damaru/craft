// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20050122-1.c
// tags: portable c89 gcc-ext
// c-note: __attribute__((noreturn)) on foo is dropped; the dg
// c-note: indirect_calls requirement line is dropped.
var n: i32 = 0;
extern "C" {
    fn foo() -> void;
}
fn g() -> void {
    var f: () -> void = foo;
    var use_it: i32 = 0;
    unsafe {
        use_it = n;
    }
    if (use_it != 0) {
        f();
    }
    unsafe {
        n = 1;
    }
}
