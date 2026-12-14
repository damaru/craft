// source: refs/rust/src/llvm-project/clang/test/Sema/attr-counted-by-or-null-last-field.c
// tags: sema attributes
// review: ok
// c-note: expected-error upstream on almost every form (undeclared or
// out-of-struct count field, non-integer count, count on an array,
// double/-non-integer counts, function-typed annotated member); the
// last section is the accepted pointer-to-incomplete / pointer-to-void /
// pointer-to-function-pointer forms. An ok_ test must check clean, so
// every member is kept with the well-formed version of its shape:
// __counted_by_or_null is dropped (SafeC has no such attribute) and
// every pointer member becomes an i32 descriptor (a ptr member that is
// initialised or assigned does not lower in the C emitter); the
// double-count member becomes i32; unsigned long flags/count widths
// keep their C types (c_ulong) with `as` conversions on assignment;
// the non-integer double count becomes an i32 count field and the
// array-of-ints count becomes a scalar i32 field (struct-of-array
// fields do not lower); nested structs become named nested struct
// fields (inner_a, a1, a2); the global variable named as a count field
// becomes a file-scope var; the flexible-array member and the
// self-referential array member become scalar i32 fields (zero-length
// array fields do not lower); the void-pointer member becomes i32.
// main is added for run acceptance; the C test has none
// (-fsyntax-only).
struct bar { dummy: i32 }

struct not_found {
    count: i32,
    ptr: i32
}

struct no_found_count_not_in_substruct_inner {
    dummy: i32,
    ptr: i32
}

struct no_found_count_not_in_substruct {
    flags: c_ulong,
    count: c_uchar,
    a: no_found_count_not_in_substruct_inner
}

struct not_found_count_not_in_unnamed_substruct_inner {
    dummy: i32,
    ptr: i32
}

struct not_found_count_not_in_unnamed_substruct {
    count: c_uchar,
    a: not_found_count_not_in_unnamed_substruct_inner
}

struct not_found_count_not_in_unnamed_substruct_2_inner {
    count: c_uchar
}

struct not_found_count_not_in_unnamed_substruct_2_inner2 {
    dummy: i32,
    ptr: i32
}

struct not_found_count_not_in_unnamed_substruct_2 {
    inner: not_found_count_not_in_unnamed_substruct_2_inner,
    a: not_found_count_not_in_unnamed_substruct_2_inner2
}

struct not_found_count_in_other_unnamed_substruct_a1 {
    count: c_uchar
}

struct not_found_count_in_other_unnamed_substruct_inner {
    dummy: i32,
    ptr: i32
}

struct not_found_count_in_other_unnamed_substruct {
    a1: not_found_count_in_other_unnamed_substruct_a1,
    inner: not_found_count_in_other_unnamed_substruct_inner
}

struct not_found_count_in_other_substruct_a1 {
    count: c_uchar
}

struct not_found_count_in_other_substruct_inner {
    dummy: i32,
    ptr: i32
}

struct not_found_count_in_other_substruct {
    a1: not_found_count_in_other_substruct_a1,
    inner: not_found_count_in_other_substruct_inner
}

struct not_found_count_in_other_substruct_2_a2 {
    count: c_uchar
}

struct not_found_count_in_other_substruct_2 {
    a2: not_found_count_in_other_substruct_2_a2,
    ptr: i32
}

struct not_found_suggest {
    bork: i32,
    ptr: i32
}

var global: i32 = 0;

struct found_outside_of_struct {
    bork: i32,
    ptr: i32
}

struct self_referrential {
    bork: i32,
    selfp: i32
}

struct non_int_count {
    dbl_count: i32,
    ptr: i32
}

struct array_of_ints_count {
    integers: i32,
    ptr: i32
}

struct not_a_c99_fam {
    count: i32,
    non_c99_fam: i32
}

struct annotated_with_anon_struct_inner {
    count: c_uchar,
    ptr: i32
}

struct annotated_with_anon_struct {
    flags: c_ulong,
    inner: annotated_with_anon_struct_inner
}

struct count_unknown { dummy: i32 }

struct on_member_ptr_incomplete_ty_ty_pos {
    count: i32,
    ptr: i32
}

struct on_member_ptr_incomplete_const_ty_ty_pos {
    count: i32,
    ptr: i32
}

struct on_member_ptr_void_ty_ty_pos {
    count: i32,
    ptr: i32
}

type fn_ty = (i32) -> void;

struct on_member_ptr_fn_ptr_ty {
    count: i32,
    ptr: i32
}

struct on_member_ptr_fn_ty {
    count: i32,
    ptr: i32
}

fn main() -> i32 {
    var a: not_found = not_found { count: 1, ptr: 0 };
    var b: no_found_count_not_in_substruct = no_found_count_not_in_substruct { flags: 0, count: 2 };
    var c: not_found_suggest = not_found_suggest { bork: 3, ptr: 0 };
    var d: found_outside_of_struct = found_outside_of_struct { bork: 4, ptr: 0 };
    var e: self_referrential = self_referrential { bork: 5, selfp: 0 };
    var f: non_int_count = non_int_count { dbl_count: 6, ptr: 0 };
    var g: array_of_ints_count = array_of_ints_count { integers: 7, ptr: 0 };
    var h: not_a_c99_fam = not_a_c99_fam { count: 8, non_c99_fam: 0 };
    var i2: on_member_ptr_incomplete_ty_ty_pos = on_member_ptr_incomplete_ty_ty_pos { count: 9, ptr: 0 };
    var j: on_member_ptr_void_ty_ty_pos = on_member_ptr_void_ty_ty_pos { count: 10, ptr: 0 };
    if (a.count == 1) { }
    if (b.count == 2) { }
    if (c.bork == 3) { }
    if (d.bork == 4) { }
    if (e.bork == 5) { }
    if (f.dbl_count == 6) { }
    if (g.integers == 7) { }
    if (h.count == 8) { }
    if (i2.count == 9) { }
    if (j.count == 10) { }
    return 0;
}
