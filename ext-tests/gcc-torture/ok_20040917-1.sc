// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040917-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noinline attributes are dropped; the static test_var becomes a
// c-note: file-scope var and its accesses are inside unsafe.
extern "C" {
    fn abort() -> void;
}
var test_var: i32 = 0;
fn inlinable() -> void {
    unsafe {
        test_var = -10;
    }
}
fn not_inlinable() -> void {
    inlinable();
}
fn main() -> i32 {
    unsafe {
        test_var = 10;
    }
    not_inlinable();
    unsafe {
        if (test_var == 10) {
            abort();
        }
    }
    return 0;
}
