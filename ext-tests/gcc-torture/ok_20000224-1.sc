// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000224-1.c
// tags: portable c89 needs-libc
// c-note: loop_1 and loop_2 are never reassigned and become const;
// c-note: flag stays a var global, so its uses are in unsafe. The function
// c-note: test is renamed test_fn (test is a SafeC keyword). The inner for
// c-note: loop is kept with a while loop over i.
const loop_1: i32 = 100;
const loop_2: i32 = 7;
var flag: i32 = 0;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn test_fn() -> i32 {
    unsafe {
        var i: i32 = 0;
        var counter: i32 = 0;
        while (loop_1 > counter) {
            if ((flag & 1) != 0) {
                i = 0;
                while (i < loop_2) {
                    counter += 1;
                    i += 1;
                }
            }
            flag += 1;
        }
        return 1;
    }
}
fn main() -> i32 {
    if (test_fn() != 1) {
        abort();
    }
    exit(0);
    return 0;
}
