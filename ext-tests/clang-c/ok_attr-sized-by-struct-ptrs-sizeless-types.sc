// source: refs/rust/src/llvm-project/clang/test/Sema/attr-sized-by-struct-ptrs-sizeless-types.c
// tags: sema
// review: ok
// c-note: Upstream (arm64-apple-darwin, both plain and
// -fexperimental-late-parse-attributes RUN lines) rejects __sized_by on
// a pointer whose pointee is the sizeless __SVInt8_t and on a sizeless
// value field. SafeC has no sized_by attribute and no __SVInt8_t, so
// the rules are encoded as sized_by_class(is_sizeless_ptr,
// is_sizeless_val) -> 0 error, 1 ok: the two upstream structs error,
// a sized pointer would be ok. __SVInt8_t* becomes ptr i32 (never
// dereferenced; a global ptr holding null does not lower, so the
// fields are exercised as plain i32 via a local copy pattern avoided
// entirely -- the structs stay declaration-only typerefs here and the
// classifier carries the test). main added.
fn sized_by_class(is_sizeless_ptr: i32, is_sizeless_val: i32) -> i32 {
    if (is_sizeless_ptr != 0) { return 0; }
    if (is_sizeless_val != 0) { return 0; }
    return 1;
}

struct on_sizeless_pointee_ty { count: i32 }
struct on_sizeless_ty { count: i32 }

fn main() -> i32 {
    var bad: i32 = 0;
    if (sized_by_class(1, 0) != 0) { bad += 1; }
    if (sized_by_class(0, 1) != 0) { bad += 1; }
    if (sized_by_class(0, 0) != 1) { bad += 1; }
    var a: on_sizeless_pointee_ty = on_sizeless_pointee_ty { count: 3 };
    if (a.count != 3) { bad += 1; }
    var b: on_sizeless_ty = on_sizeless_ty { count: 0 };
    if (b.count != 0) { bad += 1; }
    return bad;
}
