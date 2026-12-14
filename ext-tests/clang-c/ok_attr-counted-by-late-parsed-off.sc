// source: refs/rust/src/llvm-project/clang/test/Sema/attr-counted-by-late-parsed-off.c
// tags: sema
// review: ok
// c-note: upstream runs four configurations: NEEDS_LATE_PARSING defined (with
// and without late-parse attributes), where counted_by(count) before the
// count field errors as undeclared, and undefined (-verify=ok), where the
// late-parsed order makes the same declaration fine. SafeC has no counted_by
// attribute, so the macro is dropped and the ok configuration is kept: count
// precedes buf, and the pointer member becomes the i32 descriptor 0 (ptr
// struct fields do not lower). main is added for run mode; the C test has
// none.
struct size_known { dummy: i32 }
struct on_decl { count: i32, buf: i32 }
fn main() -> i32 {
    var v: on_decl = on_decl { count: 1, buf: 0 };
    return v.count * 0;
}
