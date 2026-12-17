// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr27087.c
// tags: portable c89
// c-note: extern int ptbl[4]/ctbl[4] are defined var globals
// c-note: (TI-43), borrowed inside unsafe. p++/c++ and the *p/*c
// c-note: reads are inside unsafe; the returns stay inside the
// c-note: unsafe block as written.
var ptbl: [4]i32 = [0, ..];
var ctbl: [4]i32 = [0, ..];
extern "C" {
    fn g() -> void;
}
fn doViews() -> void {
    var c: ptr i32 = null;
    var p: ptr i32 = null;
    unsafe {
        c = (&ctbl[0]) as ptr i32;
        p = (&ptbl[0]) as ptr i32;
        while (true) {
            p = p + (1 as usize);
            c = c + (1 as usize);
            if ((*p) != 0) {
                if (c == p) {
                    if ((*c) != 0) {
                        return;
                    }
                } else {
                    return;
                }
            }
        }
    }
    g();
}
