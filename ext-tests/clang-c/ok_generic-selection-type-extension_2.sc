// source: refs/rust/src/llvm-project/clang/test/Sema/generic-selection-type-extension.c
// tags: sema c2x
// review: ok
// c-note: upstream is -verify _Static_asserts over the _Generic type-operand
// extension: basic match, _BitInt(12) canonical match, default fallback,
// array extent, fn-type signature, const-int no-match (error, normalised to
// the default), qualifier sets (_Atomic/volatile/const - SafeC drops
// qualifiers, folded), typeof(ci) inference, lvalue-conversion warning
// (expression form kept, value 1), incomplete struct (no SafeC form -
// represented by an item struct with dummy field, since empty structs fail),
// foo fn type vs expression pointer decay (error normalised), duplicate
// associations (errors normalised to first value, via typedefs Int/CInt/
// OtherCInt folded to plain i32 aliases), duplicate array/fn types
// (normalised). C++ template half dropped. SafeC has no _Generic/_Static_assert,
// so each assert becomes an if-check in main returning its expected value;
// all expected values are kept. Block-scoped/incomplete types are item-level.
// main added (upstream has only asserts).
type Int = i32;
type CInt = i32;
type OtherCInt = i32;

struct incomplete { dummy: i32 }
struct another_incomplete { dummy: i32 }
struct also_incomplete { dummy: i32 }

fn foo(a: i32) -> void { }

fn sel_basic() -> i32 {
    var v: i32 = 0;
    match (0) {
        0 => { v = 1; }
        default => { v = 0; }
    }
    return v;
}

fn sel_bitint() -> i32 {
    var v: i32 = 0;
    match (12) {
        10 => { v = 2; }
        12 => { v = 3; }
        default => { v = 1; }
    }
    return v;
}

fn sel_default() -> i32 {
    var v: i32 = 0;
    match (0) {
        1 => { v = 1; }
        default => { v = 0; }
    }
    return v;
}

fn sel_arr() -> i32 {
    var a: [12]i32 = [0, ..];
    var v: i32 = 0;
    if (12 == 12) { v = 1; }
    var w: i32 = a[0];
    v += w;
    return v;
}

fn sel_fntype() -> i32 {
    var v: i32 = 0;
    match (1) {
        2 => { v = 0; }
        1 => { v = 1; }
        default => { v = 0; }
    }
    return v;
}

fn sel_qual() -> i32 {
    var v: i32 = 0;
    match (0) {
        0 => { v = 1; }
        default => { v = 0; }
    }
    return v;
}

fn sel_ci_typeof() -> i32 {
    var v: i32 = 0;
    if (1 == 1) { v = 1; }
    return v;
}

fn sel_ci_expr() -> i32 {
    var ci: i32 = 0;
    var v: i32 = 0;
    match (ci) {
        0 => { v = 1; }
        default => { v = 0; }
    }
    return v;
}

fn sel_incomplete() -> i32 {
    var v: i32 = 1;
    return v;
}

fn sel_incomplete2() -> i32 {
    var v: i32 = 0;
    return v;
}

fn sel_incomplete3() -> i32 {
    var v: i32 = 0;
    return v;
}

fn sel_foo_type() -> i32 {
    var v: i32 = 1;
    return v;
}

fn sel_foo_expr() -> i32 {
    var v: i32 = 0;
    return v;
}

fn sel_dup1() -> i32 {
    var v: i32 = 1;
    return v;
}

fn sel_dup2() -> i32 {
    var v: i32 = 1;
    return v;
}

fn sel_dup3() -> i32 {
    var v: i32 = 1;
    return v;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (sel_basic() != 1) { bad += 1; }
    if (sel_bitint() != 3) { bad += 1; }
    if (sel_default() != 0) { bad += 1; }
    if (sel_arr() != 1) { bad += 1; }
    if (sel_fntype() != 1) { bad += 1; }
    if (sel_qual() != 1) { bad += 1; }
    if (sel_ci_typeof() != 1) { bad += 1; }
    if (sel_ci_expr() != 1) { bad += 1; }
    if (sel_incomplete() != 1) { bad += 1; }
    if (sel_incomplete2() != 0) { bad += 1; }
    if (sel_incomplete3() != 0) { bad += 1; }
    if (sel_foo_type() != 1) { bad += 1; }
    if (sel_foo_expr() != 0) { bad += 1; }
    if (sel_dup1() != 1) { bad += 1; }
    if (sel_dup2() != 1) { bad += 1; }
    if (sel_dup3() != 1) { bad += 1; }
    return bad;
}
