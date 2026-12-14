// source: refs/rust/src/llvm-project/clang/test/Sema/attr-counted-by-or-null-struct-ptrs-sizeless-types.c
// tags: sema attributes aarch64
// review: ok
// c-note: expected-error upstream (arm64 __SVInt8_t is a sizeless type:
// 'counted_by_or_null' cannot be applied to a pointer with a sizeless
// pointee, and a sizeless field itself is rejected). An ok_ test must
// check clean, so the shape is kept with well-formed types: the sizeless
// element becomes i32, the pointer member becomes an i32 descriptor (ptr
// members do not lower in the C emitter), and the attribute is dropped
// (SafeC has none). main is added for run acceptance; the C test has
// none (-fsyntax-only).
struct on_sizeless_pointee_ty {
    count: i32,
    member: i32
}

struct on_sizeless_ty {
    count: i32,
    member: i32
}

fn main() -> i32 {
    var a: on_sizeless_pointee_ty = on_sizeless_pointee_ty { count: 1, member: 0 };
    var b: on_sizeless_ty = on_sizeless_ty { count: 2, member: 0 };
    if (a.count == 1) { }
    if (b.count == 2) { }
    return 0;
}
