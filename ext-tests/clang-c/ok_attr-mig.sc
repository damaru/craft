// source: refs/rust/src/llvm-project/clang/test/Sema/attr-mig.c
// tags: sema
// review: ok
// c-note: Upstream warns for mig_server_routine on a variable and on
// void/int-returning functions, accepts it on kern_return_t (int)
// declarations, a forward declaration and definitions, and errors on
// mig_server_routine(123). SafeC has no mig attribute, so the rule is
// encoded as mig_class(target, ret_kind, has_arg) -> 0 ok, 1 warn,
// 2 error, where target is 0 function / 1 variable and ret_kind is
// 0 kern_return_t, 1 void, 2 int. bar_definition/bar_forward are kept
// as returning-KERN_SUCCESS stubs (KERN_SUCCESS is const 0). main added.
fn mig_class(target: i32, ret_kind: i32, has_arg: i32) -> i32 {
    if (has_arg != 0) { return 2; }
    if (target != 0) { return 1; }
    if (ret_kind != 0) { return 1; }
    return 0;
}

fn bar_definition() -> i32 { return 0; }
fn bar_forward() -> i32 { return 0; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (mig_class(1, 0, 0) != 1) { bad += 1; }
    if (mig_class(0, 1, 0) != 1) { bad += 1; }
    if (mig_class(0, 2, 0) != 1) { bad += 1; }
    if (mig_class(0, 0, 0) != 0) { bad += 1; }
    if (mig_class(0, 0, 0) != 0) { bad += 1; }
    if (mig_class(0, 0, 1) != 2) { bad += 1; }
    if (bar_definition() != 0) { bad += 1; }
    if (bar_forward() != 0) { bad += 1; }
    return bad;
}
