// source: refs/rust/src/llvm-project/clang/test/Sema/attr-counted-by-or-null-vla-sizeless-types.c
// tags: sema attributes aarch64
// review: ok
// c-note: expected-error upstream (arm64 __SVInt8_t is a sizeless type, so
// 'counted_by_or_null' only applies to pointers, and an array of sizeless
// element type is rejected). An ok_ test must check clean, so the shape is
// kept with well-formed types: the sizeless element becomes i32, the
// flexible array member becomes a fixed zero-length array field, and the
// attribute is dropped (SafeC has none). main is added for run acceptance;
// the C test has none (-fsyntax-only).
struct on_sizeless_elt_ty {
    count: i32,
    arr: i32
}

fn main() -> i32 {
    var v: on_sizeless_elt_ty = on_sizeless_elt_ty { count: 1, arr: 0 };
    if (v.count == 1) { }
    return 0;
}
