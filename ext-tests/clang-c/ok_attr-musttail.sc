// source: refs/rust/src/llvm-project/clang/test/Sema/attr-musttail.c
// tags: sema
// review: ok
// c-note: upstream expects errors when the musttail caller or callee lacks
// a prototype (K&R, no parameter list), with notes suggesting `void`.
// SafeC has no musttail attribute and every fn has a prototype by
// construction, so NotAProtoType/TestCallerNotProtoType become prototype
// fns with `()` parameters and the musttail attribute is dropped; the
// shapes are kept and the clean TestProtoType/ProtoType path is exercised
// at run time. Added main returning 0 (upstream is -fsyntax-only, no main).
fn NotAProtoType() -> i32 {
    return 7;
}

fn TestCalleeNotProtoType() -> i32 {
    return NotAProtoType();
}

fn ProtoType() -> i32 {
    return 42;
}

fn TestCallerNotProtoType() -> i32 {
    return ProtoType();
}

fn TestProtoType() -> i32 {
    return ProtoType();
}

fn main() -> i32 {
    if (TestCalleeNotProtoType() != 7) { return 1; }
    if (TestCallerNotProtoType() != 42) { return 1; }
    if (TestProtoType() != 42) { return 1; }
    return 0;
}
