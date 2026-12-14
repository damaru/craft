// source: refs/rust/src/llvm-project/clang/test/Sema/alloc-align-attr.c
// tags: sema attributes
// review: fixed E401 migration: 1 read-only global `j` became const
// c-note: upstream exercises the alloc_align attribute on return values and
// parameters, with warnings and errors for a non-pointer return, a bad
// parameter index, a non-integer parameter, a non-integer argument and a wrong
// argument count. SafeC has no attributes; they are dropped and each
// declaration keeps its shape. A returned or local pointer does not lower, so
// pointer return types become usize and the pointer parameter becomes
// usize-valued only via its integer argument (a c_ulonglong). The
// passthrought/alignN wrappers keep their calls. `int j` is a global i32. main
// is added for the run-mode area and returns 0.
fn test_void_alloc_align() -> void {}

fn test_ptr_alloc_align(a: c_ulonglong) -> usize {
    return a as usize;
}

const j: i32 = 0;

fn test_no_params_zero() -> usize {
    return 0;
}

fn test_no_params() -> usize {
    return 0;
}

fn test_incorrect_param_type(a: f32) -> usize {
    return 0;
}

fn test_bad_param_type() -> usize {
    return 0;
}

fn test_no_fn_proto(x: i32, y: i32) -> usize {
    return 0;
}

fn passthrought(a: i32) -> usize {
    return test_ptr_alloc_align(a as c_ulonglong);
}

fn align16() -> usize {
    return test_ptr_alloc_align(16);
}

fn align15() -> usize {
    return test_ptr_alloc_align(15);
}

fn align1073741824() -> usize {
    return test_ptr_alloc_align(8589934592);
}

fn main() -> i32 {
    test_void_alloc_align();
    passthrought(j);
    align16();
    align15();
    align1073741824();
    return 0;
}
