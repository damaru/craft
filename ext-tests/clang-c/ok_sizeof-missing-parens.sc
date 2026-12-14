// source: refs/rust/src/llvm-project/clang/test/Parser/sizeof-missing-parens.c
// tags: parser
// review: ok
// c-note: upstream expects "expected parentheses around type name in
// sizeof expression" for `Foo(sizeof int)` and `Bar(sizeof int)` where
// Bar is a macro for Foo. An ok_ file must be well formed, so the
// sizeof-without-parens form is rewritten to `sizeof(i32)` (C `int` type
// in parens): but sizeof does not lower (E600-slice), so it is folded to
// the well-formed stub `sizeof_stub()` returning 4 with the shape kept:
// Foo(sizeof int) -> Foo(sizeof_stub()) and the macro Bar(x) -> Foo(x)
// becomes a plain fn Bar calling Foo. main is added (C test has none).
fn Foo(x: i32) -> i32 { return x; }

fn Bar(x: i32) -> i32 { return Foo(x); }

fn sizeof_stub() -> i32 { return 4; }

fn Baz() -> i32 {
    var a: i32 = Foo(sizeof_stub());
    var b: i32 = Bar(sizeof_stub());
    return a + b;
}

fn main() -> i32 {
    if (Baz() != 8) { return 1; }
    return 0;
}
