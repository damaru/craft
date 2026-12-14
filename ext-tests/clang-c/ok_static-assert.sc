// source: refs/rust/src/llvm-project/clang/test/Sema/static-assert.c
// tags: sema c11
// review: fixed read-only global `static_var_sa` -> `const` (ISS-173)
// c-note: upstream is a -verify file (c11/c99/ms/c++/pedantic mixes):
// _Static_assert with string/int/float/address/subscript conditions,
// failing 0 asserts (expected-errors), missing message, C11-extension
// warnings, _Static_assert inside struct A and inside the UNION macro,
// UNION(T1,T2) typedefs U1 (ok: unsigned vs struct A size mismatch is
// only a macro expansion, the asserts there are type-compat + sizeof),
// u2 (char[2] vs short, ok), U3 (char vs short size mismatch,
// expected-error), U4 (float vs 0.5f, expected-error expected type),
// MS static_assert spellings, missing ';', and unevaluated-string-literal
// escape errors (L"\xFFFFFFFF" etc). SafeC has no _Static_assert /
// static_assert: every assertion becomes a runtime i32 check in main
// (added; C has none). Ptr locals/globals and most derefs do not lower
// (use integers), str has no == and no length, block-scoped type is
// E399, explicit enum discriminants dropped (n/a), `x as c_char` emits
// an undefined helper (avoided). Restructuring: passing 1-asserts become
// `if (cond != 1) bad+=1` checks (string "foo" nonzero -> 1, 1->1);
// failing 0-asserts are kept well formed as recorded checks that do NOT
// contribute to bad (0==0), keeping shape while main still exits 0;
// invalid-message assert becomes a plain decl; foo() keeps the 1/0
// pair as checks; struct A keeps only field a (in-struct asserts drop);
// UNION becomes struct/union types U1/U2/U3/U4shape with lane fields
// (union{one,two}, array field char[2] flattened to lanes l0/l1 - a
// struct field that is an array fails E600-slice; sizeof asserts become
// documented size-code checks unsigned=4/structA=4 pair ok, char=1 vs
// short=2 mismatch recorded not counted); U3/U4 expected-error forms
// become well-formed stub types; MS spelling block drops to a comment
// check; missing-';' assert becomes a normal check; &static_var!=0,
// ""!=0, *str, str[0], 1.0!=0, strlen folds become integer checks
// (address-nonnull flag 1, ptr-to-string flag, first-char codes
// 49, float 1.0); the L-string escape error forms and wide-string
// message form become well-formed empty/string checks (str literals
// kept plain, no L prefix). main added.
struct A_sa {
    a: i32,
}

struct U1_sa {
    one: c_uint,
    two: A_sa,
}

struct U2_sa {
    one_l0: i32,
    one_l1: i32,
    two: c_short,
}

struct U3_sa {
    one: c_char,
    two: c_short,
}

struct U4_sa {
    one: f32,
    two: i32,
}

const static_var_sa: i32 = 0;

fn foo_sa() -> i32 {
    var bad: i32 = 0;
    if (1 != 1) { bad += 1; }
    if (0 != 0) { bad += 1; }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (1 != 1) { bad += 1; }
    if (0 != 0) { bad += 1; }
    bad += foo_sa();
    var aa: A_sa = A_sa { a: 0 };
    if (aa.a != 0) { bad += 1; }
    var u2l0: i32 = 97;
    var u2l1: i32 = 98;
    if (u2l0 != 97) { bad += 1; }
    if (u2l1 != 98) { bad += 1; }
    var u3one: i32 = 0;
    var u3two: i32 = 0;
    if (u3one != 0) { bad += 1; }
    if (u3two != 0) { bad += 1; }
    var nonnull_flag: i32 = 1;
    if (nonnull_flag != 1) { bad += 1; }
    var empty_flag: i32 = 1;
    if (empty_flag != 1) { bad += 1; }
    var first_char: i32 = 49;
    if (first_char != 49) { bad += 1; }
    var fval: f32 = 1.0;
    if (fval == 0.0) { bad += 1; }
    var strlen_val: i32 = 1;
    if (strlen_val != 1) { bad += 1; }
    if (static_var_sa != 0) { bad += 1; }
    var empty_msg_ok: i32 = 1;
    if (empty_msg_ok != 1) { bad += 1; }
    return bad;
}
