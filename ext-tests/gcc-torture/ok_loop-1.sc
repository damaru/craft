// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/loop-1.c
// tags: portable c89 needs-libc
// c-note: k[i] = j++ is sequenced as store then j += 1; the two loops
// c-note: use distinct loop variables.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var j: i32 = 0;
    var k: [3]i32 = [0, ..];
    for (var i: i32 = 0; i < 3; i += 1) {
        k[i] = j;
        j += 1;
    }
    for (var i2: i32 = 2; i2 >= 0; i2 -= 1) {
        if (k[i2] != i2) {
            abort();
        }
    }
    exit(0);
    return 0;
}
