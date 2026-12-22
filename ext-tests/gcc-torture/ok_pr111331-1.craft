// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr111331-1.c
// tags: portable c89 needs-libc
// c-note: the never-written global b becomes a const; the assignment to
// c-note: and read of the var global a are inside unsafe; volatile dropped.
extern "C" {
    fn abort() -> void;
}
const gb: i32 = 0;
var ga: i32 = 0;
fn clamp3(x: i32, y: i32, z: i32) -> i32 {
    if (x < y) {
        return y;
    }
    if (x > z) {
        return z;
    }
    return x;
}
fn main() -> i32 {
    var gv: i32 = 0 - 1;
    unsafe {
        ga = clamp3(gb + 30, 29, gv + 29);
    }
    var tv: i32 = 0;
    unsafe {
        tv = ga;
    }
    if (tv != 28) {
        abort();
    }
    return 0;
}
