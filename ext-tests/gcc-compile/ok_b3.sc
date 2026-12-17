// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/b3.c
// tags: portable c89
// c-note: K&R parameter declarations are normalised to typed SafeC
// c-note: parameters; register is dropped. The 9/7-bit bit-fields
// c-note: become plain c_uint fields (only code2 is read, and no
// c-note: layout or sizeof dependence).
struct tree_common {
    code: c_uint,
    code2: c_uint
}
fn duplicate_decls(x: tree_common) -> i32 {
    return x.code2 as i32;
}
