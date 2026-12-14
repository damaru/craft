// source: refs/rust/src/llvm-project/clang/test/Sema/pragma-attribute-strict-subjects.c
// tags: sema
// review: ok
// c-note: upstream is a ~150-line -verify matrix of `#pragma clang attribute
// push/pop` pairs only: redundant and contradictory subject sub-rules
// (`variable(is_parameter)` after `variable`, negated sub-rules, ...),
// strict subject-set checks for `abi_tag` (rejected on `enum` /
// `enum_constant`), the same checks in non-strict form, other-language
// subjects (`namespace`, `objc_interface`, ...) for `abi_tag` and
// `objc_subclassing_restricted`, and subject-less `annotate`. SafeC has no
// attribute pragmas or subject matchers, so every pragma is dropped; the
// file declares nothing, so no declarations remain to keep, and an ok_ test
// cannot keep the expected errors. main is added for the run-mode area.
fn main() -> i32 {
    return 0;
}
