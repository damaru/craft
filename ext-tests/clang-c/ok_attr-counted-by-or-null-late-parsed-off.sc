// source: refs/rust/src/llvm-project/clang/test/Sema/attr-counted-by-or-null-late-parsed-off.c
// tags: sema attributes
// review: ok
// c-note: upstream runs twice: with NEEDS_LATE_PARSING defined the
// __counted_by_or_null(count) before `int count` is an expected error
// (use of undeclared identifier 'count'), without it (the ok branch) there
// are no diagnostics. An ok_ test must check clean, so the no-diagnostics
// configuration is translated. SafeC has no __counted_by_or_null
// attribute, so it is dropped and the member pointer becomes an i32
// descriptor (a ptr member does not lower in the C emitter). main is
// added for run acceptance; the C test has none (-fsyntax-only).
struct size_known { dummy: i32 }

struct on_decl {
    count: i32,
    buf: i32
}

fn main() -> i32 {
    var v: on_decl = on_decl { count: 3, buf: 0 };
    if (v.count == 3) { }
    return 0;
}
