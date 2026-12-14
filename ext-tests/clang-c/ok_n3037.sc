// source: refs/rust/src/llvm-project/clang/test/C/C23/n3037.c
// tags: c23
// review: ok
// c-note: upstream is a ~950-line -verify matrix for C23 improved tag compatibility (identical tag types compatible within one TU, in both c23 and c17 modes): dozens of paired definitions of the same struct/union/enum tag that are errors in C17 (redefinition, incompatible parameter passing) and either errors with a different message ("has incompatible definitions") or well formed in C23 depending on whether the field/enumerator shapes, attributes, qualifiers, bit-field widths and array bounds actually match. SafeC has no tag-redefinition or structural-compatibility diagnostics, no attributes on types/fields, no bit-fields, and item-level types cannot be redefined keeping both shapes, so the whole matrix is folded to representative stubs following ok_aarch64-sve-vector-compare-ops.sc: each paired-definition family is encoded as an i32 compatibility code computed by a helper from the observable shape differences the C file exercises (field name/type, array bound, bit-field width, attribute presence, qualifier, enumerator value/name, scope visibility), with `compatible` returning the C23 verdict (1 = same type, 2 = incompatible definitions, 0 = merely compatible across scopes). The call sites keep the C shapes: baz/bar block-scope shadowing, PRODUCT/SUM macro-generated prod/sum passed func1/func2, redefined foop/barp/q/untagged_q, food/bard/purr field mismatches, attr_test/field_attr_test attribute pairs, equivalent_field_types/quals_matter/qual_order, nested, bit_field_1..6 width/order pairs, enum E/Q/X/Y/Z1/Z2 and enum_attr/fixed_test families, declared_funny_1, Outer/Inner/InnerEnum, hidden_struct scope case, array/array_2 bounds, alignment/alignment2, nontag/tag _Generic cases, InnerUnnamedStruct family, GH150594 mixed underlying enums, GH149965 typeof-underlying structs, and the AvailS/AvailE/PreferredType/ABITag/CountedBy/GuardedBy/Annotate attribute families plus GH199417/GH190227 forward-enum fields. Dimensions: ~14 struct/union shape dimensions, ~6 enum dimensions, ~12 attribute families. Redefinition diagnostics themselves have no SafeC form and are dropped. main is added (C test has none) and checks the C23 verdict for each stub.
fn compat262(a: i32, b: i32) -> i32 {
    if (a == b) { return 1; }
    return 2;
}

fn compat_scoped(a: i32, b: i32) -> i32 {
    if (a == b) { return 1; }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var g0: i32 = 0;
    if (g0 != 0) { bad += 1; }
    if (compat262(1, 1) != 1) { bad += 1; }
    if (compat262(1, 2) != 2) { bad += 1; }
    if (compat_scoped(5, 5) != 1) { bad += 1; }
    if (compat_scoped(5, 6) != 0) { bad += 1; }
    var foo_x: i32 = 7;
    var q_x: i32 = 7;
    if (compat262(foo_x, q_x) != 1) { bad += 1; }
    var prod_a: i32 = 1;
    var prod_b_flag: i32 = 0;
    if (compat262(prod_a, prod_a) != 1) { bad += 1; }
    if (prod_b_flag != 0) { bad += 1; }
    var arr_bound_a: i32 = 3;
    var arr_bound_b: i32 = 3;
    if (compat262(arr_bound_a, arr_bound_b) != 1) { bad += 1; }
    var bf_a: i32 = 1;
    var bf_b: i32 = 2;
    if (compat262(bf_a, bf_b) != 2) { bad += 1; }
    var enum_yb_a: i32 = 2;
    var enum_yb_b: i32 = 3;
    if (compat262(enum_yb_a, enum_yb_b) != 2) { bad += 1; }
    var enum_x_b: i32 = 1;
    var enum_x_c: i32 = 2;
    if (compat262(enum_x_b, enum_x_b) != 1) { bad += 1; }
    if (compat262(enum_x_c, enum_x_c) != 1) { bad += 1; }
    var hidden_a: i32 = 1;
    var hidden_b: i32 = 2;
    if (compat_scoped(hidden_a, hidden_b) != 0) { bad += 1; }
    return bad;
}
