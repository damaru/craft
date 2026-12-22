// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr58385.c
// tags: portable c89 needs-libc
// c-note: the discarded expression statement is sequenced: foo()
// c-note: is called explicitly (setting b to 0) and the bitwise /
// c-note: logical value is computed from its result. var global
// c-note: accesses are in unsafe.
extern "C" {
    fn abort() -> void;
}
var a: i32 = 0;
var b: i32 = 1;
fn foo() -> i32 {
    unsafe {
        b = 0;
        return 0;
    }
}
fn main() -> i32 {
    var fv: i32 = foo();
    unsafe {
        var lhs: i32 = if (a != 0) { 1 } else { 0 };
        var ge: i32 = if (fv >= 0) { 1 } else { 0 };
        var bw: i32 = lhs & ge;
        var le: i32 = if (bw <= 1) { 1 } else { 0 };
        var res: i32 = if ((le != 0) && (1 != 0)) { 1 } else { 0 };
        if (b != 0) {
            abort();
        }
        return 0;
    }
}
