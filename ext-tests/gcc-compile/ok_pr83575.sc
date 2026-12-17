// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr83575.c
// tags: portable c89
// c-note: the gotos into the loop bodies (gq and ob) are kept inside
// c-note: unsafe, where goto checks; ++be is spelled be += 1.
var tw: i32 = 0;
var be: i32 = 0;
fn fp() -> void {
    unsafe {
        if (tw == 0) {
            goto gq;
        } else if (be == 0) {
            goto ob;
        } else {
            return;
        }
        while (true) {
            if (tw < 1) {
                while (tw < 1) {
                    gq: tw = 0;
                }
                while (be < 1) {
                    ob: tw = 0;
                }
                while (be < 1) {
                    be += 1;
                }
            }
        }
    }
}
