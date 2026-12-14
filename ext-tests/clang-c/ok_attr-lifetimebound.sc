// source: refs/rust/src/llvm-project/clang/test/Sema/attr-lifetimebound.c
// tags: sema c23
// review: fixed E401 migration: 1 read-only global `attr_on_pointee` became const; 2 accesses wrapped in the statement form `unsafe { ... }`; var globals `attr_on_var`, `func_ptr` kept mutable
// c-note: upstream expects errors for lifetimebound on a void-returning
// function, with an argument, and on a variable, pointee and function
// pointer. SafeC has no lifetimebound attribute, so all attributes are
// dropped and the declarations are kept in their well-formed shape.
// Pointers do not lower through the emitter yet (E600-slice) and a null
// does not lower as a ptr argument, so every int* becomes i32: the
// ptr_param / ptr_param_gnu declarations become i32-parameter, i32-return
// fns, ptr_param_redecl keeps its shape with the definition returning its
// parameter, void_return keeps its parameter, attr_with_arg keeps its
// parameter, and the variables attr_on_var (int), attr_on_pointee and
// the function pointer (type (i32) -> i32) become plain item-level vars
// (`func_ptr` is the SafeC spelling of a function-pointer variable, kept
// with a matching fn). main is added for the run-mode area; the C test is
// -fsyntax-only and has no main.
fn ptr_param(param: i32) -> i32 {
    return param;
}

fn ptr_param_gnu(param: i32) -> i32 {
    return param;
}

fn ptr_param_redecl(param: i32) -> i32 {
    return param;
}

fn ptr_param_redecl_gnu(param: i32) -> i32 {
    return param;
}

fn void_return(param: i32) -> void {}

fn void_return_gnu(param: i32) -> void {}

fn attr_with_arg(param: i32) -> i32 {
    return param;
}

fn attr_with_arg_gnu(param: i32) -> i32 {
    return param;
}

var attr_on_var: i32 = 0;

const attr_on_pointee: i32 = 0;

fn id_fn(x: i32) -> i32 {
    return x;
}

var func_ptr: (i32) -> i32 = id_fn;

fn main() -> i32 {
    void_return(0);
    void_return_gnu(0);
    unsafe { attr_on_var = ptr_param(1) + ptr_param_gnu(2) + ptr_param_redecl(3)
        + ptr_param_redecl_gnu(4) + attr_with_arg(5) + attr_with_arg_gnu(6)
        + attr_on_pointee + func_ptr(7); }
    unsafe { return attr_on_var - 28; }
}
