// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr44784.c
// tags: portable c99
// c-note: the 8-bit enum bit-field code is rewritten as a plain
// c-note: rtx_code field (only compared against SUBREG).
// c-note: The anonymous latticevalue enum and value struct are named.
// c-note: rtunion references the later rtx_def only through a pointer.
// c-note: The repeated ternary selecting the rtx is sequenced through
// c-note: sel each time, as in C. values/ssa_edges are var globals
// c-note: read and written inside unsafe. The parameter named
// c-note: start in C is renamed startp (start is reserved).
enum rtx_code {
    SUBREG
}
union rtunion_def {
    rtint: c_long,
    rtuint: c_ulong,
    rtx: ptr rtx_def
}
struct rtx_def {
    code: rtx_code,
    fld: [1]rtunion_def
}
type rtx = ptr rtx_def;
struct simple_bitmap_def {
    elms: [1]c_ulonglong
}
type sbitmap = ptr simple_bitmap_def;
struct df_link {
    next: ptr df_link,
    reg: rtx
}
enum latticevalue {
    UNDEFINED,
    CONSTANT,
    VARYING
}
struct value_s {
    lattice_val: latticevalue
}
var values: ptr value_s = null;
var ssa_edges: sbitmap = null;
fn defs_to_varying(startp: ptr df_link) -> void {
    var currdef: ptr df_link = startp;
    while (currdef != null) {
        var reg: rtx = null;
        unsafe {
            reg = (*currdef).reg;
        }
        var sel: rtx = null;
        var idx: c_ulong = 0;
        unsafe {
            if ((*reg).code == rtx_code.SUBREG) {
                sel = (*reg).fld[0 as usize].rtx;
            } else {
                sel = reg;
            }
            idx = (*sel).fld[0 as usize].rtuint;
        }
        var lv: latticevalue = latticevalue.UNDEFINED;
        unsafe {
            lv = values[idx as usize].lattice_val;
        }
        if (lv != latticevalue.VARYING) {
            var bitv: c_ulonglong = 0;
            unsafe {
                bitv = (1 as c_ulonglong) << ((idx % 64) as usize);
                (*ssa_edges).elms[(idx / 64) as usize] = (*ssa_edges).elms[(idx / 64) as usize] | bitv;
            }
        }
        unsafe {
            values[idx as usize].lattice_val = latticevalue.VARYING;
        }
        unsafe {
            currdef = (*currdef).next;
        }
    }
}
