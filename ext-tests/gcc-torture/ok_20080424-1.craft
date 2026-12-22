// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20080424-1.c
// tags: portable c89 needs-libc
// c-note: noinline/always_inline attributes dropped. bar's static i becomes
// c-note: file-scope bi (accessed in unsafe). int x[3][3] array parameters are
// c-note: flattened to ptr i32 element pointers (x + k*9).
var g: [48][3][3]i32 = [[[0, 0, 0], [0, 0, 0], [0, 0, 0]], ..];
var bi: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn bar(x: ptr i32, y: ptr i32) -> void {
    unsafe {
        var xb: ptr i32 = (&g[bi + 8][0][0]) as ptr i32;
        var yb: ptr i32 = (&g[bi][0][0]) as ptr i32;
        if (x != xb || y != yb) {
            abort();
        }
        bi += 1;
    }
}
fn foo(x: ptr i32) -> void {
    unsafe {
        var i: i32 = 0;
        while (i < 8) {
            var k: i32 = i + 8;
            bar(x + ((k as usize) * (9 as usize)), x + (((k - 8) as usize) * (9 as usize)));
            i += 1;
        }
    }
}
fn main() -> i32 {
    unsafe {
        foo((&g[0][0][0]) as ptr i32);
    }
    return 0;
}
