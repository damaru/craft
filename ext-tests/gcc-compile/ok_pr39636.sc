// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr39636.c
// tags: portable c89
// c-note: calc_dx2dx is declared in an extern block. The rvec array
// c-note: parameter is spelled ptr rvec; x[i] is reached by pointer
// c-note: arithmetic inside unsafe and its first element is passed.
type real_t = f32;
type rvec = [3]real_t;
extern "C" {
    fn calc_dx2dx(a: ptr f32, b: ptr f32) -> void;
}
fn phi_sr(nj: i32, x: ptr rvec, k: i32) -> void {
    for (var i: i32 = 0; i < (nj - 1); i += 1) {
        for (var j: i32 = (i + 1); j < nj; j += 1) {
            if (k != 0) {
                unsafe {
                    var rowi: ptr rvec = x + (i as usize);
                    var rowj: ptr rvec = x + (j as usize);
                    calc_dx2dx((&(*rowi)[0]) as ptr f32, (&(*rowj)[0]) as ptr f32);
                }
            }
        }
    }
}
