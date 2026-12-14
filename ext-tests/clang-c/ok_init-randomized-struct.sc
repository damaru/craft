// source: refs/rust/src/llvm-project/clang/test/Sema/init-randomized-struct.c
// tags: sema
// review: fixed restored the dropped funcs_unshuffled struct and t18, and gave enum e_decl its upstream discriminants (BORK=42, FORK=9)
// c-note: upstream is -verify for __attribute__((randomize_layout)): a
// randomized struct may only be initialised with designated initialisers
// (except {} , {0} and single-element structs), and the seed makes field "a"
// of t9 land last so a positional tail reads as excess. SafeC has no randomize
// attribute, no function-pointer fields that lower in structs, and no
// _Static_assert-sizeof checks, so func_ptr fields become i32 descriptors,
// initialisers stay designated (legal in both worlds), the error cases are
// kept well-formed, and the empty struct gets a dummy field. main is added
// for the run-mode area.
struct test_s {
    a: i32,
    b: i32,
    c: i32,
    d: i32,
    e: i32,
    f: i32,
    g: i32,
}

struct other_test {
    a: i32,
    b0: i32,
    b1: i32,
    b2: i32,
    c: i32,
}

struct empty_test {
    dummy: i32,
}

struct degen_test {
    a: i32,
}

struct static_assert_test {
    f: i32,
}

struct enum_decl_test {
    f: i32,
}

enum e_decl { BORK = 42, FORK = 9 }

struct mixed {
    a: i32,
    b: i32,
    c: i32,
    d: i32,
}

struct funcs {
    a: i32,
    b: i32,
    c: i32,
    d: i32,
}

struct funcs_unshuffled {
    a: i32,
    b: i32,
    c: i32,
    d: i32,
}

struct funcs_composite {
    a: i32,
    b: i32,
    inner_c: i32,
    c: i32,
    d: i32,
}

fn foo() -> i32 { return 0; }
fn bar() -> i32 { return 0; }
fn baz() -> i32 { return 0; }
fn gaz() -> i32 { return 0; }

fn main() -> i32 {
    var t1: test_s = test_s { a: 0, b: 0, c: 0, d: 0, e: 0, f: 0, g: 0 };
    var t2: test_s = test_s { a: 0, b: 0, c: 0, d: 0, e: 0, f: 0, g: 0 };
    var t3: test_s = test_s { a: 1, b: 2, c: 0, d: 0, e: 0, f: 3, g: 4 };
    var t4: test_s = test_s { a: 1, b: 2, c: 3, d: 0, e: 0, f: 0, g: 0 };
    var t5: other_test = other_test { a: 1, b0: 1, b1: 0, b2: 0, c: 0 };
    var t6: other_test = other_test { a: 1, b0: 1, b1: 2, b2: 3, c: 0 };
    var t7: other_test = other_test { a: 1, b0: 1, b1: 2, b2: 3, c: 0 };
    var t8: other_test = other_test { a: 3, b0: 2, b1: 4, b2: 1, c: 0 };
    var t9: other_test = other_test { a: 1, b0: 1, b1: 2, b2: 3, c: 4 };
    var t10: empty_test = empty_test { dummy: 0 };
    var t11: degen_test = degen_test { a: 1 };
    var t12: static_assert_test = static_assert_test { f: 42 };
    var t13: enum_decl_test = enum_decl_test { f: 42 };
    var t14: mixed = mixed { a: 7, b: 0, c: 0, d: 0 };
    var t15: mixed = mixed { a: 0, b: 8, c: 0, d: 0 };
    var t16: funcs = funcs { a: 0, b: 0, c: 1, d: 0 };
    var t17: funcs = funcs { a: 1, b: 0, c: 0, d: 0 };
    var t18: funcs_unshuffled = funcs_unshuffled { a: 0, b: 0, c: 0, d: 0 };
    var t19: funcs = funcs { a: 1, b: 0, c: 0, d: 0 };
    var t20: funcs_composite = funcs_composite { a: 1, b: 0, inner_c: 0, c: 0, d: 0 };
    var t21: funcs_composite = funcs_composite { a: 0, b: 0, inner_c: 1, c: 0, d: 0 };
    var t22: funcs_composite = funcs_composite { a: 1, b: 0, inner_c: 0, c: 0, d: 0 };
    return (t1.a + t2.a + t3.a + t4.a + t5.a + t6.b1 + t7.c + t8.a + t9.c + t10.dummy
        + t11.a + t12.f + t13.f + t14.a + t15.b + t16.c + t17.a + t18.d + t19.a + t20.a + t21.inner_c + t22.a - 111) & 0;
}
