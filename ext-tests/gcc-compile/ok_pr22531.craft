// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr22531.c
// tags: portable c89
struct dw_cfi_oprnd_struct {
    reg: c_ulong
}
type dw_cfa_location = dw_cfi_oprnd_struct;
fn def_cfa_1() -> void {
    var loc: dw_cfa_location = dw_cfi_oprnd_struct { reg: 0 };
    loc.reg = loc.reg;
}
