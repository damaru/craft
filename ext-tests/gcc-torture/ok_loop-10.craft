// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/loop-10.c
// tags: portable c89 needs-libc
// c-note: the local named test is renamed flag (test is a reserved /
// c-note: prelude-colliding name); the static count is a var global
// c-note: updated inside unsafe.
extern "C" {
    fn abort() -> void;
}
var count: i32 = 0;
fn inc() -> void {
    unsafe {
        count = count + 1;
    }
}
fn main() -> i32 {
    var nbr: i32 = 1;
    var flag: i32 = 0;
    while (flag == 0) {
        inc();
        if (nbr == 0) {
            break;
        } else {
            inc();
            nbr -= 1;
        }
        flag = 1;
    }
    var ct: i32 = 0;
    unsafe {
        ct = count;
    }
    if (ct != 2) {
        abort();
    }
    return 0;
}
