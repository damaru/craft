// source: refs/tinycc/tests/tests2/92_enum_bitfield.c
// tags: portable c89 needs-libc
// c-note: the enum :8 bit-field becomes a plain i32 field (the value
// c-note: 152 is not a tree_code member, so an enum-typed field
// c-note: would need a rejected int-to-enum cast, TI-18) holding
// c-note: the 8-bit-masked value. Field type renamed typ.
use io = cinclude("stdio.h");

enum tree_code { SOME_CODE = 148, LAST_AND_UNUSED_TREE_CODE }
enum c_tree_code { C_DUMMY_TREE_CODE = 149, STMT_EXPR, LAST_C_TREE_CODE }
enum cplus_tree_code { CP_DUMMY_TREE_CODE = 151, AMBIG_CONV, LAST_CPLUS_TREE_CODE }
struct tree_common { chain: ptr tree_node, typ: ptr tree_node, code: i32, side_effects_flag: c_uint }
union tree_node { common: tree_common }
fn blah() -> i32 {
    return 0;
}
fn convert_like_real(convs: ptr tree_node) -> i32 {
    var code: i32 = 0;
    unsafe { code = (*convs).common.code; }
    match (code) {
        152 => { return blah(); }
        default => { }
    }
    io.printf("unsigned enum bit-fields broken\n");
    return 0;
}
fn main() -> i32 {
    var convs: tree_node = tree_node { common: tree_common { chain: null, typ: null, code: 0, side_effects_flag: 0 as c_uint } };
    unsafe { convs.common.code = 152; }
    var r: i32 = convert_like_real((&convs) as ptr tree_node);
    return 0;
}
