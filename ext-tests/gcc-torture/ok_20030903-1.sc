// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030903-1.c
// tags: portable c89 needs-libc
// c-note: global enum variable test is renamed tv and typed i32 because its
// c-note: initial value 0 is not an enum member and SafeC cannot cast i32 to
// c-note: an enum; volatile and static dropped; switch becomes match with an
// c-note: empty default for the no-case path; global read is inside unsafe.
extern "C" {
    fn abort() diverges;
}
enum X { X1 = 1, X2, X3, X4 }
var tv: i32 = 0;
fn y(x: i32) -> void {
    abort();
}
fn main() -> i32 {
    unsafe {
        match (tv) {
            1 => {
                y(1);
            }
            2 => {
                y(2);
            }
            3 => {
                y(3);
            }
            4 => {
                y(4);
            }
            default => {
            }
        }
    }
    return 0;
}
