// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr26833.c
// tags: portable c89
// c-note: num_info is a var parameter (the loop decrements it). The
// c-note: for headers whose conditions dereference num_operands /
// c-note: index operands are sequenced as while loops with explicit
// c-note: break tests; operands[i] & 0x1 is read inside unsafe.
fn yasm_lc3b__parse_insn(var num_info: i32, num_operands: ptr i32, operands: ptr i32, op: i32) -> void {
    var found: i32 = 0;
    while ((num_info > 0) && (found == 0)) {
        var mismatch: i32 = 0;
        var i: i32 = 0;
        while (true) {
            var nops: i32 = 0;
            unsafe {
                nops = *num_operands;
            }
            if (!(((op != 0) && (i < nops)) && (mismatch == 0))) {
                break;
            }
            var ov: i32 = 0;
            unsafe {
                ov = operands[i];
            }
            if ((ov & 1) == 0) {
                mismatch = 1;
            }
            if (mismatch != 0) {
                break;
            }
            i += 1;
        }
        if (mismatch == 0) {
            found = 1;
        }
        num_info -= 1;
    }
}
