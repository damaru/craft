// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/enum-3.c
// tags: portable c89 needs-libc needs-cpp
// c-note: INT_MIN from limits.h is the enum discriminant expression.
// c-note: The ternary between ptr(int) and ptr(enum) is concretized to
// c-note: a ptr i32 selection (the enum value is held as its i32
// c-note: discriminant, INT_MIN), and the selected dereference is
// c-note: inside unsafe.
enum E { a = -2147483647 - 1 }
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var xi: i32 = E.a as i32;
    var p: ptr i32 = null;
    var q: ptr i32 = (&xi) as ptr i32;
    unsafe {
        var sel: ptr i32 = if (true) { q } else { p };
        if (*sel > 0) {
            abort();
        }
    }
    exit(0);
    return 0;
}
