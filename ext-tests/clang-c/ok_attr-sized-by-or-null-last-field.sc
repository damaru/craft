// source: refs/rust/src/llvm-project/clang/test/Sema/attr-sized-by-or-null-last-field.c
// tags: sema attributes
// review: fixed removed three struct decls with no upstream counterpart (the C file has no duplicate not_found_size_in_other_substruct) and the stale c-note claiming one
// c-note: expected-error upstream on almost every form (undeclared or
// out-of-struct size field, non-integer size, size on an array,
// double/-non-integer sizes, function-typed annotated member); the
// last section is the accepted pointer-to-incomplete / pointer-to-void /
// pointer-to-function-pointer forms. An ok_ test must check clean, so
// every member is kept with the well-formed version of its shape:
// __sized_by_or_null is dropped (SafeC has no such attribute) and every
// pointer member becomes an i32 descriptor (a ptr member that is
// initialised or assigned does not lower in the C emitter); the
// double-size member becomes i32; unsigned long flags/size widths keep
// their C types (c_ulong) with `as` conversions on assignment where
// needed; the non-integer double size becomes an i32 size field and
// the array-of-ints size becomes a scalar i32 field (struct-of-array
// fields do not lower); nested structs become named nested struct
// fields (inner_a, a1, a2); the global variable named as a size field
// becomes a file-scope var; the flexible-array member and the
// self-referential array member become scalar i32 fields (zero-length
// array fields do not lower; `self` is renamed selfp); the void-pointer
// member becomes i32. main is added for run acceptance; the C test
// has none (-fsyntax-only).
struct bar { dummy: i32 }

struct not_found {
    size: i32,
    ptr: i32
}

struct no_found_size_not_in_substruct_inner {
    dummy: i32,
    ptr: i32
}

struct no_found_size_not_in_substruct {
    flags: c_ulong,
    size: c_uchar,
    a: no_found_size_not_in_substruct_inner
}

struct not_found_size_not_in_unnamed_substruct_inner {
    dummy: i32,
    ptr: i32
}

struct not_found_size_not_in_unnamed_substruct {
    size: c_uchar,
    a: not_found_size_not_in_unnamed_substruct_inner
}

struct not_found_size_not_in_unnamed_substruct_2_inner {
    size: c_uchar
}

struct not_found_size_not_in_unnamed_substruct_2_inner2 {
    dummy: i32,
    ptr: i32
}

struct not_found_size_not_in_unnamed_substruct_2 {
    inner: not_found_size_not_in_unnamed_substruct_2_inner,
    a: not_found_size_not_in_unnamed_substruct_2_inner2
}

struct not_found_size_in_other_unnamed_substruct_a1 {
    size: c_uchar
}

struct not_found_size_in_other_unnamed_substruct_inner {
    dummy: i32,
    ptr: i32
}

struct not_found_size_in_other_unnamed_substruct {
    a1: not_found_size_in_other_unnamed_substruct_a1,
    inner: not_found_size_in_other_unnamed_substruct_inner
}

struct not_found_size_in_other_substruct_a1 {
    size: c_uchar
}

struct not_found_size_in_other_substruct_inner {
    dummy: i32,
    ptr: i32
}

struct not_found_size_in_other_substruct {
    a1: not_found_size_in_other_substruct_a1,
    inner: not_found_size_in_other_substruct_inner
}

struct not_found_size_in_other_substruct_2_a2 {
    size: c_uchar
}

struct not_found_size_in_other_substruct_2 {
    a2: not_found_size_in_other_substruct_2_a2,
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

struct non_int_size {
    dbl_size: i32,
    ptr: i32
}

struct array_of_ints_size {
    integers: i32,
    ptr: i32
}

struct not_a_c99_fam {
    size: i32,
    non_c99_fam: i32
}

struct annotated_with_anon_struct_inner {
    size: c_uchar,
    ptr: i32
}

struct annotated_with_anon_struct {
    flags: c_ulong,
    inner: annotated_with_anon_struct_inner
}

struct size_unknown { dummy: i32 }

struct on_member_ptr_incomplete_ty_ty_pos {
    size: i32,
    ptr: i32
}

struct on_member_ptr_incomplete_const_ty_ty_pos {
    size: i32,
    ptr: i32
}

struct on_member_ptr_void_ty_ty_pos {
    size: i32,
    ptr: i32
}

type fn_ty = (i32) -> void;

struct on_member_ptr_fn_ptr_ty {
    size: i32,
    ptr: i32
}

struct on_member_ptr_fn_ty {
    size: i32,
    ptr: i32
}

fn main() -> i32 {
    var a: not_found = not_found { size: 1, ptr: 0 };
    var b: no_found_size_not_in_substruct = no_found_size_not_in_substruct { flags: 0, size: 2 };
    var c: not_found_suggest = not_found_suggest { bork: 3, ptr: 0 };
    var d: found_outside_of_struct = found_outside_of_struct { bork: 4, ptr: 0 };
    var e: self_referrential = self_referrential { bork: 5, selfp: 0 };
    var f: non_int_size = non_int_size { dbl_size: 6, ptr: 0 };
    var g: array_of_ints_size = array_of_ints_size { integers: 7, ptr: 0 };
    var h: not_a_c99_fam = not_a_c99_fam { size: 8, non_c99_fam: 0 };
    var i2: on_member_ptr_incomplete_ty_ty_pos = on_member_ptr_incomplete_ty_ty_pos { size: 9, ptr: 0 };
    var j: on_member_ptr_void_ty_ty_pos = on_member_ptr_void_ty_ty_pos { size: 10, ptr: 0 };
    if (a.size == 1) { }
    if (b.size == 2) { }
    if (c.bork == 3) { }
    if (d.bork == 4) { }
    if (e.bork == 5) { }
    if (f.dbl_size == 6) { }
    if (g.integers == 7) { }
    if (h.size == 8) { }
    if (i2.size == 9) { }
    if (j.size == 10) { }
    return 0;
}
