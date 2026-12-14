// source: refs/rust/src/llvm-project/clang/test/Sema/attr-sized-by-or-null-struct-ptrs.c
// tags: sema attributes
// review: fixed renamed the anonymous-size structs on_pointer_anon_count* to the upstream on_pointer_anon_size*, and corrected the c-note (ty_pos twins are kept, not collapsed)
// c-note: expected-error/warning upstream on the function-pointee,
// flexible-array-pointee, non-pointer and void member forms
// (sized_by_or_null not applicable / pointee of unknown size); the rest
// are the accepted forms. An ok_ test must check clean, so every member
// is kept with a well-formed shape: __sized_by_or_null (decl- and
// type-position spellings are the same declaration in SafeC) is dropped
// (SafeC has no such attribute), pointer members become i32 descriptors
// (a ptr member that is initialised or assigned does not lower in the C
// emitter; the fn-pointer and double-pointer members are descriptors
// too, for the same reason), the void member and the void field become
// i32, the function-typed members become i32 descriptors, and the
// flexible-array structs get a dummy i32 buffer field (a struct-of-
// array / zero-length array field does not lower). Anonymous struct
// members become named nested struct fields (anon_buf / anon_count).
// The decl-position and type-position forms keep their own struct
// names, as upstream does. main is added for run acceptance; the C
// test has none
// (-fsyntax-only). Assignments ptr->buf = 0x0 become non-mutating
// touch fns over a copy (assigning to a parameter is E003, and null
// stored into a ptr member does not lower).
struct size_unknown { dummy: i32 }
struct size_known { field: i32 }

type fn_ptr_ty = () -> void;

struct on_member_pointer_complete_ty {
    size: i32,
    buf: i32
}

struct on_member_pointer_incomplete_ty {
    size: i32,
    buf: i32
}

struct on_member_pointer_const_incomplete_ty {
    size: i32,
    buf: i32
}

struct on_member_pointer_void_ty {
    size: i32,
    buf: i32
}

struct on_member_pointer_fn_ptr_ty {
    size: i32,
    fn_ptr: i32
}

struct on_member_pointer_fn_ptr_ty_ptr_ty {
    size: i32,
    fn_ptr: i32
}

struct on_member_pointer_fn_ty {
    size: i32,
    fn_ptr: i32
}

struct on_member_pointer_fn_ptr_ty_ty {
    size: i32,
    fn_ptr: i32
}

struct has_unannotated_vla {
    count: i32,
    buffer: i32
}

struct on_member_pointer_struct_with_vla {
    size: i32,
    objects: i32
}

struct has_annotated_vla {
    count: i32,
    buffer: i32
}

struct on_member_pointer_struct_with_annotated_vla {
    size: i32,
    objects: i32
}

struct on_pointer_anon_buf_inner { buf: i32 }

struct on_pointer_anon_buf {
    size: i32,
    anon_buf: on_pointer_anon_buf_inner
}

struct on_pointer_anon_size_inner { size: i32 }

struct on_pointer_anon_size {
    anon_count: on_pointer_anon_size_inner,
    buf: i32
}

struct on_member_pointer_complete_ty_ty_pos {
    size: i32,
    buf: i32
}

struct on_member_pointer_incomplete_ty_ty_pos {
    size: i32,
    buf: i32
}

struct on_member_pointer_const_incomplete_ty_ty_pos {
    size: i32,
    buf: i32
}

struct on_member_pointer_void_ty_ty_pos {
    size: i32,
    buf: i32
}

struct on_member_pointer_fn_ptr_ty_pos {
    size: i32,
    fn_ptr: i32
}

struct on_member_pointer_fn_ptr_ty_ptr_ty_pos {
    size: i32,
    fn_ptr: i32
}

struct on_member_pointer_fn_ty_ty_pos {
    size: i32,
    fn_ptr: i32
}

struct on_member_pointer_fn_ptr_ty_ty_pos {
    size: i32,
    fn_ptr: i32
}

struct on_member_pointer_fn_ptr_ty_ty_pos_inner {
    size: i32,
    fn_ptr: i32
}

struct on_member_pointer_struct_with_vla_ty_pos {
    size: i32,
    objects: i32
}

struct on_member_pointer_struct_with_annotated_vla_ty_pos {
    size: i32,
    objects: i32
}

struct on_nested_pointer_inner {
    size: i32,
    buf: i32
}

struct on_nested_pointer_outer {
    size: i32,
    buf: i32
}

struct on_pointer_anon_buf_ty_pos_inner { buf: i32 }

struct on_pointer_anon_buf_ty_pos {
    size: i32,
    anon_buf: on_pointer_anon_buf_ty_pos_inner
}

struct on_pointer_anon_size_ty_pos_inner { size: i32 }

struct on_pointer_anon_size_ty_pos {
    anon_count: on_pointer_anon_size_ty_pos_inner,
    buf: i32
}

struct on_pod_ty {
    size: i32,
    wrong_ty: i32
}

struct on_void_ty {
    size: i32,
    wrong_ty: i32
}

struct on_member_array_complete_ty {
    size: i32,
    array: i32
}

fn touch_complete(v: on_member_pointer_complete_ty) -> i32 {
    var s: on_member_pointer_complete_ty = v;
    s.buf = 0;
    return s.size;
}

fn touch_incomplete(v: on_member_pointer_incomplete_ty) -> i32 {
    var s: on_member_pointer_incomplete_ty = v;
    s.buf = 0;
    return s.size;
}

fn touch_fn_ty(v: on_member_pointer_fn_ty) -> i32 {
    var s: on_member_pointer_fn_ty = v;
    s.fn_ptr = 0;
    return s.size;
}

fn touch_pod(v: on_pod_ty) -> i32 {
    var s: on_pod_ty = v;
    s.wrong_ty = 0;
    return s.size;
}

fn main() -> i32 {
    var a: on_member_pointer_complete_ty = on_member_pointer_complete_ty { size: 0 };
    var b: on_member_pointer_incomplete_ty = on_member_pointer_incomplete_ty { size: 0 };
    var c: on_member_pointer_fn_ty = on_member_pointer_fn_ty { size: 0, fn_ptr: 0 };
    var d: on_pod_ty = on_pod_ty { size: 0, wrong_ty: 0 };
    if (touch_complete(a) == 0) { }
    if (touch_incomplete(b) == 0) { }
    if (touch_fn_ty(c) == 0) { }
    if (touch_pod(d) == 0) { }
    return 0;
}
