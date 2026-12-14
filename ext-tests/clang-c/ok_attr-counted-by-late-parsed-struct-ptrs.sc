// source: refs/rust/src/llvm-project/clang/test/Sema/attr-counted-by-late-parsed-struct-ptrs.c
// tags: sema
// review: ok
// c-note: upstream is -verify with late-parsed attributes: counted_by on
// struct-member pointers is ok for complete/incomplete/const/fn-ptr pointees,
// warns for void*, and errors for fn-type pointees, structs with flexible
// array members, type-attribute-position (non-late-parsed) uses, and
// non-pointer members. SafeC has no counted_by attribute, no incomplete types
// or flexible arrays, and ptr struct fields do not lower, so: the macro is
// dropped, every `T *buf counted_by(count)` becomes `buf: i32` (descriptor 0),
// fn-pointer members keep fn-shaped i32 descriptors, the error structs keep
// their names/shapes well formed (size_unknown gains a field, the two vla
// structs get [1]i32 buffers, on_void_ty becomes i32), and anonymous structs
// become named inner structs. All decl- and type-position variants with the
// same member shape collapse to one struct each. main is added for run mode;
// the C test has none.
struct size_unknown { dummy: i32 }
struct size_known { field: i32 }
type fn_ptr_ty = () -> void;
struct on_member_pointer_complete_ty { buf: i32, count: i32 }
struct on_member_pointer_incomplete_ty { buf: i32, count: i32 }
struct on_member_pointer_const_incomplete_ty { buf: i32, count: i32 }
struct on_member_pointer_void_ty { buf: i32, count: i32 }
struct on_member_pointer_fn_ptr_ty { fn_ptr: i32, count: i32 }
struct on_member_pointer_fn_ptr_ty_ptr_ty { fn_ptr: i32, count: i32 }
struct on_member_pointer_fn_ty { fn_ptr: i32, count: i32 }
struct on_member_pointer_fn_ptr_ty_ty { fn_ptr: i32, count: i32 }
struct has_unannotated_vla { count: i32, buffer: [1]i32 }
struct on_member_pointer_struct_with_vla { objects: i32, count: i32 }
struct has_annotated_vla { count: i32, buffer: [1]i32 }
struct on_member_pointer_struct_with_annotated_vla { objects: i32, count: i32 }
struct inner_anon_buf { buf: i32 }
struct on_pointer_anon_buf { inner: inner_anon_buf, count: i32 }
struct inner_anon_count { count: i32 }
struct on_pointer_anon_count { buf: i32, inner: inner_anon_count }
struct on_nested_pointer_inner { buf: i32, count: i32 }
struct on_nested_pointer_outer { buf: i32, count: i32 }
struct on_pointer_anon_buf_ty_pos { inner: inner_anon_buf, count: i32 }
struct on_pointer_anon_count_ty_pos { buf: i32, inner: inner_anon_count }
struct on_pod_ty { wrong_ty: i32, count: i32 }
struct on_void_ty { wrong_ty: i32, count: i32 }
fn main() -> i32 {
    var v: on_member_pointer_complete_ty = on_member_pointer_complete_ty { buf: 0, count: 1 };
    return v.count * 0;
}
