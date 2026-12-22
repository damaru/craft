// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr57568.c
// tags: portable c89 needs-libc
// c-note: the {} array initializer is spelled out, and the global
// c-note: pointer c (initialized by borrowing the var global a at
// c-note: item level, E401) starts null and is set in main inside
// c-note: unsafe. var global accesses are in unsafe.
extern "C" {
    fn abort() -> void;
}
var ga: [6][9]i32 = [[0, 0, 0, 0, 0, 0, 0, 0, 0], ..];
var gb: i32 = 1;
var gc: ptr i32 = null;
fn main() -> i32 {
    unsafe {
        gc = (&ga[3][5]) as ptr i32;
        if (gb != 0) {
            *gc = *gc + *gc;
            if (*gc != 0) {
                abort();
            }
        }
        return 0;
    }
}
