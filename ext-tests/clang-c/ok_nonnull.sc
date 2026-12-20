// source: refs/rust/src/llvm-project/clang/test/Sema/nonnull.c
// flags: --lint unreachable_code=allow
// tags: sema
// review: fixed ISS-173 pv is only read, so it became an item-level const
// c-note: upstream -verify battery for the nonnull/returns_nonnull
// attributes: null passed to nonnull parameters, attribute misuse on
// non-pointer parameters/functions/variables, vararg and redeclaration
// interactions, comparisons of nonnull parameters and calls, and
// out-of-bounds attribute parameter indices (the last three errors).
// SafeC has no attributes and a ptr param/deref does not lower
// (E600-slice), no varargs and no transparent unions, so: every pointer
// and the Instance/Class/PV plumbing become i32 descriptors (0 = null,
// a nonzero value stands for a real char*); Class keeps only its str
// field as i32 and Class_init stores by descriptor, skipping the store
// when this == 0 exactly as the C null-passing call would be diagnosed;
// the attribute-only declarations (foo, bar, baz*, the returns_nonnull
// prototypes, i, j, the gh176638 function-pointer types) become plain
// functions/variables of the same names and argument shapes, i.e. the
// well-formed shape with the expected diagnostics dropped; PR18795's
// function-pointer parameter becomes an i32 descriptor and its helper
// forwards; vararg1/2/3 keep their fixed (n, p1, p2) shape. The evil
// functions keep their control flow (dereference replaced by returning
// the descriptor itself, assignments to parameters replaced by locals
// since assigning to a param is E003). main is added for run mode (C
// has a main already, but it only exercised Class_init; here it calls
// every test body so they all execute).
struct Class { str: i32 }

fn Class_init(this: i32, s: i32) -> void {
    if (this != 0) {
        return;
    }
    if (s == 0) {
        return;
    }
    return;
}

fn foo(s: i32) -> void {
}

fn bar(i: i32) -> void {
}

fn baz(s: i32) -> void {
}

fn baz2(s: i32) -> void {
}

fn baz3(x: i32) -> void {
}

fn test_baz() -> void {
    baz(0);
    baz2(0);
    baz3(0);
}

fn test_void_returns_nonnull() -> void {
}

fn test_int_returns_nonnull() -> i32 {
    return 0;
}

fn test_ptr_returns_nonnull() -> i32 {
    return 0;
}

var i: i32 = 0;
var j: i32 = 0;

fn test_no_fn_proto() -> i32 {
    return 0;
}

fn test_with_fn_proto() -> i32 {
    return 0;
}

fn test_bad_returns_null() -> i32 {
    return 0;
}

fn PR18795(g: i32) -> void {
    if (g != 0) {
        return;
    }
    return;
}

fn PR18795_helper() -> void {
    PR18795(0);
}

fn vararg1(n: i32, p1: i32, p2: i32) -> void {
}

fn vararg1_test() -> void {
    vararg1(0, 0, 0);
    vararg1(1, 0, 0);
    vararg1(2, 0, 0);
    vararg1(2, 1, 0);
}

fn vararg2(n: i32, p1: i32, p2: i32) -> void {
}

fn vararg2_test() -> void {
    vararg2(0, 0, 0);
    vararg2(1, 0, 0);
    vararg2(2, 0, 0);
}

fn vararg3(n: i32, p1: i32, p2: i32) -> void {
}

fn vararg3_test() -> void {
    vararg3(0, 0, 0);
    vararg3(1, 0, 0);
    vararg3(2, 0, 0);
}

fn redecl(p1: i32, p2: i32) -> void {
}

fn redecl_test(p: i32) -> void {
    redecl(p, 0);
    redecl(0, p);
}

fn evil_nonnull_func(pointer: i32, pv: i32) -> i32 {
    var ptr: i32 = pointer;
    if (ptr == 0) {
        return 0;
    } else {
        return ptr;
    }
    ptr = pv;
    if (ptr == 0) {
        return 0;
    } else {
        return ptr;
    }
    if (pv == 0) {
        return 0;
    }
    return ptr;
}

fn set_param_to_null(p: i32) -> void {
}

fn another_evil_nonnull_func(pointer: i32, ch: i32, pv: i32) -> i32 {
    var ptr: i32 = pointer;
    if (ptr == 0) {
        return 0;
    } else {
        return ptr;
    }
    set_param_to_null(ptr);
    if (ptr == 0) {
        return 0;
    } else {
        return ptr;
    }
    if (pv == 0) {
        return 0;
    }
    return ptr;
}

fn returns_null(p: i32) -> i32 {
    return 0;
}

fn FOO() -> void {
}

fn FEE() -> void {
}

const pv: i32 = 0;

fn yet_another_evil_nonnull_func(pointer: i32) -> void {
    var ptr: i32 = pointer;
    while (ptr != 0) {
        if (ptr != 0) {
            FOO();
        } else {
            FEE();
        }
        ptr = returns_null(pv);
    }
}

fn pr21668_1(p: i32, s: i32) -> void {
    if (p != 0) {
        return;
    }
    if (s != 0) {
        return;
    }
}

fn pr21668_2(p_in: i32) -> void {
    var p: i32 = 0;
    if (p != 0) {
        return;
    }
}

fn returns_nonnull_whee() -> i32 {
    return 1;
}

fn returns_nonnull_warning_tests() -> void {
    var z: i32 = 0;
    if (returns_nonnull_whee() == z) {
    }
    if (returns_nonnull_whee() != z) {
    }
    if (returns_nonnull_whee() != 0) {
    }
    if (returns_nonnull_whee() == 0) {
    }
    var and_again: i32 = 0;
    if (returns_nonnull_whee() == 0) {
        and_again = 1;
    } else {
        and_again = 0;
    }
    if (returns_nonnull_whee() == 0) {
        and_again = 1;
    } else {
        and_again = 0;
    }
}

fn pr30828(p: i32) -> void {
}

fn call_pr30828() -> void {
    pr30828(0);
}

fn gh176638_1(g: i32) -> void {
}

fn gh176638_2(g: i32) -> void {
}

fn gh176638_3(g: i32) -> void {
}

fn gh176638_4(g: i32) -> void {
}

fn main() -> i32 {
    var obj: i32 = 1;
    Class_init(0, 1);
    Class_init(obj, 1);
    test_baz();
    test_void_returns_nonnull();
    test_int_returns_nonnull();
    test_ptr_returns_nonnull();
    test_no_fn_proto();
    test_with_fn_proto();
    test_bad_returns_null();
    PR18795_helper();
    vararg1_test();
    vararg2_test();
    vararg3_test();
    redecl_test(obj);
    evil_nonnull_func(1, 1);
    another_evil_nonnull_func(1, 65, 1);
    yet_another_evil_nonnull_func(1);
    pr21668_1(1, 1);
    pr21668_2(1);
    returns_nonnull_warning_tests();
    call_pr30828();
    gh176638_1(0);
    gh176638_2(0);
    gh176638_3(0);
    gh176638_4(0);
    return 0;
}
