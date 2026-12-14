// source: refs/rust/src/llvm-project/clang/test/Sema/no_profile_instrument_function-attribute.c
// tags: sema
// review: ok
// c-note: expected-no-diagnostics upstream. SafeC has no attributes, so
// `no_profile_instrument_function` is dropped and every declaration becomes
// an ordinary fn. The three erroneous uses upstream (attribute on a
// parameter, attribute with an argument, attribute on a statement) have no
// SafeC counterpart and are not translated. main is added because the
// upstream test is -fsyntax-only, while this area runs the program.
fn no_profile0() -> void {}

fn no_profile1(param: i32) -> void {}

fn no_profile2() -> void {}

fn no_profile3() -> void {}

fn main() -> i32 {
    no_profile0();
    no_profile1(0);
    no_profile2();
    no_profile3();
    return 0;
}
