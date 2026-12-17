// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr39845.c
// tags: portable c89 gcc-ext
// c-note: the dg -fno-short-enums option line is dropped. The enum
// c-note: and unsigned bit-fields become plain fields; their widths
// c-note: are never observed (only the values are read/switched on).
// c-note: __extension__ is dropped. tree is a pointer alias to the
// c-note: union defined below; the operands field and the val local
// c-note: spell ptr tree_node inline (the alias form hits a finite-
// c-note: size cycle check). Field reads are inside unsafe.
enum tree_code {
    EXCESS_PRECISION_EXPR
}
enum built_in_function {
    BUILT_IN_ACOS,
    BUILT_IN_FPCLASSIFY,
    BUILT_IN_ISFINITE
}
type tree = ptr tree_node;
struct tree_base {
    code: tree_code,
    side_effects_flag: c_uint
}
struct tree_exp {
    operands: [1]ptr tree_node
}
struct tree_function_decl {
    function_code: built_in_function,
    static_ctor_flag: c_uint
}
union tree_node {
    base: tree_base,
    function_decl: tree_function_decl,
    exp: tree_exp
}
fn convert_arguments(fundecl: tree) -> tree {
    var val: ptr tree_node = null;
    var parmnum: c_uint = 0;
    var type_generic_remove_excess_precision: c_uchar = 0;
    var fc: built_in_function = built_in_function.BUILT_IN_ACOS;
    unsafe {
        fc = (*fundecl).function_decl.function_code;
    }
    match (fc) {
        built_in_function.BUILT_IN_ISFINITE | built_in_function.BUILT_IN_FPCLASSIFY => { type_generic_remove_excess_precision = 1; }
        default => { }
    }
    while (true) {
        var cond: bool = false;
        unsafe {
            var code0: tree_code = (*val).base.code;
            cond = (code0 == tree_code.EXCESS_PRECISION_EXPR) && (type_generic_remove_excess_precision == (0 as c_uchar));
        }
        if (cond) {
            unsafe {
                val = (*val).exp.operands[0 as usize];
            }
        }
        parmnum += 1;
    }
}
fn build_function_call_vec(function: tree) -> tree {
    return convert_arguments(function);
}
