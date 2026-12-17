// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000412-4.c
// tags: portable c89 needs-libc
// c-note: ternary lowk becomes an if expression; both for loops over k are
// c-note: written as while loops (the second has the empty C body); local
// c-note: idx is initialized at its declaration as in C.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(i: i32, j: i32, radius: i32, width: i32, N: i32) -> void {
    const diff: i32 = i - radius;
    const lowk: i32 = if (diff > 0) { diff } else { 0 };
    var k: i32 = lowk;
    while (k <= 2) {
        var idx: i32 = ((k - i + radius) * width - j + radius);
        if (idx < 0) {
            abort();
        }
        k += 1;
    }
    k = lowk;
    while (k <= 2) {
        k += 1;
    }
}
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    var exc_rad: i32 = 2;
    var N: i32 = 8;
    for (var i: i32 = 1; i < 4; i += 1) {
        f(i, 1, exc_rad, 2 * exc_rad + 1, N);
    }
    exit(0);
    return 0;
}
