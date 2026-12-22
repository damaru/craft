// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr85156.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noipa)) dropped; __builtin_expect(cond, z++)
// c-note: is sequenced as z += 1 (its value is only a prediction hint)
// c-note: then the test on the first operand; z is a var parameter.
// c-note: The empty asm volatile barrier in main is dropped. Global
// c-note: accesses are inside unsafe.
extern "C" {
    fn abort() -> void;
}
var x: i32 = 0;
var y: i32 = 0;
fn foo(var z: i32) -> i32 {
    var hit: i32 = 0;
    z += 1;
    unsafe {
        if (x != 0) {
            if (y != 0) {
                hit = 1;
            }
        }
    }
    if (hit != 0) {
        return 7;
    }
    return z;
}
fn main() -> i32 {
    unsafe {
        x = 1;
    }
    if (foo(10) != 11) {
        abort();
    }
    return 0;
}
