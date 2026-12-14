// source: refs/rust/src/llvm-project/clang/test/Sema/attr-callback-broken.c
// tags: sema
// review: fixed too_many_args_1/2 kept the C param list (extra invented a: dropped)
// c-note: upstream (-verify) is a 75-line matrix of 44 malformed
// __attribute__((callback(...))) declarations in the taken (no HAS_THIS)
// branch, in these dimensions: no callee (callback()), callee index
// too-many/too-few argument indices, indices out of bounds (-1/-2,
// beyond the parameter list, position 2 vs a variadic prototype),
// multiple callback attributes, index 0 / this referencing the implicit
// this, variadic callees (including the __ / -1 self-arg spellings),
// varargs with 6/5 specified indices against 1/3 expected, and unknown
// parameter names (cb/ab). The first 22 cases use numeric indices; the
// last 22 repeat them with named parameters (callback/a/this/__). Two
// further lines are the HAS_THIS-branch duplicates of oob_args_0 and
// oob_args_0b, not taken here. SafeC has no callback attribute, so each
// function becomes a plain fn with the same typed parameters
// (function-pointer parameters become i32 descriptors; int a/float b/
// double c keep their types) and an empty body, keeping the function's
// name and signature shape. main is added for run mode; the C test has
// none.
fn no_callee(callback: i32) -> void { }
fn too_many_args_1(callback: i32) -> void { }
fn too_many_args_2(callback: i32) -> void { }
fn too_many_args_3(callback: i32, a: i32) -> void { }
fn too_few_args_1(callback: i32, a: i32) -> void { }
fn too_few_args_2(callback: i32) -> void { }
fn too_few_args_3(callback: i32) -> void { }
fn oob_args_1(callback: i32) -> void { }
fn oob_args_2(callback: i32) -> void { }
fn oob_args_3(callback: i32, a: i32) -> void { }
fn oob_args_4(callback: i32, a: i32) -> void { }
fn oob_args_5(callback: i32, a: i32) -> void { }
fn oob_args_6(callback: i32) -> void { }
fn multiple_cb_1(callback: i32) -> void { }
fn multiple_cb_2(callback1: i32, callback2: i32) -> void { }
fn oob_args_0(callback: i32) -> void { }
fn no_this_1(callback: i32) -> void { }
fn no_this_2(callback: i32) -> void { }
fn vararg_cb_1(callback: i32) -> void { }
fn vararg_cb_2(callback: i32, a: i32) -> void { }
fn varargs_1(callback: i32, a: i32, b: f32, c: f64) -> void { }
fn varargs_2(callback: i32, a: i32, b: f32, c: f64) -> void { }
fn self_arg_1(callback: i32) -> void { }
fn self_arg_2(callback: i32) -> void { }
fn unknown_name1(callback: i32) -> void { }
fn unknown_name2(cb: i32, a: i32) -> void { }
fn too_many_args_1b(callback: i32) -> void { }
fn too_many_args_2b(callback: i32) -> void { }
fn too_many_args_3b(callback: i32, a: i32) -> void { }
fn too_few_args_1b(callback: i32, a: i32) -> void { }
fn too_few_args_2b(callback: i32) -> void { }
fn too_few_args_3b(callback: i32) -> void { }
fn oob_args_1b(callback: i32) -> void { }
fn multiple_cb_1b(callback: i32) -> void { }
fn multiple_cb_2b(callback1: i32, callback2: i32) -> void { }
fn oob_args_0b(callback: i32) -> void { }
fn no_this_1b(callback: i32) -> void { }
fn no_this_2b(callback: i32) -> void { }
fn vararg_cb_1b(callback: i32) -> void { }
fn vararg_cb_2b(callback: i32, a: i32) -> void { }
fn varargs_1b(callback: i32, a: i32, b: f32, c: f64) -> void { }
fn varargs_2b(callback: i32, a: i32, b: f32, c: f64) -> void { }
fn self_arg_1b(callback: i32) -> void { }
fn self_arg_2b(callback: i32) -> void { }

fn main() -> i32 {
    no_callee(0);
    too_many_args_1(0);
    too_many_args_2(0);
    too_many_args_3(0, 0);
    too_few_args_1(0, 0);
    too_few_args_2(0);
    too_few_args_3(0);
    oob_args_1(0);
    oob_args_2(0);
    oob_args_3(0, 0);
    oob_args_4(0, 0);
    oob_args_5(0, 0);
    oob_args_6(0);
    multiple_cb_1(0);
    multiple_cb_2(0, 0);
    oob_args_0(0);
    no_this_1(0);
    no_this_2(0);
    vararg_cb_1(0);
    vararg_cb_2(0, 0);
    varargs_1(0, 0, 0.0, 0.0);
    varargs_2(0, 0, 0.0, 0.0);
    self_arg_1(0);
    self_arg_2(0);
    unknown_name1(0);
    unknown_name2(0, 0);
    too_many_args_1b(0);
    too_many_args_2b(0);
    too_many_args_3b(0, 0);
    too_few_args_1b(0, 0);
    too_few_args_2b(0);
    too_few_args_3b(0);
    oob_args_1b(0);
    multiple_cb_1b(0);
    multiple_cb_2b(0, 0);
    oob_args_0b(0);
    no_this_1b(0);
    no_this_2b(0);
    vararg_cb_1b(0);
    vararg_cb_2b(0, 0);
    varargs_1b(0, 0, 0.0, 0.0);
    varargs_2b(0, 0, 0.0, 0.0);
    self_arg_1b(0);
    self_arg_2b(0);
    return 0;
}
