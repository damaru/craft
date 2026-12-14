// source: refs/rust/src/llvm-project/clang/test/C/drs/dr158.c
// tags: dr c89 c99 c11 c17 c2x
// review: ok
// c-note: upstream FileCheck-only (no diagnostics): a null pointer
// constant converts to any pointer type, so (void*)0 == (int*)0 is 1
// and _Generic picks the int* association for 0 and for a conditional
// whose arms are 0 and (int*)0. Local/global ptr and null to a ptr
// param do not lower, so both pointers become the integer descriptor
// 0: the equality is 0 == 0 (true, the store-1 the FileCheck expects),
// and each _Generic picks-association shape becomes an if-expression
// on the descriptor == 0 returning 1. main added for run mode (C has
// none).
fn pick_int_ptr(v: i32) -> i32 {
    if (v == 0) { return 1; }
    return 0;
}

fn dr158() -> i32 {
    var bad: i32 = 0;
    var void_null: i32 = 0;
    var int_null: i32 = 0;
    var val: i32 = 0;
    if (void_null == int_null) { val = 1; }
    if (val != 1) { bad += 1; }
    if (pick_int_ptr(0) != 1) { bad += 1; }
    var cond: i32 = 0;
    if (pick_int_ptr(cond) != 1) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (dr158() != 0) { bad += 1; }
    return bad;
}
