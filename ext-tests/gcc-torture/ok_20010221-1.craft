// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20010221-1.c
// tags: portable c89 needs-libc
// c-note: the ternary assignment is written as an if/else statement.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
const n: i32 = 2;

fn main() -> i32 {
    var x: i32 = 45;
    for (var i: i32 = 0; i < n; i += 1) {
        if i != 0 {
            if i > 0 {
                x = i;
            } else {
                x = 0;
            }
        }
    }
    if x != 1 {
        abort();
    }
    exit(0);
    return 0;
}
