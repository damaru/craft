// source: refs/rust/src/llvm-project/clang/test/Sema/c2x-func-prototype.c
// tags: sema c2x
// review: ok
// c-note: upstream (-verify -std=c2x) is an expected-error matrix for C23
// empty-parameter declarations: func(1,2,3) ("too many arguments, expected
// 0, have 3"), call_me(1,2,3) through `typedef void (*fp)();`, storing
// other_func (int)->void in fp ("incompatible function pointer types"),
// and the conflicting redeclarations redecl1()/redecl1(int) and
// redecl2(int)/redecl2() ("conflicting types"). An ok_ file must check
// clean, so each error shape becomes its well-formed counterpart keeping
// the original names and shapes: func and the () prototypes stay
// zero-parameter void fns, the fp typedef becomes the type alias
// `type fp = () -> void` (a fn-pointer type, not a ptr -- local/global ptr
// and most derefs do not lower), call_me = func keeps the assignment and
// the indirect call drops to call_me() with no arguments, the too-many-
// arguments calls and the incompatible nope = other_func store are dropped
// (other_func keeps its (i32)->void shape as a plain fn), and each
// conflicting redeclaration pair splits into two distinct fns
// (redecl1/redecl1_i and redecl2_i/redecl2) since SafeC has no overloading.
// main is added (the C test has none; `call` is renamed call_proto only if
// needed) and exercises the kept shapes.
type fp = () -> void;

fn func() -> void {
}

fn other_func(i: i32) -> void {
    if (i == 9999) { }
}

fn call() -> i32 {
    var bad: i32 = 0;
    var call_me: fp = func;
    call_me();
    if (bad != 0) { bad += 1; }
    return bad;
}

fn redecl1() -> void {
}

fn redecl1_i(i: i32) -> void {
    if (i == 9999) { }
}

fn redecl2_i(i: i32) -> void {
    if (i == 9999) { }
}

fn redecl2() -> void {
}

fn main() -> i32 {
    var bad: i32 = 0;
    func();
    other_func(1);
    if (call() != 0) { bad += 1; }
    redecl1();
    redecl1_i(1);
    redecl2_i(2);
    redecl2();
    return bad;
}
