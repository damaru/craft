// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr38048-2.c
// tags: portable c89 needs-libc
// c-note: the int a[][2] parameter becomes ptr [2]i32; row
// c-note: dereference and pointer arithmetic are inside unsafe.
extern "C" {
    fn abort() -> void;
}
fn inv_J(a: ptr [2]i32) -> i32 {
    var ap: ptr [2]i32 = a;
    var det: i32 = 0;
    for (var j: i32 = 0; j < 2; j += 1) {
        unsafe {
            det += (*(ap + (j as usize)))[0] + (*(ap + (j as usize)))[1];
        }
    }
    return det;
}
fn foo() -> i32 {
    var mat: [2][2]i32 = [[1, 2], [4, 8]];
    return inv_J((&mat[0]) as ptr [2]i32);
}
fn main() -> i32 {
    if (foo() != 15) {
        abort();
    }
    return 0;
}
