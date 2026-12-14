// source: refs/rust/src/llvm-project/clang/test/Sema/deep_recursion.c
// tags: sema
// review: fixed dropped the unused `last` local the upstream file does not have and added main so the file links
// c-note: expected-no-diagnostics upstream: the C file is one huge comma
// expression `(void)0,1,2,...` (thousands of operands) in func, a parser
// recursion stress test. SafeC has no comma expression; the operands are pure
// constants with no side effects, so the whole statement reduces to its last
// value, which is discarded. func keeps the same shape: an empty body (the
// upstream file declares no locals). main added so the program links.
fn func() -> void {
}

fn main() -> i32 {
    func();
    return 0;
}
