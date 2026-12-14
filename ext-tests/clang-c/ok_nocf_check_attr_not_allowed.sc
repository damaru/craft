// source: refs/rust/src/llvm-project/clang/test/Sema/nocf_check_attr_not_allowed.c
// tags: sema
// review: ok
// c-note: expected-no-diagnostics on the arm triple without -fcf-protection;
// on the other triples clang warns that `nocf_check` is ignored. SafeC has no
// attributes and no control-flow-protection support, so the attribute is
// dropped and foo is an ordinary fn. main is added for the run-mode area.
fn foo() -> void {}

fn main() -> i32 {
    foo();
    return 0;
}
