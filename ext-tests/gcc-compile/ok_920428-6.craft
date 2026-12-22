// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920428-6.c
// tags: portable c89
// c-note: K&R definition normalised to typed parameters (tree is a
// c-note: pointer typedef). The field named type is renamed ty
// c-note: (type is reserved). Parameter new is renamed new_t. Null
// c-note: comparisons replace the C 0 tests; all field dereferences
// c-note: are inside unsafe and sequenced through temporaries.
struct tree_s {
    ty: ptr tree_s,
    chain: ptr tree_s,
    value: ptr tree_s
}
type tree = ptr tree_s;
fn func(new_t: tree, old: tree) -> i32 {
    var cond: bool = false;
    unsafe {
        cond = ((*old).ty == null) || ((*new_t).ty == null);
    }
    if (cond) {
        var t: tree = null;
        unsafe {
            t = (*old).ty;
        }
        var tnull: bool = false;
        unsafe {
            tnull = t == null;
        }
        if (tnull) {
            unsafe {
                t = (*new_t).ty;
            }
        }
        while (true) {
            var tn: bool = false;
            unsafe {
                tn = t != null;
            }
            if (!tn) {
                break;
            }
            var hv: bool = false;
            unsafe {
                hv = (*t).value != null;
            }
            if (hv) {
                return 1;
            }
            unsafe {
                t = (*t).chain;
            }
        }
    }
    return 0;
}
