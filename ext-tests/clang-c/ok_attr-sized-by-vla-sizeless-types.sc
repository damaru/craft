// source: refs/rust/src/llvm-project/clang/test/Sema/attr-sized-by-vla-sizeless-types.c
// tags: sema
// review: ok
// c-note: Upstream (arm64-apple-darwin, both RUN lines) rejects
// __sized_by(count) on __SVInt8_t arr[]: two errors, "sized_by only
// applies to pointers" and "array has sizeless element type".
// SafeC has no sized_by attribute and no __SVInt8_t, so the rule is
// encoded as sized_by_array_class(is_ptr, is_sizeless) -> 0 error,
// 1 ok; the struct's array member becomes a fixed [4]i32 (flexible
// array members do not exist in SafeC). main added.
fn sized_by_array_class(is_ptr: i32, is_sizeless: i32) -> i32 {
    if (is_ptr != 1) { return 0; }
    if (is_sizeless != 0) { return 0; }
    return 1;
}

struct on_sizeless_elt_ty { count: i32, arr0: i32, arr1: i32, arr2: i32, arr3: i32 }

fn main() -> i32 {
    var bad: i32 = 0;
    if (sized_by_array_class(0, 1) != 0) { bad += 1; }
    if (sized_by_array_class(0, 0) != 0) { bad += 1; }
    if (sized_by_array_class(1, 0) != 1) { bad += 1; }
    var s: on_sizeless_elt_ty = on_sizeless_elt_ty { count: 4, arr0: 0, arr1: 0, arr2: 0, arr3: 0 };
    s.arr1 = 9;
    if (s.arr1 != 9) { bad += 1; }
    if (s.count != 4) { bad += 1; }
    return bad;
}
