// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr111331-2.c
// tags: portable c89 needs-libc
// c-note: the never-written global b becomes a const; the inner block is
// c-note: flattened; writing and reading the var global a are in unsafe;
// c-note: volatile dropped.
extern "C" {
    fn abort() -> void;
}
const gb: i32 = 0;
var ga: i32 = 0;
fn main() -> i32 {
    var dv: i32 = gb + 30;
    var tv: i32 = 0;
    if (dv < 29) {
        tv = 29;
    } else {
        tv = if (dv > 28) { 28 } else { dv };
    }
    unsafe {
        ga = tv;
        if (ga != 28) {
            abort();
        }
    }
    return 0;
}
