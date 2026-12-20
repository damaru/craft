// source: refs/rust/src/llvm-project/clang/test/Sema/bpf-attr-preserve-static-offset.c
// tags: sema
// review: ok
// c-note: upstream is an ast-dump/FileCheck test: the attribute on struct
// foo/union bar must be propagated to inline declarations (foo's b). SafeC
// has no attributes and no anonymous nested struct, so the attribute is
// dropped and the anonymous struct field b gets a name (foo_b). The
// struct/union shapes and field order are kept. main added (C has none).
struct foo_b { aa: i32 }
struct foo { a: i32, b: foo_b }
union bar { a: i32, b: c_long }
fn main() -> i32 { unsafe {
    var f: foo = foo { a: 1, b: foo_b { aa: 2 } };
    var u: bar = bar { a: 3 };
    var s: i32 = f.a + f.b.aa + u.a;
    if (s != 6) { return 1; }
    return 0;
} }
