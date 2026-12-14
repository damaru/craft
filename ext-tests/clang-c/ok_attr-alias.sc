// source: refs/rust/src/llvm-project/clang/test/Sema/attr-alias.c
// tags: sema
// review: ok
// c-note: upstream expects an error on darwin (aliases are not supported
// there); dropped for ok_ as an ok_ test must check clean. SafeC has no
// alias attribute, so f becomes a plain function whose body forwards to g
// (the aliasee), preserving the observable behaviour. main is added for
// run mode (the C test is -fsyntax-only with no main).
fn g() -> void {
}

fn f() -> void {
    g();
}

fn main() -> i32 {
    f();
    g();
    return 0;
}
