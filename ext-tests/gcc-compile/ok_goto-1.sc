// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/goto-1.c
// tags: portable c89
// c-note: The do-while (0) is rewritten as while (true) with an
// c-note: unconditional break at the end of the body; the gotos
// c-note: and labels are kept form-for-form inside unsafe (goto
// c-note: L2 skips to the end of the loop body, goto L1 then jumps
// c-note: back into the dead if block).

fn f() -> void {
    unsafe {
        while (true) {
            if (false) {
                L1:;
            } else {
                goto L2;
            }
            L2:;
            break;
        }
        goto L1;
    }
}
