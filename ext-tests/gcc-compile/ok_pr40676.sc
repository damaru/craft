// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr40676.c
// tags: portable c89
// c-note: f1/f2/f3 have unspecified-argument prototypes in C and are
// c-note: declared in an extern block with the arguments actually
// c-note: passed. XWCHAR is c_ushort. The pointer difference s - str
// c-note: is computed through usize casts inside unsafe. The global
// c-note: xmsih is read/written inside unsafe.
type XWCHAR = c_ushort;
var xmsih: i32 = 0;
extern "C" {
    fn f1() -> i32;
    fn f2(p: ptr void) -> i32;
    fn f3(x: i32) -> ptr void;
}
fn xstrlenW(strv: ptr const XWCHAR) -> c_uint {
    var s: ptr const XWCHAR = strv;
    while (true) {
        var ch: XWCHAR = 0;
        unsafe {
            ch = *s;
        }
        if (ch == (0 as XWCHAR)) {
            break;
        }
        unsafe {
            s = s + 1;
        }
    }
    var diff: c_uint = 0;
    unsafe {
        diff = ((s as usize) - (strv as usize)) as c_uint;
    }
    return diff;
}
fn msi_dialog_register_class() -> i32 {
    var cls: i32 = 0;
    var cp: ptr void = null;
    unsafe {
        cp = (&cls) as ptr void;
    }
    if (f2(cp) == 0) {
        return 0;
    }
    if (f2(cp) == 0) {
        return 0;
    }
    var v1: i32 = f1();
    unsafe {
        xmsih = v1;
    }
    var xv: i32 = 0;
    unsafe {
        xv = xmsih;
    }
    if (xv == 0) {
        return 0;
    }
    return 1;
}
fn xmsi_dialog_create(szDialogName: ptr const XWCHAR) -> ptr void {
    var r: i32 = msi_dialog_register_class();
    var len: c_uint = xstrlenW(szDialogName);
    return f3(len as i32);
}
