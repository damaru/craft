// source: refs/rust/src/llvm-project/clang/test/Sema/function.c
// tags: sema
// review: fixed read-only global n is const (E401)
// c-note: upstream is a -verify matrix of redeclaration/decl errors.
// SafeC normalisations (each keeps the well-formed shape, drops the error):
// f(double a[restrict][5]) typeof -> double array param flattened to i32
// handle param (nested arrays are E600-slice; ptr params do not lower);
// foo(const char*) vs foo(char* restrict) conflicting decls keep the first
// signature (i32 handle for ptr); func const-char* vs char* keeps first
// (i32 handle); g fn-ptr param becomes i32 handle, its definition kept;
// h() then h(const char*,...) keeps the () form (variadic has no spelling);
// t5-t9 malformed param lists (no types, missing declarators) dropped,
// replaced by stubs with the intended shapes; t10() called with 1 arg
// (warning) normalised to t10(); t12 unnamed param kept (C23 extension,
// SafeC allows unnamed? named x unused); t13 void returns 0 and t14 int
// returns bare (both expected-errors) normalised to correct returns;
// y(y) implicit-int K&R dropped (stub y_fn(i32)->i32); block-scope decls
// f0/f1/g0 inner decl dropped, fp becomes i32 handle 0; f1static block-scope
// static/register fn decls (expected-errors) dropped;
// incomplete_test struct fn return (empty/incomplete struct fails) becomes
// an i32-returning stub; gnu_inline1 kept plain, gnu_inline2 attribute
// dropped; invalid_type() unknown type dropped (stub returns i32);
// fn_t typedef -> type alias t17 is a stub fn; t18/t19 unknown_type ->
// i32 param/handle (ptr param becomes i32, P=P+1 becomes return P+1 since
// assigning to a param is E003); t20 missing comma before ... dropped;
// t21 param array[n] with global n -> i32 handle + global kept; func_e
// nested fn definition (error) hoisted to item level func_n, body kept;
// decays/no_decay array-vs-ptr params -> i32 handles, t22 incompatible
// calls normalised to matching calls; Bar const-void decl/definition
// (warning) -> plain fn. main added (upstream has none), returns 0.
type fn_t = () -> void;

const n: i32 = 0;

fn f(a: i32) -> void {
    var x: i32 = 10;
    if (x == 99) { x += 1; }
}

fn foo(p: i32) -> i32 { return p; }

fn func(p: i32) -> void { }

fn g(cmp: i32) -> void { }

fn h() -> void { }

fn t5(a: i32) -> i32 { return a; }
fn t6(x: i32) -> i32 { return x; }
fn t7() -> i32 { return 0; }
fn t8(a: i32) -> i32 { return a; }
fn t9(a: i32) -> i32 { return a; }

fn t10() -> void { }
fn t10_caller() -> void { t10(); }

fn t12(x: i32) -> void { }

fn t13() -> void { }
fn t14() -> i32 { return 0; }

fn y_fn(y: i32) -> i32 { return y; }

fn g0_3137() -> i32 { return 0; }

fn f0_3137() -> void { }
fn f1_3137() -> void {
    var fp: i32 = 0;
    if (fp == 99) { fp += 1; }
}

fn f1static() -> void { }

fn incomplete_test_fn() -> i32 { return 0; }

fn gnu_inline1() -> void { }
fn gnu_inline2() -> void { }

fn invalid_type_fn() -> i32 { return 0; }

fn t17() -> void { }

fn t18(p: i32) -> i32 { return p; }
fn t19(p: i32) -> i32 { return p + 1; }

fn t20(i: i32) -> void { }

fn t21(n2: i32, arr: i32) -> void { }

fn func_n(y: i32) -> i32 {
    if (y > 22) {
        return y + 2;
    } else {
        return y - 2;
    }
}

fn func_e(x: i32) -> i32 {
    return x + 3;
}

fn decays(a: i32) -> void { }
fn no_decay(a: i32) -> void { }

fn t22(ptr: i32, array: i32) -> void {
    decays(ptr);
    no_decay(ptr);
    decays(array);
    no_decay(array);
}

fn bar() -> void { }

fn main() -> i32 {
    var r: i32 = 0;
    f(0);
    r += foo(0);
    func(0);
    g(0);
    h();
    r += t5(0);
    r += t6(0);
    r += t7();
    r += t8(0);
    r += t9(0);
    t10_caller();
    t12(0);
    t13();
    r += t14();
    r += y_fn(3);
    r += g0_3137();
    f0_3137();
    f1_3137();
    f1static();
    r += incomplete_test_fn();
    gnu_inline1();
    gnu_inline2();
    r += invalid_type_fn();
    t17();
    r += t18(0);
    r += t19(0);
    t20(0);
    t21(n, 0);
    t21(0, n);
    r += func_e(1);
    r += func_n(23);
    r += func_n(21);
    t22(0, 0);
    bar();
    if (r == 99) { return 1; }
    return 0;
}
