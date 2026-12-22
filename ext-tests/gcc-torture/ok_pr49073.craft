// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr49073.c
// tags: portable c99 needs-libc
// c-note: do-while becomes while true with a break when d >= 7 at
// c-note: the end (the C loop condition); _Bool f is kept as i32
// c-note: 0/1 (fv); a and c are var globals accessed inside unsafe.
var a: [7]i32 = [1, 2, 3, 4, 5, 6, 7];
var c: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var d: i32 = 1;
    var i: i32 = 1;
    var fv: i32 = 0;
    while (true) {
        unsafe {
            d = a[i];
        }
        if (fv != 0 && d == 4) {
            unsafe {
                c += 1;
            }
            break;
        }
        i += 1;
        fv = ((d == 3) as i32);
        if (!(d < 7)) {
            break;
        }
    }
    unsafe {
        if (c != 1) {
            abort();
        }
    }
    return 0;
}
