// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr110603.c
// tags: portable c89 needs-libc
// c-note: extern char a[2] has no extern-data form (TI-43), so it is a
// c-note: defined var global. size_t is usize. The "12" literal goes
// c-note: through a named str const plus raw_ptr cast to ptr const void
// c-note: inside unsafe. snprintf null buffer is a typed local.
use st = cinclude("string.h");
use io = cinclude("stdio.h");
const lit12: str = "12";
var a: [2]c_char = [0, ..];
extern "C" {
    fn bar() -> void;
}
fn foo() -> void {
    var b: c_int = 0;
    var bp: c_int = 1;
    unsafe {
        var ap: ptr c_char = (&a[0]) as ptr c_char;
        st.memcpy(ap as ptr void, raw_ptr(lit12) as ptr const void, sizeof([2]c_char));
        var np: ptr c_char = null;
        b = io.snprintf(np, 0, "%s", ap);
        bp = b;
    }
    if (bp <= 3) {
        bar();
    }
}
