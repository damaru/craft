// source: refs/rust/src/llvm-project/clang/test/Parser/c2x-func-prototype.c
// tags: parser c2x
// review: fixed the var-global fn-pointer read goes through a local inside
// unsafe (ISS-173 gates a var-global read; `const` of a fn-pointer value is
// E511 "no compile-time value"; `unsafe { expr }` is E600-slice, ISS-182)
// c-note: upstream is -verify for C23: the K&R identifier-list definition
// `void ident_list(a) int a; {}` is the expected-error case ("expected ';'
// after top level declarator", "unknown type name 'a'", "expected identifier
// or '('"), so as an ok_ file it becomes the well-formed prototype-shaped
// definition `fn ident_list(a: i32) -> void` (the K&R `int a;` parameter
// kept, identifier-list spelling dropped). The surviving empty-parameter
// shapes keep their form: `void no_param_decl();` and
// `void no_param_defn() {}` become zero-parameter fns (SafeC `()` already
// means `(void)`), `void (*var_of_type_with_no_param)();` becomes a global
// `() -> void` fn-pointer var initialised with no_param_defn (local/global
// ptr does not lower, and a fn pointer is not a ptr here), and
// `typedef void fn();` becomes the type alias fn_ty (fn is a SafeC keyword).
// main is added (the C test has none) and calls the kept shapes.
type fn_ty = () -> void;

fn ident_list(a: i32) -> void {
    if (a == 9999) { }
}

fn no_param_decl() -> void {
}

fn no_param_defn() -> void {
}

var var_of_type_with_no_param: () -> void = no_param_defn;

fn main() -> i32 {
    var bad: i32 = 0;
    ident_list(7);
    no_param_decl();
    no_param_defn();
    var fpcb: () -> void = no_param_defn;
    unsafe { fpcb = var_of_type_with_no_param; }
    fpcb();
    var aliased: fn_ty = no_param_decl;
    aliased();
    return bad;
}
