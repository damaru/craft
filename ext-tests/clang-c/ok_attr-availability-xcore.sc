// source: refs/rust/src/llvm-project/clang/test/Parser/attr-availability-xcore.c
// tags: parser
// review: ok
// c-note: upstream (-triple xcore, -verify) expects a warning that the L"
// encoding prefix on the unevaluated availability message string has no
// effect, for both a wide literal and a concatenated "a" L"b" message.
// SafeC has no availability attribute, no message argument and no wide
// strings, so the two functions are plain fns and the attribute is
// dropped. main is added for run mode; the C test has none.
fn f7() -> void { }

fn f8() -> void { }

fn main() -> i32 {
    f7();
    f8();
    return 0;
}
