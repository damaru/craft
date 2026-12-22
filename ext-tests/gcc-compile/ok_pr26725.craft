// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr26725.c
// tags: portable c89
// c-note: the anonymous struct gets the name num_s; numptr is a var
// c-note: global read inside unsafe. The comma-operator while
// c-note: condition and the (void)(*tmp ? 0 : notice(x)) are sequenced
// c-note: as explicit test-and-break / test-and-call steps.
struct num_s {
    num: c_uint
}
var numptr: ptr num_s = null;
extern "C" {
    fn notice(x: i32) -> void;
    fn doit(tmp: ptr c_uint) -> void;
}
fn rewrite_finalize_block(x: i32) -> void {
    var tmp: ptr c_uint = null;
    while (true) {
        unsafe {
            if (numptr != null) {
                tmp = (&((*numptr).num)) as ptr c_uint;
            } else {
                tmp = null;
            }
        }
        var tv: c_uint = 0;
        unsafe {
            if (tmp != null) {
                tv = *tmp;
            }
        }
        if (!((tv as i32) > 0)) {
            break;
        }
        unsafe {
            if (numptr != null) {
                tmp = (&((*numptr).num)) as ptr c_uint;
            } else {
                tmp = null;
            }
        }
        var tv2: c_uint = 0;
        unsafe {
            tv2 = *tmp;
        }
        if (tv2 == (0 as c_uint)) {
            notice(x);
        }
        doit(tmp);
    }
}
