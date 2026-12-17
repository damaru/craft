// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/switch-1.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
}
fn foo(x: i32) -> i32 {
    match (x) {
        4 | 6 | 9 | 11 => { return 30; }
        default => { return 31; }
    }
}
fn main() -> i32 {
    var r: i32 = 0;
    for (var i: i32 = (0 - 1); i < 66; i += 1) {
        r = foo(i);
        if (i == 4) {
            if (r != 30) {
                abort();
            }
        } else if (i == 6) {
            if (r != 30) {
                abort();
            }
        } else if (i == 9) {
            if (r != 30) {
                abort();
            }
        } else if (i == 11) {
            if (r != 30) {
                abort();
            }
        } else if (r != 31) {
            abort();
        }
    }
    return 0;
}
