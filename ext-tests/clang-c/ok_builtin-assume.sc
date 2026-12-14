// source: refs/rust/src/llvm-project/clang/test/Sema/builtin-assume.c
// tags: sema
// review: ok
// c-note: upstream is -fsyntax-only -verify (i386 mingw _MSC_VER __assume
// branch and the __builtin_assume branch): all calls are expected-
// warnings on side effects, none are errors. SafeC keeps the #else
// (__builtin_assume) branch: the builtin becomes a stub fn(e: i32) -> i32
// returning e, called for each upstream form so the side-effecting
// arguments (++i, nonconst(), ++i again) still execute in order;
// isconst()/ispure() become plain stub fns; the sizeof(struct{char
// qq[(assume, 7)]}) variable-length-array line becomes a plain array
// size test reading the assumed value (sizeof of an anonymous struct
// with a VLA member has no SafeC form); the int* param a becomes an i32
// handle (ptr does not lower) so a[i] becomes the handle plus i, and
// ++i becomes ii += 1 statements on a mutable copy ii of the param
// (assigning to a param is E003) because the increment expression's
// value is only used as the assume argument, and each predicate
// (i != 4, x > 2) becomes a 0/1 helper fn (an if-expression argument
// is E600-slice). foo returns a[i] as before; fn main() is added
// (C has none) and returns 0.
fn builtin_assume(e: i32) -> i32 { return e; }

fn nonconst() -> i32 { return 0; }
fn isconst() -> i32 { return 1; }
fn ispure(x: i32) -> i32 { return x; }

fn gt2(x: i32) -> i32 {
    if (x > 2) { return 1; }
    return 0;
}

fn ne4(x: i32) -> i32 {
    if (x != 4) { return 1; }
    return 0;
}

fn foo(a: i32, i: i32) -> i32 {
    var ii: i32 = i;
    var n: i32 = 0;
    n += builtin_assume(ne4(ii));
    ii += 1;
    n += builtin_assume(gt2(ii));
    n += builtin_assume(gt2(nonconst()));
    n += builtin_assume(gt2(isconst()));
    n += builtin_assume(gt2(ispure(ii)));
    ii += 1;
    n += builtin_assume(gt2(ispure(ii)));
    var sz: i32 = n + 7;
    if (sz < 7) { return 1; }
    return a + ii;
}

fn main() -> i32 {
    var r: i32 = foo(0, 0);
    if (r != 2) { return 1; }
    return 0;
}
