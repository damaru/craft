// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040309-1.c
// tags: portable c89
// c-note: dg -std=gnu89 line dropped. K&R parameter declaration
// c-note: normalized to a typed fn parameter. default_tupleseps kept
// c-note: as a const str; when selected it is materialized into a
// c-note: local c_char array whose first element is taken (the local
// c-note: outlives the loop body uses here in check mode). bar takes
// c-note: the char value, as at the C call site.
extern "C" {
    fn bar(c: c_char) -> void;
}
const default_tupleseps: str = ", \t";
fn fubar(tupleseps: ptr const c_char) -> void {
    var kp: ptr c_char = null;
    var sp: ptr c_char = null;
    var septmp: ptr const c_char = null;
    var tseplist: ptr const c_char = null;
    var defarr: [3]c_char = [',' as c_char, ' ' as c_char, '\t' as c_char];
    if (tupleseps != null) {
        tseplist = tupleseps;
    } else {
        tseplist = (&defarr[0]) as ptr const c_char;
    }
    while (kp != null) {
        var tc: c_char = 0 as c_char;
        unsafe {
            tc = *tseplist;
        }
        if (tc != (0 as c_char)) {
            septmp = tseplist;
        }
        var sc: c_char = 0 as c_char;
        unsafe {
            sc = *septmp;
        }
        bar(sc);
        var kc: c_char = 0 as c_char;
        unsafe {
            tc = *tseplist;
            kc = *kp;
        }
        if (tc != (0 as c_char)) {
            if (kc != (0 as c_char)) {
            }
        }
    }
}
