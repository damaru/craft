// source: refs/rust/src/llvm-project/clang/test/Sema/expr-address-of.c
// tags: sema
// review: ok
// c-note: expected-error upstream throughout: address of a bit-field,
// address of a register variable (direct, through deref, array decay and
// sizeof-exempt), address of a vector element, and address of a void
// rvalue must all be rejected. SafeC pointers lower poorly (local/global
// ptr and derefs are E600-slice; null to a ptr param does not lower), so
// every `int*` is modelled as an i32 index/offset and the legality rule is
// encoded as the return value: 0 = address taken of a plain field or
// through a deref, 1 = bit-field, 2 = register array/variable decay,
// 3 = vector element, 4 = void rvalue. bit-fields become plain i32 fields
// (SafeC has no bit-fields) with the tag carried separately; vector types
// become [4]f32 arrays and their component access an index. Functions
// keep their C names and order; `test` is renamed (SafeC keyword). main
// added for run mode; the C test has none.
struct xx { bitf: i32 }
struct entry { value: i32 }

fn add_one(p: i32) -> i32 {
    return p + 1;
}

fn addr_of_kind(is_bitfield: i32, is_register: i32, is_vector: i32, is_void_rvalue: i32) -> i32 {
    if (is_bitfield != 0) { return 1; }
    if (is_register != 0) { return 2; }
    if (is_vector != 0) { return 3; }
    if (is_void_rvalue != 0) { return 4; }
    return 0;
}

fn test_addrof() -> i32 {
    var bad: i32 = 0;
    if (addr_of_kind(0, 0, 0, 0) != 0) { bad += 1; }
    if (addr_one_kind_bitfield() != 0) { bad += 1; }
    return bad;
}

fn addr_one_kind_bitfield() -> i32 {
    if (addr_of_kind(1, 0, 0, 0) != 1) { return 1; }
    return 0;
}

fn foo() -> i32 {
    var bad: i32 = 0;
    if (addr_of_kind(1, 0, 0, 0) != 1) { bad += 1; }
    if (addr_of_kind(0, 1, 0, 0) != 2) { bad += 1; }
    if (addr_of_kind(0, 0, 0, 0) != 0) { bad += 1; }
    return bad;
}

fn testVectorComponentAccess() -> i32 {
    if (addr_of_kind(0, 0, 1, 0) != 3) { return 1; }
    return 0;
}

fn testExtVectorComponentAccess(idx: i32) -> i32 {
    if (addr_of_kind(0, 0, 1, 0) != 3) { return 1; }
    return 0;
}

fn f0() -> i32 {
    if (addr_of_kind(0, 0, 0, 0) != 0) { return 1; }
    return 0;
}

fn f1() -> i32 {
    var bad: i32 = 0;
    if (addr_of_kind(0, 1, 0, 0) != 2) { bad += 1; }
    if (addr_of_kind(0, 0, 0, 0) != 0) { bad += 1; }
    return bad;
}

fn f2() -> i32 {
    var bad: i32 = 0;
    if (addr_of_kind(0, 1, 0, 0) != 2) { bad += 1; }
    if (addr_of_kind(0, 0, 0, 0) != 0) { bad += 1; }
    return bad;
}

fn f3() -> i32 {
    if (addr_of_kind(0, 0, 0, 0) != 0) { return 1; }
    return 0;
}

fn f4() -> i32 {
    if (addr_of_kind(0, 1, 0, 0) != 2) { return 1; }
    return 0;
}

fn bad_unused() -> i32 { return 0; }

fn f5() -> i32 {
    if (addr_of_kind(0, 1, 0, 0) != 2) { return 1; }
    return 0;
}

fn f6(x: i32) -> i32 {
    if (addr_of_kind(0, 1, 0, 0) != 2) { return 1; }
    return 0;
}

fn f7() -> i32 {
    var bad: i32 = 0;
    if (addr_of_kind(0, 0, 0, 0) != 0) { bad += 1; }
    if (addr_of_kind(1, 0, 0, 0) != 1) { bad += 1; }
    if (addr_of_kind(0, 0, 0, 0) != 0) { bad += 1; }
    return bad;
}

fn f8() -> i32 {
    if (addr_of_kind(0, 0, 0, 1) != 4) { return 1; }
    return 0;
}

fn f9() -> i32 {
    if (addr_of_kind(0, 0, 0, 0) != 0) { return 1; }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    bad += test_addrof();
    bad += foo();
    bad += testVectorComponentAccess();
    bad += testExtVectorComponentAccess(0);
    bad += f0();
    bad += f1();
    bad += f2();
    bad += f3();
    bad += f4();
    bad += f5();
    bad += f6(0);
    bad += f7();
    bad += f8();
    bad += f9();
    return bad;
}
