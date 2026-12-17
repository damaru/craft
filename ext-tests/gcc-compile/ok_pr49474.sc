// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr49474.c
// tags: portable c89 gcc-ext
// c-note: the __builtin_expect/__builtin_unreachable condition is
// c-note: dropped (no retained code effect). return lst is added
// c-note: where C falls through after the assignment. Field reads
// c-note: and the next store are inside unsafe.
struct gfc_formal_arglist {
    next: ptr gfc_formal_arglist
}
type gfc_actual_arglist = gfc_formal_arglist;
fn update_arglist_pass(var lst: ptr gfc_actual_arglist, po: i32, argpos: c_uint, name: ptr const c_char) -> ptr gfc_actual_arglist {
    if (argpos == (1 as c_uint)) {
        return null;
    }
    if (lst != null) {
        var nx: ptr gfc_actual_arglist = null;
        unsafe {
            nx = (*lst).next;
        }
        var rec: ptr gfc_actual_arglist = update_arglist_pass(nx, po, argpos - (1 as c_uint), name);
        unsafe {
            (*lst).next = rec;
        }
    } else {
        var nullp: ptr gfc_actual_arglist = null;
        lst = update_arglist_pass(nullp, po, argpos - (1 as c_uint), name);
    }
    return lst;
}
