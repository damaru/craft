// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/980618-1.c
// tags: portable c89 needs-libc
// c-note: C logical not on int (!x, !7) is sequenced as if expressions
// c-note: yielding i32 0/1; func is defined before main.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn func(x: i32, y: i32) -> void {
    if (x == y) {
        return;
    } else {
        abort();
    }
}
fn main() -> i32 {
    var x: i32 = 7;
    var nx: i32 = 0;
    var n7: i32 = 0;
    if (x == 0) {
        nx = 1;
    } else {
        nx = 0;
    }
    if (7 == 0) {
        n7 = 1;
    } else {
        n7 = 0;
    }
    func(nx, n7);
    exit(0);
    return 0;
}
