// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr28776-1.c
// tags: portable c89
// c-note: the dw_fde_ref pointer typedef becomes a type alias;
// c-note: fde_table/fde_table_in_use are defined var globals
// c-note: (TI-43), read inside unsafe. &fde_table[i] and the
// c-note: separate fde_table[i].decl read are spelled through fde.
struct dw_fde_struct {
    decl: i32
}
type dw_fde_ref = ptr dw_fde_struct;
var fde_table: dw_fde_ref = null;
var fde_table_in_use: c_uint = 0;
extern "C" {
    fn tree_contains_struct_check_failed(a: i32) -> void;
}
fn output_call_frame_info() -> void {
    var n: c_uint = 0;
    unsafe {
        n = fde_table_in_use;
    }
    var i: c_uint = 0;
    while (i < n) {
        var d: i32 = 0;
        unsafe {
            var fde: dw_fde_ref = fde_table + (i as usize);
            d = (*fde).decl;
        }
        tree_contains_struct_check_failed(d);
        i = i + (1 as c_uint);
    }
}
