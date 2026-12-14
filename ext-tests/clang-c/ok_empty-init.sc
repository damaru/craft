// source: refs/rust/src/llvm-project/clang/test/Sema/empty-init.c
// tags: sema c2x c17
// review: fixed the file-scope `var s` is read in a statement-form unsafe block (E401)
// c-note: upstream exercises C23 empty-brace initialisation `struct S s = {};`
// at file scope and inside func(). SafeC struct init requires fields, so {}
// becomes S { a: 0 } (zero-fill is exactly the C empty-initialiser semantics).
// The anonymous struct S is named S at item level (block-scoped type is E399).
// Added main returning 0 (upstream is -fsyntax-only, no main); it checks both
// the file-scope and local empty-initialised objects read back as 0.  The
// file-scope `var s` is read inside a statement-form `unsafe` (E401).
struct S { a: i32 }

var s: S = S { a: 0 };

fn func() -> i32 {
    var s2: S = S { a: 0 };
    return s2.a;
}

fn main() -> i32 {
    var a: i32 = 0;
    unsafe { a = s.a; }
    if (a != 0) { return 1; }
    if (func() != 0) { return 2; }
    return 0;
}
