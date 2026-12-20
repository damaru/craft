// source: refs/c-testsuite/tests/single-exec/00218.c
// tags: portable c89
// review: ok
// c-note: the 8-bit bit-field of enum type becomes a c_uchar field and the
// 1-bit flag a c_uint field, since SafeC has no bit-fields; the enum
// discriminants that name another enum's member are written as the integers
// they evaluate to; the field named type is a SafeC reserved word, renamed
// to typeField; the typedef tree becomes the pointer type ptr tree_node at
// the parameter, since the alias does not dereference as C's does; the
// switch on the cast enum value matches the stored integer, since SafeC
// cannot cast an integer to an enum or use a variant pattern on c_uchar;
// AMBIG_CONV is 152, which fits the 8 bits zero-extended, so the case
// matches and nothing is printed, as in C; convert_like_real has no return
// after the printf in C, so the translation returns 0
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
enum tree_code { SomeCode = 148, LastAndUnusedTreeCode }
enum c_tree_code { C_DUMMY_TREE_CODE = 149, STMT_EXPR = 150, LAST_C_TREE_CODE = 151 }
enum cplus_tree_code { CP_DUMMY_TREE_CODE = 151, AMBIG_CONV = 152, LAST_CPLUS_TREE_CODE = 153 }
struct tree_common { chain: ptr tree_node, typeField: ptr tree_node, code: c_uchar, side_effects_flag: c_uint }
union tree_node { common: tree_common }
fn blah() -> i32 {
    return 0;
}
fn convert_like_real(convs: ptr tree_node) -> i32 { unsafe {
    match (*convs).common.code {
        152 => {
            return blah();
        }
        default => { }
    }
    var r1: c_int = printf("unsigned enum bit-fields broken\n");
    return 0;
} }
fn main() -> i32 {
    var convs: tree_node = tree_node { };
    var code: c_uchar = cplus_tree_code.AMBIG_CONV as c_uchar;
    convs.common.code = code;
    return convert_like_real((&convs) as ptr tree_node);
}