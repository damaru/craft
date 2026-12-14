// source: refs/rust/src/llvm-project/clang/test/Parser/cxx-in-c.c
// tags: parser
// review: ok
// c-note: upstream (PR9137, GH73559) is three parse errors in C mode:
// `void f0(int x) : {};` and `void f1(int x) try {};` (C++ ctor-initializer
// and function-try-block, each expected-error "expected function body
// after function declarator") and a stray `:::;` (expected-error
// "expected identifier or '('"). An ok_ file must be well formed while
// keeping the shape, so f0/f1 become ordinary fns returning their int
// argument (the `:`/`try` prefixes and empty bodies are dropped) and the
// stray `:::` line is dropped entirely. main is added (C test has none)
// and checks f0(3)==3 and f1(4)==4.
fn f0(x: i32) -> i32 {
    return x;
}

fn f1(x: i32) -> i32 {
    return x;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (f0(3) != 3) { bad += 1; }
    if (f1(4) != 4) { bad += 1; }
    return bad;
}
