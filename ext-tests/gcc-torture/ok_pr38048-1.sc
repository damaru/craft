// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr38048-1.c
// tags: portable c89 needs-libc
// c-note: int (*a)[1] becomes ptr [1]i32; dereference and pointer
// c-note: arithmetic are inside unsafe.
extern "C" {
    fn abort() -> void;
}
fn foo() -> i32 {
    var mat: [2][1]i32 = [[0], [0]];
    var a: ptr [1]i32 = (&mat[0]) as ptr [1]i32;
    var det: i32 = 0;
    mat[0][0] = 1;
    mat[1][0] = 2;
    for (var i: i32 = 0; i < 2; i += 1) {
        unsafe {
            det += (*(a + (i as usize)))[0];
        }
    }
    return det;
}
fn main() -> i32 {
    if (foo() != 3) {
        abort();
    }
    return 0;
}
