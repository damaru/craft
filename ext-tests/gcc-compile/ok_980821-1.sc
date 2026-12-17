// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/980821-1.c
// tags: portable c89
// c-note: the __int32_t typedef becomes i32. switch fall-through from
// c-note: case 2 into case 3 repeats the loop body in the case 2 arm.
// c-note: The definition falls off the end in C; a return 0 is added.
fn __kernel_rem_pio2(prec: i32) -> i32 {
    var i: i32 = 0;
    var jz: i32 = 0;
    var fw: f64 = 0.0;
    var fq: [20]f64 = [0.0, ..];
    match (prec) {
        2 => {
            fw = 0.0;
            i = jz;
            while (i > 0) {
                fw = fq[i - 1] + fq[i];
                fq[i - 1] = fw;
                i = i - 1;
            }
        }
        3 => {
            i = jz;
            while (i > 0) {
                fw = fq[i - 1] + fq[i];
                fq[i - 1] = fw;
                i = i - 1;
            }
        }
        default => {
        }
    }
    return 0;
}
