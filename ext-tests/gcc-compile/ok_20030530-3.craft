// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030530-3.c
// tags: portable c89 gcc-ext
// c-note: the K&R parameter declaration is normalised; the GNU
// c-note: statement expression ({olddecl;}) is dropped (it is just
// c-note: olddecl); the 1-bit field becomes a plain c_uint; the
// c-note: missing return on the fall-off path becomes return 0.
struct tree_decl_s {
    in_system_header_flag: c_uint
}
union tree_node_s {
    decl: tree_decl_s
}
type tree = ptr tree_node_s;
fn redeclaration_error_message(olddecl: tree) -> i32 {
    var flag: c_uint = 0;
    unsafe {
        flag = (*olddecl).decl.in_system_header_flag;
    }
    if (flag != (0 as c_uint)) {
    }
    return 0;
}
