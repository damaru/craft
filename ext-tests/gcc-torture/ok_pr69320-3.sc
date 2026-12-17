// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr69320-3.c
// tags: portable c89 needs-libc needs-cpp
// c-note: stdlib.h exit/abort are declared in extern "C"; (0 || c)
// c-note: is materialised as 0/1.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var aarr: [40]i32 = [7, 5, 3, 3, 0, 0, 3, ..];
var b: c_short = 0;
var c: i32 = 5;
fn main() -> i32 {
    unsafe {
        b = 0;
        while ((b as i32) <= 3) {
            var lv: i32 = aarr[(((b as i32) + 6) as usize)] ^ (if (c != 0) { 1 } else { 0 });
            if (lv != 0) {
            } else {
                break;
            }
            b = (((b as i32) + 1) as c_short);
        }
        if ((b as i32) != 4) {
            abort();
        }
        exit(0);
        return 0;
    }
}
