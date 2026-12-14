// source: refs/rust/src/llvm-project/clang/test/Sema/overflow-behavior-function-boundary-default.c
// tags: sema
// review: ok
// c-note: upstream expects no diagnostics: passing __ob_wrap values to
// plain int/unsigned int parameters does not warn by default. SafeC has
// no __ob_wrap qualifier, so w/uw lower to plain i32/c_uint locals and
// the calls keep their shape (void -> i32 sink returning the argument).
// main added (C has none; test fn is called from main).
fn func_no_obt(x: i32) -> i32 {
    return x;
}

fn func_no_obt_unsigned(x: c_uint) -> c_uint {
    return x;
}

fn test_function_boundary_default() -> i32 {
    var bad: i32 = 0;
    var w: i32 = 42;
    var uw: c_uint = 42;
    if (func_no_obt(w) != 42) { bad += 1; }
    if (func_no_obt_unsigned(uw) != uw) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    return test_function_boundary_default();
}
