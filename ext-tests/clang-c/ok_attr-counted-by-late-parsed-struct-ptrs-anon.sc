// source: refs/rust/src/llvm-project/clang/test/Sema/attr-counted-by-late-parsed-struct-ptrs-anon.c
// tags: sema
// review: ok
// c-note: upstream is -verify with -fexperimental-late-parse-attributes:
// anonymous structs let counted_by reach the outer count (ok), non-anonymous
// named inner structs reject a cross-struct reference (error), and
// offsetof/sizeof arguments error as not simple declaration references.
// SafeC has no anonymous struct members, no counted_by attribute and no
// offsetof, so each anonymous struct becomes a named inner struct field
// (anon_buf -> inner : {buf}, anon_both/nested_anon keep the nesting with the
// count moved beside buf as the C shape requires), the named-inner error case
// keeps its shape with the attribute dropped, and pointer members become i32
// descriptors (ptr struct fields do not lower). pointer_sizeof/offsetof keep
// a plain i32 member. main is added for run mode; the C test has none.
struct size_known { field: i32 }
struct inner_buf { buf: i32 }
struct on_pointer_anon_buf { count: i32, inner: inner_buf }
struct inner_both { count: i32, buf: i32 }
struct on_pointer_anon_both { inner: inner_both }
struct inner_nested { buf: i32 }
struct mid_nested { inner: inner_nested }
struct on_pointer_nested_anon { count: i32, mid: mid_nested }
struct on_pointer_named_inner { count: i32, inner: inner_buf }
struct on_pointer_named_inner_both { inner: inner_both }
struct pointer_sizeof { p: i32 }
struct pointer_offsetof { q: i32 }
fn main() -> i32 {
    var v: on_pointer_anon_buf = on_pointer_anon_buf { count: 1, inner: inner_buf { buf: 0 } };
    return v.count * 0;
}
