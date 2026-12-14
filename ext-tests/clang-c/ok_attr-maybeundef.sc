// source: refs/rust/src/llvm-project/clang/test/Sema/attr-maybeundef.c
// tags: sema
// review: ok
// c-note: Upstream accepts maybe_undef only on parameters (decl and type
// positions, incl. function-pointer parameters) and warns on a function,
// variables, a function-pointer variable and a typedef, with an error for
// an argument. SafeC has no maybe_undef attribute, so the rule is encoded
// as maybeundef_class(target, has_arg) -> 0 ok, 1 warn, 2 error, where
// target is 0 param, 1 function, 2 variable, 3 fn-pointer variable,
// 4 typedef. Stubs keep the parameter shapes with i32 in place of the
// char* (ptr does not lower). main added.
fn maybeundef_class(target: i32, has_arg: i32) -> i32 {
    if (has_arg != 0) { return 2; }
    if (target == 0) { return 0; }
    return 1;
}

fn f(a: i32) -> i32 { return a; }

fn h(a: i32) -> i32 { return a; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (maybeundef_class(0, 0) != 0) { bad += 1; }
    if (maybeundef_class(1, 0) != 1) { bad += 1; }
    if (maybeundef_class(2, 0) != 1) { bad += 1; }
    if (maybeundef_class(3, 0) != 1) { bad += 1; }
    if (maybeundef_class(4, 0) != 1) { bad += 1; }
    if (maybeundef_class(0, 1) != 2) { bad += 1; }
    if (f(7) != 7) { bad += 1; }
    if (h(9) != 9) { bad += 1; }
    return bad;
}
