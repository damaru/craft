// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr16790-1.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
}
fn test1(u1: c_uint) -> void {
    var y_final_1: c_uint = (((u1 * (2 as c_uint)) as c_short) as i32 * 3) as c_uint;
    var y_middle: c_short = (u1 * (2 as c_uint)) as c_short;
    var y_final_2: c_uint = ((y_middle as i32) * 3) as c_uint;
    if (y_final_1 != y_final_2) { abort(); }
}
fn test2(u1: c_uint) -> void {
    var y_final_1: c_uint = (((u1 << (1 as c_uint)) as c_short) as i32 * 3) as c_uint;
    var y_middle: c_short = (u1 << (1 as c_uint)) as c_short;
    var y_final_2: c_uint = ((y_middle as i32) * 3) as c_uint;
    if (y_final_1 != y_final_2) { abort(); }
}
fn main() -> i32 {
    test1(16384);
    test2(16384);
    return 0;
}
