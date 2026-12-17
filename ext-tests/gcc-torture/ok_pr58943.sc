// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr58943.c
// tags: portable c89 needs-libc gcc-ext
// c-note: x[0] |= foo() is sequenced (foo() called first, then
// c-note: the OR-assignment). __builtin_abort is abort. var
// c-note: global accesses are in unsafe.
extern "C" {
    fn abort() -> void;
}
var x: [1]c_uint = [2];
fn foo() -> c_uint {
    unsafe {
        x[0] = x[0] | (128 as c_uint);
        return (1 as c_uint);
    }
}
fn main() -> i32 {
    var fv: c_uint = foo();
    unsafe {
        x[0] = x[0] | fv;
        if (x[0] != (131 as c_uint)) {
            abort();
        }
        return 0;
    }
}
