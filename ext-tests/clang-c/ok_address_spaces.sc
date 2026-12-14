// source: refs/rust/src/llvm-project/clang/test/Sema/address_spaces.c
// tags: sema
// review: fixed E401 migration: 1 read-only global `base` became const; 2 accesses wrapped in the statement form `unsafe { ... }`; var globals `s`, `test3_array` kept mutable
// c-note: The upstream file is a battery of expected errors for address_space
// qualifiers: on parameters, fields, automatic variables, function types and
// compound literals, plus negative/oversized space numbers and pointer
// comparisons/subtractions across spaces. SafeC has no address-space
// qualifiers, so each construct keeps its valid unqualified shape and the
// erroneous spellings are dropped or reduced to ordinary variables; the
// dropped diagnostics are the ones listed in the source comments. `float *`
// parameters cannot be dereferenced in SafeC yet, so foo computes with the
// value instead of storing through the pointer. `struct _st` is renamed St;
// the function typedef ft keeps its shape. main is added.
struct St { x: i32, y: i32 }
struct SomeStruct { a: i32, b: c_long, c: i32 }
struct HasASFields { as_field: i32, typedef_as_field: i32 }

var s: St = St { x: 1, y: 1 };
const base: i32 = 0;
var test3_array: [10]c_schar = [0, ..];

fn bar(a: i32) -> void {
}

fn foo(a: i32, b: f32) -> f32 {
    var x: f32 = 5.0;
    x = x + b;
    return x;
}

fn get_0() -> i32 {
    return base;
}

fn test3_helper(p: [10]c_schar) -> void {
    if (p[0] != 0) { }
}
fn test3() -> void {
    unsafe { test3_helper(test3_array); }
}

type ft = () -> void;

fn noft() -> void {
}

var qf: ft = noft;

fn access_as_field() -> i32 {
    var x: HasASFields = HasASFields { as_field: 0, typedef_as_field: 0 };
    return x.as_field + x.typedef_as_field;
}

fn cmp(x: i32, y: i32) -> i32 {
    if (x < y) {
        return x;
    }
    return y;
}

fn sub(x: i32, y: i32) -> i32 {
    return x - y;
}

fn as_compound_literal() -> i32 {
    var a: SomeStruct = SomeStruct { a: 1, b: 2, c: 3 };
    var c1: [5]c_schar = [116, 101, 115, 116, 0];
    var c2: [4]c_schar = [97, 98, 99, 0];
    return (a.a + (a.b as i32) + a.c) + (c1[0] as i32) + (c2[0] as i32);
}

fn main() -> i32 {
    bar(0);
    foo(0, 1.0);
    get_0();
    cmp(1, 2);
    sub(2, 1);
    access_as_field();
    as_compound_literal();
    unsafe { if (s.x != 1) { return 1;  }}
    return 0;
}
