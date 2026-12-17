// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000422-1.c
// tags: portable c89 needs-libc
// c-note: num is never modified and becomes const; ops and correct stay
// c-note: global var arrays, so the whole sort/compare body is in unsafe.
// c-note: The inner j declaration is kept as a loop-local var; the second
// c-note: top-level loop, which reuses C's i, uses k because SafeC rejects a
// c-note: second for-local i in the same block.
const num: i32 = 13;
var ops: [13]i32 = [11, 12, 46, 3, 2, 2, 3, 2, 1, 3, 2, 1, 2];
var correct: [13]i32 = [46, 12, 11, 3, 3, 3, 2, 2, 2, 2, 2, 1, 1];
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    unsafe {
        for (var i: i32 = 0; i < num; i += 1) {
            for (var j: i32 = num - 1; j > i; j -= 1) {
                if (ops[j - 1] < ops[j]) {
                    var op: i32 = ops[j];
                    ops[j] = ops[j - 1];
                    ops[j - 1] = op;
                }
            }
        }
        for (var k: i32 = 0; k < num; k += 1) {
            if (ops[k] != correct[k]) {
                abort();
            }
        }
        exit(0);
    }
    return 0;
}
