// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000605-3.c
// tags: portable c89 needs-libc
// c-note: struct F named F; x++ in the initializer is sequenced as xv = x
// c-note: then x += 1 with F { x: xv, y: 0 }; ++timeout is sequenced as
// c-note: timeout += 1 then compare; goto die is inside unsafe; the
// c-note: function gets a trailing return 0 after abort for the checker.
struct F { x: i32, y: i32 }
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var timeout: i32 = 0;
    var x: i32 = 0;
    while (true) {
        var xv: i32 = x;
        x += 1;
        const i: F = F { x: xv, y: 0 };
        if (i.x > 0) {
            break;
        }
        timeout += 1;
        if (timeout > 5) {
            unsafe {
                goto die;
            }
        }
    }
    return 0;
die:
    abort();
    return 0;
}
