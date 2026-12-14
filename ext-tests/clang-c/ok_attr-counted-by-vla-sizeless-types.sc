// source: refs/rust/src/llvm-project/clang/test/Sema/attr-counted-by-vla-sizeless-types.c
// tags: sema aarch64
// review: ok
// c-note: upstream expects errors: counted_by on a sizeless (__SVInt8_t)
// flexible array gets "'counted_by' only applies to pointers or C99
// flexible array members" and "array has sizeless element type". An ok_
// test must check clean, so the GNU counted_by attribute and the sizeless
// ARM SVE element type are dropped: the struct is well formed with the
// count field the attribute named plus four scalar i32 fields standing in
// for the flexible array (struct-of-array fields do not lower, E600-slice;
// flattened to scalars). main is added for run mode; the C test has none
// (it is -fsyntax-only).
struct on_sizeless_elt_ty { count: i32, arr0: i32, arr1: i32, arr2: i32, arr3: i32 }

fn main() -> i32 {
    var s: on_sizeless_elt_ty = on_sizeless_elt_ty { count: 4, arr0: 1, arr1: 2, arr2: 3, arr3: 4 };
    return s.arr3 - 4 + s.count - 4;
}
