// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr37387.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_abort is rewritten as abort. The pointer-to-long
// c-note: cast and the *objDefs1 dereference are sequenced into
// c-note: temps inside unsafe; the nested ternary is sequenced as
// c-note: ifs.
extern "C" {
    fn abort() -> void;
}
type Int = c_long;
fn FuncMakeConsequencesPres(objDefs1: ptr Int) -> void {
    var a: c_long = 0;
    var ptrint: i32 = 0;
    unsafe {
        a = objDefs1 as c_long;
        ptrint = a as i32;
    }
    var cval: i32 = (a as i32) & 1;
    var b: i32 = 0;
    var derefv: c_long = 0;
    unsafe { derefv = *objDefs1; }
    var inner: c_long = 0;
    if (cval != 0) {
        inner = 0;
    } else {
        if ((ptrint & 2) != 0) {
            inner = 0;
        } else {
            inner = derefv;
        }
    }
    if (!(((13 as c_long) <= inner) && (b <= 0))) {
        abort();
    }
}
