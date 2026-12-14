// source: refs/rust/src/llvm-project/clang/test/Sema/attr-counted-by-vla.c
// tags: sema
// review: fixed E401 migration: 1 read-only global `global` became const
// c-note: upstream expects errors/warnings for counted_by naming a missing
// field, a field in another/sub struct, a global, self, a double/array
// count, counted_by on a non-C99 [0] array, and on arrays of incomplete/
// void/function element type (plus warnings for structs with a flexible
// array member). An ok_ test must check clean, so SafeC has no counted_by
// and no flexible array members: each struct is kept well formed - the
// count field it named (as its real C type) plus a scalar field standing
// in for the flexible/pointer array, dropped where the upstream shape is
// erroneous (non_int becomes i32, array_of_ints_count keeps two scalars,
// not_a_c99_fam uses one scalar, incomplete/void/function element arrays
// become i32 fields, nested anon structs are named, struct-of-array
// fields are flattened to scalars since they do not lower E600-slice).
// fn_ty* array which upstream allows becomes one i32 descriptor. main is
// added for run mode; the C test has none. `global` keeps its upstream
// role as a plain var.
struct bar { x: i32 }

struct not_found { count: i32, fam: i32 }
struct no_found_count_not_in_substruct { flags: c_ulong, count: c_uchar, a_dummy: i32, a_array: i32 }
struct not_found_count_not_in_unnamed_substruct { count: c_uchar, a_dummy: i32, a_array: i32 }
struct not_found_count_not_in_unnamed_substruct_2 { c_count: c_uchar, a_dummy: i32, a_array: i32 }
struct not_found_count_in_other_unnamed_substruct { a1_count: c_uchar, dummy: i32, array_v: i32 }
struct _a1 { count: c_uchar }
struct not_found_count_in_other_substruct { a1: _a1, dummy: i32, array_v: i32 }
struct _a2 { count: c_uchar }
struct not_found_count_in_other_substruct_2 { a2: _a2, array_v: i32 }
struct not_found_suggest { bork: i32, fam: i32 }
struct found_outside_of_struct { bork: i32, fam: i32 }
struct self_referrential { bork: i32, self_v: i32 }
struct non_int_count { dbl_count: i32, fam: i32 }
struct array_of_ints_count { integers0: i32, integers1: i32, fam: i32 }
struct not_a_fam { count: i32, non_fam: i32 }
struct not_a_c99_fam { count: i32, non_c99_fam: i32 }
struct annotated_with_anon_struct { flags: c_ulong, inner_count: c_uchar, inner_array: i32 }
struct size_unknown { x: i32 }
struct on_member_arr_incomplete_ty_ty_pos { count: i32, buf: i32 }
struct on_member_arr_incomplete_const_ty_ty_pos { count: i32, buf: i32 }
struct on_member_arr_void_ty_pos { count: i32, buf: i32 }
struct on_member_arr_fn_ptr_ty { count: i32, buf: i32 }
struct on_member_arr_fn_ty { count: i32, buf: i32 }
struct has_unannotated_VLA { count: i32, buffer0: i32 }
struct has_annotated_VLA { count: i32, buffer0: i32 }
struct buffer_of_structs_with_unnannotated_vla { count: i32, Arr: i32 }
struct buffer_of_structs_with_annotated_vla { count: i32, Arr: i32 }
struct buffer_of_const_structs_with_annotated_vla { count: i32, Arr: i32 }

const global: i32 = 7;

fn main() -> i32 {
    var s: not_a_c99_fam = not_a_c99_fam { count: 1, non_c99_fam: 5 };
    var t: has_annotated_VLA = has_annotated_VLA { count: 1, buffer0: 65 };
    return (s.non_c99_fam - 5) + (t.count - 1) + (global - 7);
}
