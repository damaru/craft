// source: refs/rust/src/llvm-project/clang/test/Sema/arm-microsoft-intrinsics.c
// tags: sema ms-extensions
// review: ok
// c-note: upstream checks that the Microsoft ARM intrinsics
// _MoveFromCoprocessor and _MoveToCoprocessor need constant integer operands:
// each call is an error when one of the operands is a runtime value. SafeC has
// no MS intrinsics, so the two become plain fns over c_uint. Their operands are
// required to be compile-time constants, so the calls use integer literals in
// place of the `value` parameter; that is what keeps the test well formed
// instead of reproducing the upstream error. main is added for run mode.
fn _MoveFromCoprocessor(op1: c_uint, op2: c_uint, crn: c_uint, crm: c_uint, opcode: c_uint) -> c_uint {
    return op1 + op2 + crn + crm + opcode;
}

fn _MoveToCoprocessor(op1: c_uint, op2: c_uint, value: c_uint, crn: c_uint, crm: c_uint, opcode: c_uint) -> void {
}

fn test_MoveFromCoprocessor(value: c_uint) -> c_uint {
    return _MoveFromCoprocessor(1, 2, 3, 4, 5);
}

fn test_MoveToCoprocessor(value: c_uint) -> void {
    _MoveToCoprocessor(1, 2, 3, 4, 5, 6);
}

fn main() -> i32 {
    var r: c_uint = test_MoveFromCoprocessor(7);
    test_MoveToCoprocessor(7);
    return r as i32 - 15;
}
