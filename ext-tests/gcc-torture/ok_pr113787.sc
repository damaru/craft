// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr113787.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the ptr parameter is copied to a local for indexed accesses in
// c-note: unsafe with the index expressions sequenced first; pre-increments
// c-note: become loop increments; noipa dropped.
extern "C" {
    fn abort() -> void;
}
fn foo(x: i32, y: i32, z: i32, d: i32, buf: ptr i32) -> void {
    var bp: ptr i32 = buf;
    for (var i: i32 = z; i < y - z; i += 1) {
        for (var j: i32 = 0; j < d; j += 1) {
            var dst: i32 = (i * x) + (x - z + j);
            var src: i32 = (i * x) + (x - z - 1 - j);
            unsafe {
                bp[dst] = bp[src];
            }
        }
    }
}
fn bar(x: i32, y: i32, z: i32, d: i32, buf: ptr i32) -> void {
    var bp: ptr i32 = buf;
    for (var i: i32 = 0; i < d; i += 1) {
        for (var j: i32 = z; j < x - z; j += 1) {
            var dst: i32 = j + ((y - z + i) * x);
            var src: i32 = j + ((y - z - 1 - i) * x);
            unsafe {
                bp[dst] = bp[src];
            }
        }
    }
}
fn baz(x: i32, y: i32, d: i32, buf: ptr i32) -> void {
    foo(x, y, 0, d, buf);
    bar(x, y, 0, d, buf);
}
fn main() -> i32 {
    var arr: [3]i32 = [1, 2, 3];
    baz(1, 2, 1, (&arr[0]) as ptr i32);
    for (var i: i32 = 0; i < 3; i += 1) {
        if (arr[i] != 1) {
            abort();
        }
    }
    return 0;
}
