// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr72749.c
// tags: portable c89
// c-note: The dg -fsched2-use-superblocks option has no check-mode
// c-note: effect and is dropped. The global named as is renamed as_v
// c-note: (as is the cast operator). The label and goto are kept
// c-note: inside unsafe; goto yj jumps into the dead if block loop
// c-note: exactly as in C. ++(*x4) is the for step, sequenced at the
// c-note: end of the loop body. x4 is a var parameter because the body
// c-note: assigns it and steps through it. The uninitialised pv is
// c-note: zero-initialised.
var as_v: i32 = 0;
fn ji(var x4: ptr i32) -> void {
    unsafe {
        if (false) {
            var pv: c_uint = 0 as c_uint;
            while (as_v < 0) {
                *x4 = 0;
                while (*x4 < 1) {
                    yj: ;
                    x4 = ((&pv) as ptr i32);
                    *x4 = (*x4 + 1);
                }
                as_v = (as_v + 1);
            }
        }
        goto yj;
    }
}
