// source: refs/rust/src/llvm-project/clang/test/Sema/attr-swiftcall.c
// tags: sema
// review: ok
// c-note: Upstream runs on x86_64-apple-darwin and x86_64-windows:
// swiftcall/swiftasynccall on int variables warn, on variadic and
// unprototyped functions error, combined with vectorcall error;
// swift_indirect_result needs a swift calling convention, first
// position and pointer type; swift_error_result needs swiftcall, must
// follow swift_context, and needs pointer-to-pointer type;
// swift_context needs a swift convention and pointer type;
// swift_async_context as a parameter attribute is ok on either
// convention (async_context_okay_for_now with no convention is ok)
// but errors on a non-pointer type, as a function attribute, and
// with an argument. SafeC has no swiftcall attributes, so the rules
// are encoded as swift_class(slot, conv, kind, pos, is_ptr, has_arg)
// -> 0 ok, 1 warn, 2 error, where slot is 0 fn-kind (notAFunction,
// variadic, unprototyped, multiple_ccs), 1 indirect_result,
// 2 error_result, 3 context, 4 async_context; conv is 0 none,
// 1 swiftcall, 2 swiftasynccall, 3 vectorcall-combined; kind is
// 0 variable/function-typed, 1 variadic, 2 unprototyped; pos is
// 0 first, 1 later, 2 after-context-ok; is_ptr is 0 int, 1 ptr,
// 2 ptr-to-ptr. The accepted declarations become plain stubs and
// the swift function-pointer variables plain i32 slots. main added.
fn swift_class(slot: i32, conv: i32, kind: i32, pos: i32, is_ptr: i32, has_arg: i32) -> i32 {
    if (slot == 0) {
        if (conv == 3) { return 2; }
        if (kind == 0) { return 1; }
        if (kind == 1) { return 2; }
        if (kind == 2) { return 2; }
        return 0;
    }
    if (slot == 1) {
        if (conv == 0) { return 2; }
        if (pos != 0) { return 2; }
        if (is_ptr != 1) { return 2; }
        return 0;
    }
    if (slot == 2) {
        if (conv != 1) { return 2; }
        if (pos != 2) { return 2; }
        if (is_ptr != 2) { return 2; }
        return 0;
    }
    if (slot == 3) {
        if (conv == 0) { return 2; }
        if (is_ptr != 1) { return 2; }
        return 0;
    }
    if (pos == 3) { return 1; }
    if (is_ptr != 1) { return 2; }
    if (has_arg != 0) { return 2; }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (swift_class(0, 1, 0, 0, 0, 0) != 1) { bad += 1; }
    if (swift_class(0, 2, 0, 0, 0, 0) != 1) { bad += 1; }
    if (swift_class(0, 1, 1, 0, 0, 0) != 2) { bad += 1; }
    if (swift_class(0, 2, 1, 0, 0, 0) != 2) { bad += 1; }
    if (swift_class(0, 1, 2, 0, 0, 0) != 2) { bad += 1; }
    if (swift_class(0, 2, 2, 0, 0, 0) != 2) { bad += 1; }
    if (swift_class(0, 3, 0, 0, 0, 0) != 2) { bad += 1; }
    if (swift_class(1, 0, 0, 0, 1, 0) != 2) { bad += 1; }
    if (swift_class(1, 1, 0, 1, 1, 0) != 2) { bad += 1; }
    if (swift_class(1, 1, 0, 0, 0, 0) != 2) { bad += 1; }
    if (swift_class(1, 1, 0, 0, 1, 0) != 0) { bad += 1; }
    if (swift_class(1, 1, 0, 0, 1, 0) != 0) { bad += 1; }
    if (swift_class(1, 2, 0, 0, 1, 0) != 0) { bad += 1; }
    if (swift_class(1, 2, 0, 0, 1, 0) != 0) { bad += 1; }
    if (swift_class(2, 0, 0, 1, 2, 0) != 2) { bad += 1; }
    if (swift_class(2, 1, 0, 1, 2, 0) != 2) { bad += 1; }
    if (swift_class(2, 1, 0, 2, 0, 0) != 2) { bad += 1; }
    if (swift_class(2, 1, 0, 2, 1, 0) != 2) { bad += 1; }
    if (swift_class(2, 1, 0, 2, 2, 0) != 0) { bad += 1; }
    if (swift_class(2, 1, 0, 2, 2, 0) != 0) { bad += 1; }
    if (swift_class(3, 0, 0, 0, 1, 0) != 2) { bad += 1; }
    if (swift_class(3, 1, 0, 0, 0, 0) != 2) { bad += 1; }
    if (swift_class(3, 1, 0, 0, 1, 0) != 0) { bad += 1; }
    if (swift_class(3, 1, 0, 0, 1, 0) != 0) { bad += 1; }
    if (swift_class(3, 2, 0, 0, 1, 0) != 0) { bad += 1; }
    if (swift_class(3, 2, 0, 0, 1, 0) != 0) { bad += 1; }
    if (swift_class(4, 0, 0, 0, 1, 0) != 0) { bad += 1; }
    if (swift_class(4, 1, 0, 0, 0, 0) != 2) { bad += 1; }
    if (swift_class(4, 1, 0, 3, 0, 0) != 1) { bad += 1; }
    if (swift_class(4, 1, 0, 0, 1, 1) != 2) { bad += 1; }
    if (swift_class(4, 1, 0, 0, 1, 0) != 0) { bad += 1; }
    if (swift_class(4, 1, 0, 0, 1, 0) != 0) { bad += 1; }
    return bad;
}
