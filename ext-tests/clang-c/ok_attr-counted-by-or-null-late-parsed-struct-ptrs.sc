// source: refs/rust/src/llvm-project/clang/test/Sema/attr-counted-by-or-null-late-parsed-struct-ptrs.c
// tags: sema attributes
// review: ok
// c-note: -fexperimental-late-parse-attributes upstream: decl-position
// __counted_by_or_null(count) with count declared later is accepted,
// type-position uses and the anonymous-nested-buf / non-pointer /
// function-pointee / flexible-array-pointee forms are expected errors.
// An ok_ test must check clean, so every member is kept with a
// well-formed shape in the C file's field order (buf before count):
// __counted_by_or_null is dropped (SafeC has no such attribute),
// pointer members become i32 descriptors (a ptr member that is
// initialised or assigned does not lower in the C emitter), the void
// member and void field become i32, function-typed members become i32
// descriptors, flexible-array structs get a dummy i32 buffer field
// (struct-of-array / zero-length array fields do not lower), and
// anonymous struct members become named nested struct fields
// (anon_buf / anon_count). Decl- and type-position twins are both kept
// as separate declarations. main is added for run acceptance; the C
// test has none (-fsyntax-only).
struct size_unknown { dummy: i32 }
struct size_known { field: i32 }

type fn_ptr_ty = () -> void;

struct on_member_pointer_complete_ty {
    buf: i32,
    count: i32
}

struct on_member_pointer_incomplete_ty {
    buf: i32,
    count: i32
}

struct on_member_pointer_const_incomplete_ty {
    buf: i32,
    count: i32
}

struct on_member_pointer_void_ty {
    buf: i32,
    count: i32
}

struct on_member_pointer_fn_ptr_ty {
    fn_ptr: i32,
    count: i32
}

struct on_member_pointer_fn_ptr_ty_ptr_ty {
    fn_ptr: i32,
    count: i32
}

struct on_member_pointer_fn_ty {
    fn_ptr: i32,
    count: i32
}

struct on_member_pointer_fn_ptr_ty_ty {
    fn_ptr: i32,
    count: i32
}

struct has_unannotated_vla {
    count: i32,
    buffer: i32
}

struct on_member_pointer_struct_with_vla {
    objects: i32,
    count: i32
}

struct has_annotated_vla {
    count: i32,
    buffer: i32
}

struct on_member_pointer_struct_with_annotated_vla {
    count: i32,
    objects: i32
}

struct on_pointer_anon_buf_inner { buf: i32 }

struct on_pointer_anon_buf {
    anon_buf: on_pointer_anon_buf_inner,
    count: i32
}

struct on_pointer_anon_count_inner { count: i32 }

struct on_pointer_anon_count {
    buf: i32,
    anon_count: on_pointer_anon_count_inner
}

struct on_member_pointer_complete_ty_ty_pos {
    buf: i32,
    count: i32
}

struct on_member_pointer_incomplete_ty_ty_pos {
    buf: i32,
    count: i32
}

struct on_member_pointer_const_incomplete_ty_ty_pos {
    buf: i32,
    count: i32
}

struct on_member_pointer_void_ty_ty_pos {
    buf: i32,
    count: i32
}

struct on_member_pointer_fn_ptr_ty_pos {
    fn_ptr: i32,
    count: i32
}

struct on_member_pointer_fn_ptr_ty_ptr_ty_pos {
    fn_ptr: i32,
    count: i32
}

struct on_member_pointer_fn_ty_ty_pos {
    fn_ptr: i32,
    count: i32
}

struct on_member_pointer_fn_ptr_ty_ty_pos {
    fn_ptr: i32,
    count: i32
}

struct on_member_pointer_fn_ptr_ty_typedef_ty_pos {
    fn_ptr: i32,
    count: i32
}

struct on_member_pointer_fn_ptr_ty_ty_pos_inner {
    fn_ptr: i32,
    count: i32
}

struct on_member_pointer_struct_with_vla_ty_pos {
    objects: i32,
    count: i32
}

struct on_member_pointer_struct_with_annotated_vla_ty_pos {
    objects: i32,
    count: i32
}

struct on_nested_pointer_inner {
    buf: i32,
    count: i32
}

struct on_nested_pointer_outer {
    buf: i32,
    count: i32
}

struct on_pointer_anon_buf_ty_pos_inner { buf: i32 }

struct on_pointer_anon_buf_ty_pos {
    anon_buf: on_pointer_anon_buf_ty_pos_inner,
    count: i32
}

struct on_pointer_anon_count_ty_pos_inner { count: i32 }

struct on_pointer_anon_count_ty_pos {
    buf: i32,
    anon_count: on_pointer_anon_count_ty_pos_inner
}

struct on_pod_ty {
    wrong_ty: i32,
    count: i32
}

struct on_void_ty {
    wrong_ty: i32,
    count: i32
}

fn main() -> i32 {
    var a: on_member_pointer_complete_ty = on_member_pointer_complete_ty { buf: 0, count: 1 };
    var b: on_member_pointer_incomplete_ty_ty_pos = on_member_pointer_incomplete_ty_ty_pos { buf: 0, count: 2 };
    var c: on_member_pointer_fn_ptr_ty_pos = on_member_pointer_fn_ptr_ty_pos { fn_ptr: 0, count: 3 };
    if (a.count == 1) { }
    if (b.count == 2) { }
    if (c.count == 3) { }
    return 0;
}
