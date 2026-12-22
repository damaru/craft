// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030530-1.c
// tags: portable c89
// c-note: the forward union declaration is dropped and the struct
// c-note: is defined before the union (pointer to the later union
// c-note: type resolves); the 1-bit field lang_flag_0 becomes a
// c-note: plain c_uint; the type field and the class local are
// c-note: renamed type_v and class_v (reserved words); union reads
// c-note: are sequenced in unsafe.
struct tree_common_s {
    type_v: ptr tree_node_s,
    lang_flag_0: c_uint
}
union tree_node_s {
    common: tree_common_s
}
type tree = ptr tree_node_s;
extern "C" {
    fn bar(t: tree) -> void;
}
fn java_check_regular_methods(class_decl: tree) -> void {
    var saw_constructor: i32 = 0;
    var class_v: tree = null;
    var ct: tree = null;
    unsafe {
        ct = (*class_decl).common.type_v;
        class_v = ct;
        saw_constructor = ((*ct).common.lang_flag_0) as i32;
    }
    while (true) {
        var ct2: tree = null;
        unsafe {
            ct2 = (*class_decl).common.type_v;
        }
        if (class_v != null) {
            if (ct2 != null) {
                bar(class_v);
            }
        }
    }
}
