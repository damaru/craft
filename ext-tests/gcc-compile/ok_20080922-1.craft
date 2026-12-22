// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20080922-1.c
// tags: portable c89
// c-note: rtx/rtvec/rtunion typedefs are spelled ptr fields directly
// c-note: to avoid ordering the aliases before their targets. The
// c-note: extern operand global is given var storage. Enum members are
// c-note: qualified; the match is exhaustive over rtx_code with no
// c-note: default arm (E303). Union field reads and the operand store
// c-note: are inside unsafe. The missing return at the end of
// c-note: peephole2_insns is added as return null.
enum rtx_code {
    PARALLEL,
    SET
}
struct rtvec_def {
    num_elem: i32
}
union rtunion_def {
    rt_rtx: ptr rtx_def,
    rt_rtvec: ptr rtvec_def
}
struct rtx_def {
    fld: rtunion_def
}
var operand: ptr rtx_def = null;
fn peephole2_insns(x0: ptr rtx_def, code: rtx_code) -> ptr rtx_def {
    var res: ptr rtx_def = null;
    var ne: i32 = 0;
    match (code) {
        rtx_code.SET => {
            unsafe {
                operand = (*x0).fld.rt_rtx;
                res = operand;
            }
            return res;
        }
        rtx_code.PARALLEL => {
            unsafe {
                var vec: ptr rtvec_def = (*x0).fld.rt_rtvec;
                ne = (*vec).num_elem;
            }
            if (ne == 2) {
                return null;
            }
        }
    }
    return null;
}
