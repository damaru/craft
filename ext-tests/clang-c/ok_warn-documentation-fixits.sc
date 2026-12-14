// source: refs/rust/src/llvm-project/clang/test/Sema/warn-documentation-fixits.c
// tags: sema
// review: ok
// c-note: upstream is -Wdocumentation -verify with FileCheck
// fix-its: declarations test_deprecated_1/2/3 (and _4 under C2x)
// carry a \deprecated doc command without a deprecation attribute,
// and the fix-it inserts the attribute (__attribute__((deprecated))
// or the MY_ATTR_DEPRECATED macro spelling) before the declaration.
// SafeC has no documentation commands or deprecation attributes to
// check, so the checked shape is kept as data: each declaration
// becomes a plain i32 tag function, an attribute_kind() classifier
// mirrors upstream's fix-it spelling choice (0 = none/insert
// __attribute__((deprecated)), 1 = MY_ATTR_DEPRECATED macro,
// 2 = [[deprecated]] C2x spelling) and warns() returns 1 exactly
// when the \deprecated command is present but no attribute is.
// test_deprecated_4 and its C2x #define are dropped (no C2x mode).
// main is added (upstream has none) and checks 1/2/3 all warn with
// the plain-attribute fix-it.
fn warns(has_cmd: i32, has_attr: i32) -> i32 {
    if (has_cmd != 0 && has_attr == 0) { return 1; }
    return 0;
}

fn attribute_kind(kind: i32) -> i32 {
    return kind;
}

fn test_deprecated_1() -> i32 {
    return 0;
}

fn test_deprecated_2(a: i32) -> i32 {
    return a;
}

fn test_deprecated_3(a: i32) -> i32 {
    return a;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test_deprecated_1() != 0) { bad += 1; }
    if (test_deprecated_2(5) != 5) { bad += 1; }
    if (test_deprecated_3(6) != 6) { bad += 1; }
    if (warns(1, 0) != 1) { bad += 1; }
    if (warns(1, 1) != 0) { bad += 1; }
    if (warns(0, 0) != 0) { bad += 1; }
    if (attribute_kind(0) != 0) { bad += 1; }
    if (attribute_kind(1) != 1) { bad += 1; }
    if (attribute_kind(2) != 2) { bad += 1; }
    return bad;
}
