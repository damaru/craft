// source: refs/rust/src/llvm-project/clang/test/Sema/ext-typecheck-comparison-of-pointer-integer.c
// tags: sema
// review: ok
// c-note: upstream warns (in one configuration) about comparing an int with an
// int *; the other configuration is clean. SafeC cannot compare an i32 with a
// ptr i32 (E300), and ptr locals do not lower, so the pointer is an integer
// descriptor and the comparison is the same != as in C. main is added for the
// run-mode area.
fn test_ext_typecheck_comparison_of_pointer_integer(integer: i32, pointer: i32) -> i32 {
    if (integer != pointer) {
        return 1;
    }
    return 0;
}

fn main() -> i32 {
    return test_ext_typecheck_comparison_of_pointer_integer(0, 1) - 1;
}
