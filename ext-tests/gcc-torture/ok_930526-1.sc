// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930526-1.c
// tags: portable c89 needs-libc
// c-note: the inline qualifier is dropped; int *p[25] becomes a
// c-note: [25]ptr i32 array and the m + x * i row pointers are computed
// c-note: from &m[0] inside unsafe; p[1][0] indexes through the stored
// c-note: pointer inside unsafe.
extern "C" {
    fn exit(status: c_int) -> void;
}
fn f(x: i32) -> void {
    var p: [25]ptr i32 = [null, ..];
    var m: [175]i32 = [0, ..];
    for (var i: i32 = 0; i < 25; i += 1) {
        unsafe {
            p[i as usize] = ((&m[0]) as ptr i32) + (x * i);
        }
    }
    unsafe {
        p[1][0 as usize] = 0;
    }
}
fn main() -> i32 {
    f(7);
    exit(0);
    return 0;
}
