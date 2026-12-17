// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/BUG13.c
// tags: portable c89
// c-note: K&R definition normalised; register and static are
// c-note: dropped. The 8/8/1/1-bit bit-fields become plain c_uint
// c-note: fields (they are only tested for zero and set to 1; no
// c-note: layout dependence). Field accesses through the pointer
// c-note: are inside unsafe. The C function falls off the end; a
// c-note: return 0 is added.
struct tree_common {
    uid: i32,
    code: c_uint,
    code2: c_uint,
    external_attr: c_uint,
    public_attr: c_uint
}
fn duplicate_decls(x: ptr tree_common) -> i32 {
    unsafe {
        if ((*x).external_attr != (0 as c_uint)) {
            if ((*x).code != (0 as c_uint)) {
                if ((*x).code2 != (0 as c_uint)) {
                    (*x).public_attr = 1 as c_uint;
                }
            }
        }
    }
    return 0;
}
