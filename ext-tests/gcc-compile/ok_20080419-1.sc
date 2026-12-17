// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20080419-1.c
// tags: portable c89
// c-note: f() is declared extern "C" returning ptr void and cast to
// c-note: ptr c_char inside unsafe. The pointer-ordering loop
// c-note: q < p + 10 and the stepping are inside unsafe; q is seeded
// c-note: from p as in C.
extern "C" {
    fn f() -> ptr void;
}
fn dmi_scan_machine() -> void {
    var p: ptr c_char = null;
    var q: ptr c_char = null;
    unsafe {
        p = f() as ptr c_char;
        q = p;
        while (q < p + 10) {
            q = q + 1;
        }
    }
}
