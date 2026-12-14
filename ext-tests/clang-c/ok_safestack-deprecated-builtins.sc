// source: refs/rust/src/llvm-project/clang/test/Sema/safestack-deprecated-builtins.c
// tags: sema
// review: ok
// c-note: upstream expects only deprecation warnings on the four
// __builtin___get_unsafe_stack_* calls (use the __safestack_* spellings
// instead); SafeC has no safestack builtins and no such warnings, so each
// builtin becomes a stub fn returning a distinct i32 descriptor and each
// test_* keeps its upstream name returning that descriptor. void*
// results become i32 because local/global ptr does not lower (use
// integers). main is added (the C test has none) and checks the four
// descriptors are the stub values.
fn get_unsafe_stack_bottom() -> i32 { return 100; }
fn get_unsafe_stack_top() -> i32 { return 101; }
fn get_unsafe_stack_ptr() -> i32 { return 102; }
fn get_unsafe_stack_start() -> i32 { return 103; }

fn test_bottom() -> i32 { return get_unsafe_stack_bottom(); }
fn test_top() -> i32 { return get_unsafe_stack_top(); }
fn test_ptr() -> i32 { return get_unsafe_stack_ptr(); }
fn test_start() -> i32 { return get_unsafe_stack_start(); }

fn main() -> i32 {
    if (test_bottom() != 100) { return 1; }
    if (test_top() != 101) { return 2; }
    if (test_ptr() != 102) { return 3; }
    if (test_start() != 103) { return 4; }
    return 0;
}
