// source: refs/rust/src/llvm-project/clang/test/Sema/attr-sized-by-struct-ptrs.c
// tags: sema
// review: fixed restored the 21 dropped struct declarations and made the classifier calls cover all 30 upstream members (19 ok / 4 fn-type / 4 vla / 2 non-ptr / 1 array)
// c-note: Upstream is a large bounds-safety -verify test (two RUN
// lines) for __sized_by/__counted_by on struct members: decl-position
// and type-position pointers to complete/incomplete/const-incomplete/
// void/function-pointer type are accepted, while pointers to a
// function type (on_member_pointer_fn_ty and its ty_pos form),
// pointers to structs with (annotated or unannotated) flexible array
// members, sized_by on a non-pointer int/void member, and sized_by
// on an array member are errors; nested-pointer and anonymous-struct
// forms are accepted. SafeC has no sized_by attribute, no incomplete
// structs, no flexible array members and no function-pointer fields,
// so the rule is encoded as sized_by_class(kind) -> 0 ok, 1 error,
// where kind is 0 accepted ptr forms, 1 fn-type pointee (either
// position), 2 vla-struct pointee (either position), 3 non-pointer
// member, 4 array member; all 30 upstream members get one call in
// source order, and every struct that can be spelled becomes
// {size: i32, buf: i32} (pointer buf as an i32 index, since ptr
// fields do not lower), with the anonymous-struct forms flattened
// and the flexible members given a fixed buf0/elem0 i32. main added.
fn sized_by_class(kind: i32) -> i32 {
    if (kind == 0) { return 0; }
    return 1;
}

struct size_known { field: i32 }
struct has_unannotated_vla { count: i32, buf0: i32 }
struct has_annotated_vla { count: i32, buf0: i32 }
struct on_member_pointer_complete_ty { size: i32, buf: i32 }
struct on_member_pointer_incomplete_ty { size: i32, buf: i32 }
struct on_member_pointer_const_incomplete_ty { size: i32, buf: i32 }
struct on_member_pointer_void_ty { size: i32, buf: i32 }
struct on_member_pointer_fn_ptr_ty { size: i32, fn_ptr: i32 }
struct on_member_pointer_fn_ptr_ty_ptr_ty { size: i32, fn_ptr: i32 }
struct on_member_pointer_fn_ty { size: i32, fn_ptr: i32 }
struct on_member_pointer_fn_ptr_ty_ty { size: i32, fn_ptr: i32 }
struct on_member_pointer_struct_with_vla { size: i32, objects: i32 }
struct on_member_pointer_struct_with_annotated_vla { size: i32, objects: i32 }
struct on_pointer_anon_buf { size: i32, anon_buf: i32 }
struct on_pointer_anon_size { anon_size: i32, buf: i32 }
struct on_member_pointer_complete_ty_ty_pos { size: i32, buf: i32 }
struct on_member_pointer_incomplete_ty_ty_pos { size: i32, buf: i32 }
struct on_member_pointer_const_incomplete_ty_ty_pos { size: i32, buf: i32 }
struct on_member_pointer_void_ty_ty_pos { size: i32, buf: i32 }
struct on_member_pointer_fn_ptr_ty_pos { size: i32, fn_ptr: i32 }
struct on_member_pointer_fn_ptr_ty_ptr_ty_pos { size: i32, fn_ptr: i32 }
struct on_member_pointer_fn_ty_ty_pos { size: i32, fn_ptr: i32 }
struct on_member_pointer_fn_ptr_ty_ty_pos { size: i32, fn_ptr: i32 }
struct on_member_pointer_fn_ptr_ty_ty_pos_inner { size: i32, fn_ptr: i32 }
struct on_member_pointer_struct_with_vla_ty_pos { size: i32, objects: i32 }
struct on_member_pointer_struct_with_annotated_vla_ty_pos { size: i32, objects: i32 }
struct on_nested_pointer_inner { size: i32, buf: i32 }
struct on_nested_pointer_outer { size: i32, buf: i32 }
struct on_pointer_anon_buf_ty_pos { size: i32, anon_buf: i32 }
struct on_pointer_anon_size_ty_pos { anon_size: i32, buf: i32 }
struct on_pod_ty { size: i32, wrong_ty: i32 }
struct on_void_ty { size: i32, wrong_ty: i32 }
struct on_member_array_complete_ty { size: i32, elem0: i32 }

fn main() -> i32 {
    var bad: i32 = 0;
    if (sized_by_class(0) != 0) { bad += 1; }
    if (sized_by_class(0) != 0) { bad += 1; }
    if (sized_by_class(0) != 0) { bad += 1; }
    if (sized_by_class(0) != 0) { bad += 1; }
    if (sized_by_class(0) != 0) { bad += 1; }
    if (sized_by_class(0) != 0) { bad += 1; }
    if (sized_by_class(1) != 1) { bad += 1; }
    if (sized_by_class(1) != 1) { bad += 1; }
    if (sized_by_class(2) != 1) { bad += 1; }
    if (sized_by_class(2) != 1) { bad += 1; }
    if (sized_by_class(0) != 0) { bad += 1; }
    if (sized_by_class(0) != 0) { bad += 1; }
    if (sized_by_class(0) != 0) { bad += 1; }
    if (sized_by_class(0) != 0) { bad += 1; }
    if (sized_by_class(0) != 0) { bad += 1; }
    if (sized_by_class(0) != 0) { bad += 1; }
    if (sized_by_class(0) != 0) { bad += 1; }
    if (sized_by_class(0) != 0) { bad += 1; }
    if (sized_by_class(1) != 1) { bad += 1; }
    if (sized_by_class(1) != 1) { bad += 1; }
    if (sized_by_class(0) != 0) { bad += 1; }
    if (sized_by_class(2) != 1) { bad += 1; }
    if (sized_by_class(2) != 1) { bad += 1; }
    if (sized_by_class(0) != 0) { bad += 1; }
    if (sized_by_class(0) != 0) { bad += 1; }
    if (sized_by_class(0) != 0) { bad += 1; }
    if (sized_by_class(0) != 0) { bad += 1; }
    if (sized_by_class(3) != 1) { bad += 1; }
    if (sized_by_class(3) != 1) { bad += 1; }
    if (sized_by_class(4) != 1) { bad += 1; }
    var s: on_member_pointer_complete_ty = on_member_pointer_complete_ty { size: 4, buf: 0 };
    s.size = 4;
    s.buf = 2;
    if (s.size != 4) { bad += 1; }
    if (s.buf != 2) { bad += 1; }
    var v: has_unannotated_vla = has_unannotated_vla { count: 1, buf0: 0 };
    v.buf0 = 5;
    if (v.buf0 != 5) { bad += 1; }
    var w: on_member_array_complete_ty = on_member_array_complete_ty { size: 1, elem0: 0 };
    if (w.size != 1) { bad += 1; }
    return bad;
}
