// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030703-1.c
// tags: portable c89
// c-note: the boolean index terms are sequenced as i32 offsets;
// c-note: the pointer arithmetic is inside unsafe.
extern "C" {
    fn SAD_Block(p: ptr i32) -> i32;
}
fn MBMotionEstimation(act_block: ptr i32, block: i32) -> void {
    var c1: i32 = ((block == 1) || (block == 3)) as i32;
    var c2: i32 = ((block == 2) || (block == 3)) as i32;
    var off: i32 = 8 * c1 + 8 * c2;
    var p: ptr i32 = null;
    unsafe {
        p = act_block + (off as usize);
    }
    SAD_Block(p);
}
